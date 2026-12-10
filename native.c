#include "zx/runtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* These are the Date.now and localTime entries in the ZX builtin ABI. */
enum { CLOCK_NOW = 18, LOCAL_TIME = 25 };

static double weekday(double day) {
  double shifted = fmod(day + 3, 7);
  return shifted < 0 ? shifted + 7 : shifted;
}

static int last_day(double year, double month) {
  if (month == 2) {
    int leap = fmod(year, 4) == 0 && (fmod(year, 100) != 0 || fmod(year, 400) == 0);
    return leap ? 29 : 28;
  }
  return month == 4 || month == 6 || month == 9 || month == 11 ? 30 : 31;
}

static double calendar_date(double day) {
  double shifted = day + 719468;
  double era = floor(shifted / 146097);
  double day_of_era = shifted - era * 146097;
  double year_of_era = floor((day_of_era - floor(day_of_era / 1460) +
                              floor(day_of_era / 36524) - floor(day_of_era / 146096)) /
                             365);
  double year = year_of_era + era * 400;
  double day_of_year = day_of_era - (365 * year_of_era + floor(year_of_era / 4) -
                                     floor(year_of_era / 100));
  double month_index = floor((5 * day_of_year + 2) / 153);
  double month_day = day_of_year - floor((153 * month_index + 2) / 5) + 1;
  double month = month_index + 3;
  if (month > 12) {
    month -= 12;
    year++;
  }
  return year * 10000 + month * 100 + month_day;
}

static double day_ordinal(double date) {
  double month = fmod(floor(date / 100), 100);
  double year = floor(date / 10000) - (month <= 2 ? 1 : 0);
  double era = floor(year / 400);
  double year_of_era = year - era * 400;
  double month_index = month + (month > 2 ? -3 : 9);
  double day_of_year = floor((153 * month_index + 2) / 5) + fmod(date, 100) - 1;
  return era * 146097 + year_of_era * 365 + floor(year_of_era / 4) -
         floor(year_of_era / 100) + day_of_year - 719468;
}

static double contains_day(double bits, double index) {
  while (index > 0 && bits != 0 && bits != -1 && isfinite(bits)) {
    bits = floor(bits / 2);
    index--;
  }
  return fmod(bits, 2);
}

static double month_start(double date, double offset) {
  double year = floor(date / 10000), month = fmod(floor(date / 100), 100);
  double day = fmod(date, 100);
  if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 ||
      day > last_day(year, month) || date != floor(date)) {
    return 0;
  }
  double index = year * 12 + month - 1 + offset;
  year = floor(index / 12);
  month = index - year * 12 + 1;
  return year >= 1 && year <= 9999 && offset == floor(offset)
             ? year * 10000 + month * 100 + 1
             : 0;
}

static double picker_clamp(double value) {
  return value != floor(value) || value < 0 ? -1 : fmin(1439, value);
}

static double picker_part(double minute, double column) {
  return column == 0 ? floor(minute / 60) : fmod(minute, 60);
}

static double picker_pick(double minute, double column, double row) {
  if (row != floor(row) || row < 0 || row >= (column == 0 ? 24 : 60)) {
    return minute;
  }
  minute = fmax(0, minute);
  return column == 0 ? row * 60 + fmod(minute, 60) : floor(minute / 60) * 60 + row;
}

static ZxValue add(ZxRuntime *r, ZxValue prefix, ZxValue suffix) {
  return zx_binary(r, 0, prefix, suffix);
}

static ZxValue append_number(ZxRuntime *r, ZxValue prefix, double value) {
  return add(r, prefix, zx_text(r, zx_number(value)));
}

static unsigned unit(const ZxHeap *text, size_t at) {
  return at < text->length ? text->text[at] : 0;
}

static int digits(const ZxHeap *text, size_t from, size_t end) {
  int value = 0;
  for (size_t i = from; i < end; i++) {
    unsigned digit = (unsigned)text->text[i] - '0';
    if (digit > 9) {
      return -1;
    }
    value = value * 10 + (int)digit;
  }
  return value;
}

/* UTC and RFC 3339 both validate bounded civil calendar fields. */
static double timestamp_base(const ZxHeap *text) {
  if (text->length < 19 || text->text[4] != '-' || text->text[7] != '-' ||
      text->text[13] != ':' || text->text[16] != ':') {
    return NAN;
  }
  int year = digits(text, 0, 4), month = digits(text, 5, 7), day = digits(text, 8, 10);
  int hour = digits(text, 11, 13), minute = digits(text, 14, 16),
      second = digits(text, 17, 19);
  static const unsigned char lengths[] = {31, 28, 31, 30, 31, 30,
                                          31, 31, 30, 31, 30, 31};
  int leap = month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  if (year < 1 || month < 1 || month > 12 || day < 1 ||
      day > lengths[month - 1] + leap || hour < 0 || hour > 23 || minute < 0 ||
      minute > 59 || second < 0 || second > 59) {
    return NAN;
  }
  year -= month <= 2;
  int era = year / 400;
  int year_of_era = year % 400;
  int month_index = month + (month > 2 ? -3 : 9);
  int ordinal = era * 146097 + year_of_era * 365 + year_of_era / 4 - year_of_era / 100 +
                (153 * month_index + 2) / 5 + day - 1 - 719468;
  return ordinal * 86400000.0 + (hour * 3600 + minute * 60 + second) * 1000.0;
}

static double parse_utc(const ZxHeap *text) {
  size_t length = text->length;
  if ((length != 20 && length != 24) || unit(text, 10) != 'T' ||
      unit(text, length - 1) != 'Z' || (length == 24 && unit(text, 19) != '.')) {
    return NAN;
  }
  int fraction = length == 24 ? digits(text, 20, 23) : 0;
  return fraction < 0 ? NAN : timestamp_base(text) + fraction;
}

static double parse_rfc3339(const ZxHeap *text) {
  if (unit(text, 10) != 'T' && unit(text, 10) != 't') {
    return NAN;
  }
  double base = timestamp_base(text);
  if (isnan(base)) {
    return NAN;
  }
  size_t at = 19;
  int fraction = 0;
  if (unit(text, at) == '.') {
    size_t first = ++at;
    while (at < text->length && unit(text, at) - '0' <= 9) {
      if (at - first < 3) {
        fraction = fraction * 10 + (int)(unit(text, at) - '0');
      }
      at++;
    }
    if (at == first) {
      return NAN;
    }
    for (size_t used = at - first; used < 3; used++) {
      fraction *= 10;
    }
  }
  unsigned sign = unit(text, at);
  if ((sign == 'Z' || sign == 'z') && at + 1 == text->length) {
    return base + fraction;
  }
  if ((sign != '+' && sign != '-') || text->length - at != 6 ||
      unit(text, at + 3) != ':') {
    return NAN;
  }
  int hours = digits(text, at + 1, at + 3), minutes = digits(text, at + 4, at + 6);
  if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) {
    return NAN;
  }
  return base + fraction - (hours * 60 + minutes) * 60000.0 * (sign == '-' ? -1 : 1);
}

static ZxValue format_utc(ZxRuntime *r, double milliseconds) {
  if (floor(milliseconds) != milliseconds || milliseconds < -62135596800000.0 ||
      milliseconds > 253402300799999.0) {
    return zx_utf8(r, "");
  }
  double ordinal = floor(milliseconds / 86400000);
  int date = (int)calendar_date(ordinal);
  int time = (int)(milliseconds - ordinal * 86400000);
  int seconds = time / 1000, fraction = time % 1000;
  char buffer[64];
  int length = snprintf(buffer, sizeof buffer, "%04d-%02d-%02dT%02d:%02d:%02d",
                        date / 10000, date / 100 % 100, date % 100, seconds / 3600,
                        seconds / 60 % 60, seconds % 60);
  snprintf(buffer + length, sizeof buffer - (size_t)length, fraction ? ".%03dZ" : "Z",
           fraction);
  return zx_utf8(r, buffer);
}

static ZxValue part(ZxRuntime *r, ZxValue parts, const char *name) {
  return zx_get(r, parts, zx_utf8(r, name));
}

static ZxValue local_time(ZxRuntime *r, double seconds) {
  ZxValue value = zx_number(seconds);
  return zx_call(r, zx_builtin(r, LOCAL_TIME), &value, 1);
}

static double local_date(ZxRuntime *r, ZxValue parts) {
  return part(r, parts, "year").number * 10000 + part(r, parts, "month").number * 100 +
         part(r, parts, "day").number;
}

static double local_minute(ZxRuntime *r, ZxValue parts) {
  return part(r, parts, "hour").number * 60 + part(r, parts, "minute").number + 1;
}

static double now(ZxRuntime *r) {
  return floor(zx_call(r, zx_builtin(r, CLOCK_NOW), NULL, 0).number / 1000);
}

static double from_local_minute(ZxRuntime *r, double date, double minute) {
  double day = day_ordinal(date);
  if (date < 10101 || calendar_date(day) != date || minute < 0 || minute >= 1440 ||
      minute != floor(minute)) {
    return NAN;
  }
  double wall = day * 86400 + minute * 60, result = NAN;
  for (int i = -2; i <= 2; i++) {
    double bias = part(r, local_time(r, wall + i * 86400), "offset").number;
    double candidate = wall + bias * 60;
    ZxValue parts = local_time(r, candidate);
    if (local_date(r, parts) == date && local_minute(r, parts) == minute + 1 &&
        (isnan(result) || candidate < result)) {
      result = candidate;
    }
  }
  return result;
}

static const ZxHeap *string_arg(const ZxValue *args, size_t count, const char *name) {
  if (!count || args[0].type != ZX_STRING) {
    zx_error("%s requires a string", name);
  }
  return args[0].heap;
}

static ZxValue native_weekday(ZxRuntime *r, ZxValue self, const ZxValue *args,
                              size_t count) {
  (void)r;
  (void)self;
  return zx_number(weekday(zx_check_number(args, count, 0, "time.weekday")));
}

static ZxValue native_last_day(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)r;
  (void)self;
  double year = zx_check_number(args, count, 0, "time.lastDayOfMonth");
  double month = zx_check_number(args, count, 1, "time.lastDayOfMonth");
  return zx_number(last_day(year, month));
}

static ZxValue native_calendar_date(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                    size_t count) {
  (void)r;
  (void)self;
  return zx_number(calendar_date(zx_check_number(args, count, 0, "time.calendarDate")));
}

static ZxValue native_contains_day(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                   size_t count) {
  (void)r;
  (void)self;
  double mask = zx_check_number(args, count, 0, "time.containsDay");
  double index = zx_check_number(args, count, 1, "time.containsDay");
  return zx_number(contains_day(mask, index));
}

static ZxValue native_day_ordinal(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                  size_t count) {
  (void)r;
  (void)self;
  return zx_number(day_ordinal(zx_check_number(args, count, 0, "time.dayOrdinal")));
}

static ZxValue native_duration(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)self;
  double seconds = zx_check_number(args, count, 0, "time.durationText");
  double value = isnan(seconds) ? seconds : fmax(0, floor(seconds));
  int hours = value >= 3600;
  double whole = floor(value / (hours ? 3600 : 60));
  double remainder = fmod(floor(value / (hours ? 60 : 1)), 60);
  const char *unit_text = hours ? "h " : "m ";
  ZxValue text = add(r, zx_text(r, zx_number(whole)), zx_utf8(r, unit_text));
  if (remainder < 10) {
    text = add(r, text, zx_utf8(r, "0"));
  }
  text = append_number(r, text, remainder);
  return add(r, text, zx_utf8(r, hours ? "m" : "s"));
}

static ZxValue native_month_start(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                  size_t count) {
  (void)r;
  (void)self;
  double date = zx_check_number(args, count, 0, "time.monthStart");
  double offset = zx_optional_number(args, count, 1, 0, "time.monthStart");
  return zx_number(month_start(date, offset));
}

static ZxValue native_month_grid(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                 size_t count) {
  (void)self;
  double date = zx_check_number(args, count, 0, "time.monthGrid");
  double offset = zx_optional_number(args, count, 1, 0, "time.monthGrid");
  double first_weekday = zx_optional_number(args, count, 2, 0, "time.monthGrid");
  double first = month_start(date, offset);
  double year = floor(first / 10000), month = fmod(floor(first / 100), 100);
  double days = 0, leading = 0;
  ZxValue weeks = zx_array(r, NULL, 0);
  if (first) {
    days = last_day(year, month);
    leading = fmod(weekday(day_ordinal(first)) - first_weekday + 7, 7);
    double rows = ceil((leading + days) / 7);
    for (size_t row = 0; (double)row < rows; row++) {
      ZxValue cells[7];
      for (size_t col = 0; col < 7; col++) {
        double day = (double)(row * 7 + col) - leading + 1;
        cells[col] = zx_number(day >= 1 && day <= days ? first + day - 1 : 0);
      }
      zx_set(r, weeks, zx_number((double)row), zx_array(r, cells, 7));
    }
  }
  ZxValue keys[] = {zx_utf8(r, "year"), zx_utf8(r, "month"),   zx_utf8(r, "first"),
                    zx_utf8(r, "days"), zx_utf8(r, "leading"), zx_utf8(r, "weeks")};
  ZxValue values[] = {zx_number(year), zx_number(month),   zx_number(first),
                      zx_number(days), zx_number(leading), weeks};
  return zx_object(r, keys, values, 6);
}

static ZxValue native_picker_clamp(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                   size_t count) {
  (void)r;
  (void)self;
  return zx_number(picker_clamp(zx_check_number(args, count, 0, "time.pickerClamp")));
}

static ZxValue native_picker_part(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                  size_t count) {
  (void)r;
  (void)self;
  double minute = picker_clamp(zx_check_number(args, count, 0, "time.pickerPart"));
  double column = zx_check_number(args, count, 1, "time.pickerPart");
  return zx_number(minute < 0 ? -1 : picker_part(minute, column));
}

static ZxValue native_picker_pick(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                  size_t count) {
  (void)r;
  (void)self;
  double minute = picker_clamp(zx_check_number(args, count, 0, "time.pickerPick"));
  double column = zx_check_number(args, count, 1, "time.pickerPick");
  double row = zx_check_number(args, count, 2, "time.pickerPick");
  return zx_number(picker_pick(minute, column, row));
}

static ZxValue native_picker_step(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                  size_t count) {
  (void)r;
  (void)self;
  double minute = picker_clamp(zx_check_number(args, count, 0, "time.pickerStep"));
  if (minute < 0) {
    double anchor = zx_check_number(args, count, 1, "time.pickerStep");
    return zx_number(fmax(0, picker_clamp(anchor)));
  }
  double column = zx_check_number(args, count, 2, "time.pickerStep");
  double delta = zx_check_number(args, count, 3, "time.pickerStep");
  double rows = column == 0 ? 24 : 60;
  double row = fmod(fmod(picker_part(minute, column) + delta, rows) + rows, rows);
  return zx_number(picker_pick(minute, column, row));
}

static ZxValue native_picker_offset(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                    size_t count) {
  (void)r;
  (void)self;
  double row = zx_check_number(args, count, 0, "time.pickerOffset");
  double visible = zx_check_number(args, count, 1, "time.pickerOffset");
  double rows = zx_check_number(args, count, 2, "time.pickerOffset");
  double limit = (rows - visible) * 36, middle = row * 36 - (visible - 1) * 18;
  return zx_number(isnan(limit) || isnan(middle) ? NAN : fmax(0, fmin(limit, middle)));
}

static ZxValue native_parse_utc(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                size_t count) {
  (void)r;
  (void)self;
  return zx_number(parse_utc(string_arg(args, count, "time.parseUtc")));
}

static ZxValue native_format_utc(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                 size_t count) {
  (void)self;
  return format_utc(r, zx_check_number(args, count, 0, "time.formatUtc"));
}

static ZxValue native_parse_rfc3339(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                    size_t count) {
  (void)r;
  (void)self;
  return zx_number(parse_rfc3339(string_arg(args, count, "time.parseRfc3339")));
}

static ZxValue native_now(ZxRuntime *r, ZxValue self, const ZxValue *args,
                          size_t count) {
  (void)self;
  (void)args;
  (void)count;
  return zx_number(now(r));
}

static ZxValue native_today(ZxRuntime *r, ZxValue self, const ZxValue *args,
                            size_t count) {
  (void)self;
  (void)args;
  (void)count;
  return zx_number(local_date(r, local_time(r, now(r))));
}

static ZxValue native_local_date(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                 size_t count) {
  (void)self;
  double seconds = zx_check_number(args, count, 0, "time.localDate");
  return zx_number(local_date(r, local_time(r, seconds)));
}

static ZxValue native_local_minute(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                   size_t count) {
  (void)self;
  double seconds = zx_check_number(args, count, 0, "time.localMinute");
  return zx_number(local_minute(r, local_time(r, seconds)));
}

static ZxValue native_clock_text(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                 size_t count) {
  (void)self;
  double minute = zx_check_number(args, count, 0, "time.clockText");
  if (minute < 0 || minute >= 1440) {
    return zx_utf8(r, "");
  }
  double hour = floor(minute / 60), remainder = fmod(minute, 60);
  ZxValue hour_text = append_number(r, zx_utf8(r, hour < 10 ? "0" : ""), hour);
  ZxValue prefix = add(r, hour_text, zx_utf8(r, remainder < 10 ? ":0" : ":"));
  return append_number(r, prefix, remainder);
}

static ZxValue native_clock_minute(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                   size_t count) {
  (void)r;
  (void)self;
  const ZxHeap *text = string_arg(args, count, "time.clockMinute");
  if (text->length != 5 || unit(text, 2) != ':') {
    return zx_number(-1);
  }
  int hour = digits(text, 0, 2), minute = digits(text, 3, 5);
  return zx_number(
      hour >= 0 && hour < 24 && minute >= 0 && minute < 60 ? hour * 60 + minute : -1);
}

static ZxValue native_date_text(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                size_t count) {
  (void)self;
  double date = zx_check_number(args, count, 0, "time.dateText");
  double month = fmod(floor(date / 100), 100), day = fmod(date, 100);
  ZxValue year = zx_text(r, zx_number(floor(date / 10000)));
  ZxValue year_month =
      append_number(r, add(r, year, zx_utf8(r, month < 10 ? "-0" : "-")), month);
  return append_number(r, add(r, year_month, zx_utf8(r, day < 10 ? "-0" : "-")), day);
}

static ZxValue native_from_local_minute(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                        size_t count) {
  (void)self;
  double date = zx_check_number(args, count, 0, "time.fromLocalMinute");
  double minute = zx_check_number(args, count, 1, "time.fromLocalMinute");
  return zx_number(from_local_minute(r, date, minute));
}

void zx_time_register(ZxRuntime *r, void *host) {
  (void)host;
  zx_register_native(r, "time.weekday", native_weekday);
  zx_register_native(r, "time.lastDayOfMonth", native_last_day);
  zx_register_native(r, "time.calendarDate", native_calendar_date);
  zx_register_native(r, "time.containsDay", native_contains_day);
  zx_register_native(r, "time.dayOrdinal", native_day_ordinal);
  zx_register_native(r, "time.durationText", native_duration);
  zx_register_native(r, "time.monthStart", native_month_start);
  zx_register_native(r, "time.monthGrid", native_month_grid);
  zx_register_native(r, "time.pickerClamp", native_picker_clamp);
  zx_register_native(r, "time.pickerPart", native_picker_part);
  zx_register_native(r, "time.pickerPick", native_picker_pick);
  zx_register_native(r, "time.pickerStep", native_picker_step);
  zx_register_native(r, "time.pickerOffset", native_picker_offset);
  zx_register_native(r, "time.parseRfc3339", native_parse_rfc3339);
  zx_register_native(r, "time.formatUtc", native_format_utc);
  zx_register_native(r, "time.parseUtc", native_parse_utc);
  zx_register_native(r, "time.now", native_now);
  zx_register_native(r, "time.today", native_today);
  zx_register_native(r, "time.localDate", native_local_date);
  zx_register_native(r, "time.localMinute", native_local_minute);
  zx_register_native(r, "time.clockText", native_clock_text);
  zx_register_native(r, "time.clockMinute", native_clock_minute);
  zx_register_native(r, "time.dateText", native_date_text);
  zx_register_native(r, "time.fromLocalMinute", native_from_local_minute);
}
