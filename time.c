#include <math.h>
#include <stddef.h>
#include <ziran_value.h>

/* Date arithmetic ported from the retired native time provider. Text and
 * values go through the shared value API, so the module compiles into
 * portable ZX for the native and browser runners alike. */

static double undefined_number(void) {
  return 0.0 / 0.0;
}

/* NaN-aware fmax and fmin replacements; portable C avoids the host macros. */
static double higher(double left, double right) {
  if (left != left) {
    return right;
  }
  if (right != right) {
    return left;
  }
  return left > right ? left : right;
}

static double lower(double left, double right) {
  if (left != left) {
    return right;
  }
  if (right != right) {
    return left;
  }
  return left < right ? left : right;
}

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

/* Converts a day ordinal to a proleptic Gregorian YYYYMMDD value. */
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

/* Converts a Gregorian YYYYMMDD date to a day ordinal. */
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
  while (index > 0 && bits != 0 && bits != -1 && bits - bits == 0) {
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
  return value != floor(value) || value < 0 ? -1 : lower(1439, value);
}

static double picker_part(double minute, double column) {
  return column == 0 ? floor(minute / 60) : fmod(minute, 60);
}

static double picker_pick(double minute, double column, double row) {
  if (row != floor(row) || row < 0 || row >= (column == 0 ? 24 : 60)) {
    return minute;
  }
  minute = higher(0, minute);
  return column == 0 ? row * 60 + fmod(minute, 60) : floor(minute / 60) * 60 + row;
}

static const int month_lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

static double unit(zx_value text, double at) {
  return at < zxv_length(text) ? zxv_char_code(text, at) : 0;
}

static int digits(zx_value text, double from, double end) {
  int value = 0;
  for (double at = from; at < end; at++) {
    int digit = (int)unit(text, at) - '0';
    if (digit < 0 || digit > 9) {
      return -1;
    }
    value = value * 10 + digit;
  }
  return value;
}

/* UTC and RFC 3339 both validate bounded civil calendar fields. */
static double timestamp_base(zx_value text) {
  if (zxv_length(text) < 19 || (int)unit(text, 4) != '-' || (int)unit(text, 7) != '-' ||
      (int)unit(text, 13) != ':' || (int)unit(text, 16) != ':') {
    return undefined_number();
  }
  int year = digits(text, 0, 4), month = digits(text, 5, 7), day = digits(text, 8, 10);
  int hour = digits(text, 11, 13), minute = digits(text, 14, 16),
      second = digits(text, 17, 19);
  int leap = month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  if (year < 1 || month < 1 || month > 12 || day < 1 ||
      day > month_lengths[month - 1] + leap || hour < 0 || hour > 23 || minute < 0 ||
      minute > 59 || second < 0 || second > 59) {
    return undefined_number();
  }
  year -= month <= 2;
  int era = year / 400;
  int year_of_era = year % 400;
  int month_index = month + (month > 2 ? -3 : 9);
  int ordinal = era * 146097 + year_of_era * 365 + year_of_era / 4 - year_of_era / 100 +
                (153 * month_index + 2) / 5 + day - 1 - 719468;
  return ordinal * 86400000.0 + (hour * 3600 + minute * 60 + second) * 1000.0;
}

static double parse_utc(zx_value text) {
  double length = zxv_length(text);
  if ((length != 20 && length != 24) || (int)unit(text, 10) != 'T' ||
      (int)unit(text, length - 1) != 'Z' ||
      (length == 24 && (int)unit(text, 19) != '.')) {
    return undefined_number();
  }
  int fraction = length == 24 ? digits(text, 20, 23) : 0;
  return fraction < 0 ? undefined_number() : timestamp_base(text) + fraction;
}

static double parse_rfc3339(zx_value text) {
  int separator = (int)unit(text, 10);
  if (separator != 'T' && separator != 't') {
    return undefined_number();
  }
  double base = timestamp_base(text);
  if (base != base) {
    return undefined_number();
  }
  double length = zxv_length(text);
  double at = 19;
  int fraction = 0;
  if ((int)unit(text, at) == '.') {
    at++;
    double first = at;
    while (at < length) {
      int digit = (int)unit(text, at) - '0';
      if (digit < 0 || digit > 9) {
        break;
      }
      if (at - first < 3) {
        fraction = fraction * 10 + digit;
      }
      at++;
    }
    if (at == first) {
      return undefined_number();
    }
    for (double used = at - first; used < 3; used++) {
      fraction *= 10;
    }
  }
  int sign = (int)unit(text, at);
  if ((sign == 'Z' || sign == 'z') && at + 1 == length) {
    return base + fraction;
  }
  if ((sign != '+' && sign != '-') || length - at != 6 ||
      (int)unit(text, at + 3) != ':') {
    return undefined_number();
  }
  int hours = digits(text, at + 1, at + 3), minutes = digits(text, at + 4, at + 6);
  if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) {
    return undefined_number();
  }
  return base + fraction - (hours * 60 + minutes) * 60000.0 * (sign == '-' ? -1 : 1);
}

static zx_value number_text(double value) {
  return zxv_to_string(zxv_number(value));
}

static zx_value two_digit(double value) {
  return value < 10 ? zxv_concat(zxv_string("0"), number_text(value))
                    : number_text(value);
}

static zx_value three_digit(double value) {
  if (value < 10) {
    return zxv_concat(zxv_string("00"), number_text(value));
  }
  return value < 100 ? zxv_concat(zxv_string("0"), number_text(value))
                     : number_text(value);
}

static zx_value four_digit(double value) {
  if (value < 10) {
    return zxv_concat(zxv_string("000"), number_text(value));
  }
  if (value < 100) {
    return zxv_concat(zxv_string("00"), number_text(value));
  }
  return value < 1000 ? zxv_concat(zxv_string("0"), number_text(value))
                      : number_text(value);
}

/* Formats four-digit years and includes milliseconds when nonzero. */
static zx_value format_utc(double milliseconds) {
  if (floor(milliseconds) != milliseconds || milliseconds < -62135596800000.0 ||
      milliseconds > 253402300799999.0) {
    return zxv_string("");
  }
  double ordinal = floor(milliseconds / 86400000);
  int date = (int)calendar_date(ordinal);
  int time = (int)(milliseconds - ordinal * 86400000);
  int seconds = time / 1000, fraction = time % 1000;
  zx_value text = zxv_concat(four_digit(date / 10000), zxv_string("-"));
  text = zxv_concat(text, two_digit(date / 100 % 100));
  text = zxv_concat(text, zxv_string("-"));
  text = zxv_concat(text, two_digit(date % 100));
  text = zxv_concat(text, zxv_string("T"));
  text = zxv_concat(text, two_digit(seconds / 3600));
  text = zxv_concat(text, zxv_string(":"));
  text = zxv_concat(text, two_digit(seconds / 60 % 60));
  text = zxv_concat(text, zxv_string(":"));
  text = zxv_concat(text, two_digit(seconds % 60));
  if (fraction) {
    text = zxv_concat(text, zxv_string("."));
    text = zxv_concat(text, three_digit(fraction));
  }
  return zxv_concat(text, zxv_string("Z"));
}

static double local_field(zx_value local, const char *name) {
  return zxv_as_number(zxv_get(local, zxv_string(name)));
}

static double local_date_value(zx_value local) {
  return local_field(local, "year") * 10000.0 + local_field(local, "month") * 100 +
         local_field(local, "day");
}

static double local_minute_value(zx_value local) {
  return local_field(local, "hour") * 60 + local_field(local, "minute") + 1;
}

/* Uses the first occurrence of a repeated wall time and rejects a skipped
 * time. Platform zone data decides historical offsets on every runner. */
static double from_local_minute(double date, double minute) {
  double day = day_ordinal(date);
  if (date < 10101 || calendar_date(day) != date || minute < 0 || minute >= 1440 ||
      minute != floor(minute)) {
    return undefined_number();
  }
  double wall = day * 86400 + minute * 60, result = undefined_number();
  for (int i = -2; i <= 2; i++) {
    double bias = local_field(zxv_local_time(wall + i * 86400), "offset");
    double candidate = wall + bias * 60;
    zx_value local = zxv_local_time(candidate);
    if (local_date_value(local) == date && local_minute_value(local) == minute + 1 &&
        (result != result || candidate < result)) {
      result = candidate;
    }
  }
  return result;
}

/* Report values the way the native diagnostics named them. */
static const char *type_name(zx_value value) {
  if (zxv_is_number(value)) {
    return "number";
  }
  if (zxv_is_string(value)) {
    return "string";
  }
  if (zxv_is_array(value)) {
    return "table";
  }
  if (zxv_equal(value, zxv_null()) ||
      zxv_equal(zxv_typeof(value), zxv_string("undefined"))) {
    return "nil";
  }
  zx_value type = zxv_typeof(value);
  if (zxv_equal(type, zxv_string("boolean"))) {
    return "boolean";
  }
  if (zxv_equal(type, zxv_string("function"))) {
    return "function";
  }
  return "table";
}

static double checked_number(zx_value value, double index, const char *name) {
  if (!zxv_is_number(value)) {
    zx_value message = zxv_concat(zxv_string("bad argument #"), number_text(index + 1));
    message = zxv_concat(message, zxv_string(" to '"));
    message = zxv_concat(message, zxv_string(name));
    message = zxv_concat(message, zxv_string("' (number expected, got "));
    message = zxv_concat(message, zxv_string(type_name(value)));
    zxv_throw(zxv_concat(message, zxv_string(")")));
  }
  return zxv_as_number(value);
}

static double optional_number(zx_value value, double index, const char *name) {
  if (zxv_equal(value, zxv_undefined()) || zxv_equal(value, zxv_null())) {
    return 0;
  }
  return checked_number(value, index, name);
}

static zx_value checked_text(zx_value value, const char *name) {
  if (!zxv_is_string(value)) {
    zxv_throw(zxv_concat(zxv_string(name), zxv_string(" requires a string")));
  }
  return value;
}

zx_value zx_time_weekday(zx_value day) {
  return zxv_number(weekday(checked_number(day, 0, "time.weekday")));
}

zx_value zx_time_last_day(zx_value year, zx_value month) {
  double year_number = checked_number(year, 0, "time.lastDayOfMonth");
  double month_number = checked_number(month, 1, "time.lastDayOfMonth");
  return zxv_number(last_day(year_number, month_number));
}

zx_value zx_time_calendar_date(zx_value day) {
  return zxv_number(calendar_date(checked_number(day, 0, "time.calendarDate")));
}

zx_value zx_time_contains_day(zx_value mask, zx_value index) {
  double mask_number = checked_number(mask, 0, "time.containsDay");
  double index_number = checked_number(index, 1, "time.containsDay");
  return zxv_number(contains_day(mask_number, index_number));
}

zx_value zx_time_day_ordinal(zx_value date) {
  return zxv_number(day_ordinal(checked_number(date, 0, "time.dayOrdinal")));
}

zx_value zx_time_duration_text(zx_value seconds) {
  double value = checked_number(seconds, 0, "time.durationText");
  value = value != value ? value : higher(0, floor(value));
  int hours = value >= 3600;
  double whole = floor(value / (hours ? 3600 : 60));
  double remainder = fmod(floor(value / (hours ? 60 : 1)), 60);
  zx_value text = zxv_concat(number_text(whole), zxv_string(hours ? "h " : "m "));
  if (remainder < 10) {
    text = zxv_concat(text, zxv_string("0"));
  }
  text = zxv_concat(text, number_text(remainder));
  return zxv_concat(text, zxv_string(hours ? "m" : "s"));
}

zx_value zx_time_month_start(zx_value date, zx_value offset) {
  double date_number = checked_number(date, 0, "time.monthStart");
  double offset_number = optional_number(offset, 1, "time.monthStart");
  return zxv_number(month_start(date_number, offset_number));
}

zx_value zx_time_month_grid(zx_value date, zx_value offset, zx_value first_weekday) {
  double date_number = checked_number(date, 0, "time.monthGrid");
  double offset_number = optional_number(offset, 1, "time.monthGrid");
  double first_weekday_number = optional_number(first_weekday, 2, "time.monthGrid");
  double first = month_start(date_number, offset_number);
  double year = floor(first / 10000), month = fmod(floor(first / 100), 100);
  double days = 0, leading = 0;
  zx_value weeks = zxv_array();
  if (first) {
    days = last_day(year, month);
    leading = fmod(weekday(day_ordinal(first)) - first_weekday_number + 7, 7);
    double rows = ceil((leading + days) / 7);
    for (double row = 0; row < rows; row++) {
      zx_value cells = zxv_array();
      for (double col = 0; col < 7; col++) {
        double day = row * 7 + col - leading + 1;
        zxv_set(cells, zxv_number(col),
                zxv_number(day >= 1 && day <= days ? first + day - 1 : 0));
      }
      zxv_set(weeks, zxv_number(row), cells);
    }
  }
  zx_value result = zxv_object();
  zxv_set(result, zxv_string("year"), zxv_number(year));
  zxv_set(result, zxv_string("month"), zxv_number(month));
  zxv_set(result, zxv_string("first"), zxv_number(first));
  zxv_set(result, zxv_string("days"), zxv_number(days));
  zxv_set(result, zxv_string("leading"), zxv_number(leading));
  zxv_set(result, zxv_string("weeks"), weeks);
  return result;
}

zx_value zx_time_picker_clamp(zx_value value) {
  return zxv_number(picker_clamp(checked_number(value, 0, "time.pickerClamp")));
}

zx_value zx_time_picker_part(zx_value value, zx_value column) {
  double minute = picker_clamp(checked_number(value, 0, "time.pickerPart"));
  double column_number = checked_number(column, 1, "time.pickerPart");
  return zxv_number(minute < 0 ? -1 : picker_part(minute, column_number));
}

zx_value zx_time_picker_pick(zx_value value, zx_value column, zx_value row) {
  double minute = picker_clamp(checked_number(value, 0, "time.pickerPick"));
  double column_number = checked_number(column, 1, "time.pickerPick");
  double row_number = checked_number(row, 2, "time.pickerPick");
  return zxv_number(picker_pick(minute, column_number, row_number));
}

zx_value zx_time_picker_step(zx_value value, zx_value anchor, zx_value column,
                             zx_value delta) {
  double minute = picker_clamp(checked_number(value, 0, "time.pickerStep"));
  if (minute < 0) {
    double anchor_number = checked_number(anchor, 1, "time.pickerStep");
    return zxv_number(higher(0, picker_clamp(anchor_number)));
  }
  double column_number = checked_number(column, 2, "time.pickerStep");
  double delta_number = checked_number(delta, 3, "time.pickerStep");
  double rows = column_number == 0 ? 24 : 60;
  double row =
      fmod(fmod(picker_part(minute, column_number) + delta_number, rows) + rows, rows);
  return zxv_number(picker_pick(minute, column_number, row));
}

zx_value zx_time_picker_offset(zx_value row, zx_value visible, zx_value rows) {
  double row_number = checked_number(row, 0, "time.pickerOffset");
  double visible_number = checked_number(visible, 1, "time.pickerOffset");
  double rows_number = checked_number(rows, 2, "time.pickerOffset");
  double limit = (rows_number - visible_number) * 36;
  double middle = row_number * 36 - (visible_number - 1) * 18;
  return zxv_number(limit != limit || middle != middle
                        ? undefined_number()
                        : higher(0, lower(limit, middle)));
}

zx_value zx_time_parse_utc(zx_value text) {
  return zxv_number(parse_utc(checked_text(text, "time.parseUtc")));
}

zx_value zx_time_format_utc(zx_value milliseconds) {
  return format_utc(checked_number(milliseconds, 0, "time.formatUtc"));
}

zx_value zx_time_parse_rfc3339(zx_value text) {
  return zxv_number(parse_rfc3339(checked_text(text, "time.parseRfc3339")));
}

zx_value zx_time_now(void) {
  return zxv_number(floor(zxv_now() / 1000));
}

zx_value zx_time_today(void) {
  return zxv_number(local_date_value(zxv_local_time(floor(zxv_now() / 1000))));
}

zx_value zx_time_local_date(zx_value seconds) {
  double value = checked_number(seconds, 0, "time.localDate");
  return zxv_number(local_date_value(zxv_local_time(value)));
}

zx_value zx_time_local_minute(zx_value seconds) {
  double value = checked_number(seconds, 0, "time.localMinute");
  return zxv_number(local_minute_value(zxv_local_time(value)));
}

zx_value zx_time_clock_text(zx_value minute) {
  double value = checked_number(minute, 0, "time.clockText");
  if (value < 0 || value >= 1440) {
    return zxv_string("");
  }
  double hour = floor(value / 60), remainder = fmod(value, 60);
  zx_value hour_text = zxv_concat(zxv_string(hour < 10 ? "0" : ""), number_text(hour));
  zx_value prefix = zxv_concat(hour_text, zxv_string(remainder < 10 ? ":0" : ":"));
  return zxv_concat(prefix, number_text(remainder));
}

zx_value zx_time_clock_minute(zx_value text) {
  zx_value value = checked_text(text, "time.clockMinute");
  if (zxv_length(value) != 5 || (int)unit(value, 2) != ':') {
    return zxv_number(-1);
  }
  int hour = digits(value, 0, 2), minute = digits(value, 3, 5);
  return zxv_number(
      hour >= 0 && hour < 24 && minute >= 0 && minute < 60 ? hour * 60 + minute : -1);
}

zx_value zx_time_date_text(zx_value date) {
  double value = checked_number(date, 0, "time.dateText");
  double month = fmod(floor(value / 100), 100), day = fmod(value, 100);
  zx_value year = number_text(floor(value / 10000));
  zx_value year_month = zxv_concat(
      zxv_concat(year, zxv_string(month < 10 ? "-0" : "-")), number_text(month));
  return zxv_concat(zxv_concat(year_month, zxv_string(day < 10 ? "-0" : "-")),
                    number_text(day));
}

zx_value zx_time_from_local_minute(zx_value date, zx_value minute) {
  double date_number = checked_number(date, 0, "time.fromLocalMinute");
  double minute_number = checked_number(minute, 1, "time.fromLocalMinute");
  return zxv_number(from_local_minute(date_number, minute_number));
}
