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

static double ordinal_in_year(double date) {
  if (!valid_date(date)) {
    return 0.0 / 0.0;
  }
  int n = (int)date;
  return ziran_days_before_month(n / 10000, n / 100 % 100) + n % 100;
}

/* Integer Julian day number at noon on the supplied Gregorian date. */
static double julian_day(double date) {
  return valid_date(date) ? ziran_day_ordinal(date) + 2440588 : 0.0 / 0.0;
}

/* March-based cycles have 1461 days and put the leap day at the end. */
static double julian_date(double date) {
  if (!valid_date(date)) {
    return 0.0 / 0.0;
  }
  int day = (int)julian_day(date) + 32082;
  int y = (4 * day + 3) / 1461;
  int rest = day - 1461 * y / 4;
  int m = (5 * rest + 2) / 153;
  int d = rest - (153 * m + 2) / 5 + 1;
  return (y - 4800 + m / 10) * 10000 + (m + 3 - 12 * (m / 10)) * 100 + d;
}

static double buddhist_date(double date) {
  return valid_date(date) ? date + 5430000 : 0.0 / 0.0;
}

static void zx_module_init(void) {
  zxv_export("dayOfYear", zxv_callback(ordinal_in_year));
  zxv_export("julianDayNumber", zxv_callback(julian_day));
  zxv_export("julianDate", zxv_callback(julian_date));
  zxv_export("buddhistDate", zxv_callback(buddhist_date));
  zxv_export("addDays", zxv_callback(shift_days));
  zxv_export("addMonths", zxv_callback(shift_months));
  zxv_export("isoWeekDate", zxv_callback(iso_week));
  zxv_export("occurrence", zxv_callback(occurrence));
  zxv_export("overlap", zxv_callback(overlap));
  zxv_type_source(
      "export declare function dayOfYear(date: number): number;\n"
      "export declare function julianDayNumber(date: number): number;\n"
      "export declare function julianDate(date: number): number;\n"
      "export declare function buddhistDate(date: number): number;\n"
      "export declare function addDays(date: number, days: number): number;\n"
      "export declare function addMonths(date: number, months: number): number;\n"
      "export declare function isoWeekDate(date: number): number;\n"
      "export declare function occurrence(start: number, frequency: string, interval: "
      "number, index: number): number;\n"
      "export declare function overlap(start: number, end: number, otherStart: number, "
      "otherEnd: number): number;\n");
}
