/* Civil operations use YYYYMMDD integers. No timezone or host clock is implicit. */
#include "gregorian.h"
#include <zx.h>

static int valid_date(double date) {
  if (!(date >= 10101 && date <= 99991231 && floor(date) == date)) {
    return 0;
  }
  int n = (int)date;
  return n % 100 >= 1 && n % 100 <= ziran_days_in_month(n / 10000, n / 100 % 100);
}

static double shift_days(double date, double delta) {
  if (!valid_date(date) || !(fabs(delta) <= 3652058 && floor(delta) == delta)) {
    return 0.0 / 0.0;
  }
  double result = ziran_calendar_date(ziran_day_ordinal(date) + delta);
  return valid_date(result) ? result : 0.0 / 0.0;
}

/* Calendar arithmetic clamps the day. Recurrence expansion skips missing days. */
static double month_candidate(int date, int delta, int clamp) {
  int month = date / 10000 * 12 + date / 100 % 100 - 1 + delta;
  if (month < 12 || month >= 120000) {
    return 0.0 / 0.0;
  }
  int year = month / 12, m = month % 12 + 1, day = date % 100,
      last = ziran_days_in_month(year, m);
  if (day > last) {
    if (!clamp) {
      return 0;
    }
    day = last;
  }
  return year * 10000 + m * 100 + day;
}

static double shift_months(double date, double delta) {
  if (!valid_date(date) || !(fabs(delta) < 120000 && floor(delta) == delta)) {
    return 0.0 / 0.0;
  }
  return month_candidate((int)date, (int)delta, 1);
}

/* ISO week-year is the year of the Thursday in the same Monday-based week. */
static double iso_week(double date) {
  if (!valid_date(date)) {
    return 0.0 / 0.0;
  }
  double day = ziran_day_ordinal(date);
  int weekday = (ziran_days_weekday(day) + 6) % 7 + 1;
  double thursday = day + 4 - weekday;
  double year = floor(ziran_calendar_date(thursday) / 10000);
  double week = 1 + floor((thursday - ziran_days_from_civil(year, 1, 1)) / 7);
  return year * 1000 + week * 10 + weekday;
}

static double occurrence(double start, zx_value frequency, double interval,
                         double index) {
  if (!valid_date(start) ||
      !(interval >= 1 && interval <= 3652058 && floor(interval) == interval &&
        index >= 0 && index <= 3652058 && floor(index) == index)) {
    return 0.0 / 0.0;
  }
  if (zxv_same(frequency, zxv_string("DAILY"))) {
    return shift_days(start, interval * index);
  }
  if (zxv_same(frequency, zxv_string("WEEKLY"))) {
    return shift_days(start, 7 * interval * index);
  }
  if (zxv_same(frequency, zxv_string("YEARLY"))) {
    interval *= 12;
  } else if (!zxv_same(frequency, zxv_string("MONTHLY"))) {
    return 0.0 / 0.0;
  }
  for (double delta = 0; delta < 120000; delta += interval) {
    double next = month_candidate((int)start, (int)delta, 0);
    if (next != next) {
      return next;
    }
    if (next != 0 && index-- == 0) {
      return next;
    }
  }
  return 0.0 / 0.0;
}

static double overlap(double start, double end, double other_start, double other_end) {
  if (!(start <= end && other_start <= other_end)) {
    return 0.0 / 0.0;
  }
  double first = start > other_start ? start : other_start;
  double last = end < other_end ? end : other_end;
  return last > first ? last - first : 0;
}

static void zx_module_init(void) {
  zxv_export("addDays", zxv_callback(shift_days));
  zxv_export("addMonths", zxv_callback(shift_months));
  zxv_export("isoWeekDate", zxv_callback(iso_week));
  zxv_export("occurrence", zxv_callback(occurrence));
  zxv_export("overlap", zxv_callback(overlap));
  zxv_type_source(
      "export declare function addDays(date: number, days: number): number;\n"
      "export declare function addMonths(date: number, months: number): number;\n"
      "export declare function isoWeekDate(date: number): number;\n"
      "export declare function occurrence(start: number, frequency: string, interval: "
      "number, index: number): number;\n"
      "export declare function overlap(start: number, end: number, otherStart: number, "
      "otherEnd: number): number;\n");
}
