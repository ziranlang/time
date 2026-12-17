#ifndef ZIRAN_GREGORIAN_H
#define ZIRAN_GREGORIAN_H

#include <math.h>

static inline int ziran_is_leap_year(int y) {
  return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

static inline int ziran_days_in_month(int y, int m) {
  static const int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ziran_is_leap_year(y)) {
    return 29;
  }
  return m >= 1 && m <= 12 ? dim[m - 1] : 0;
}

static inline long long ziran_days_before_year(int y) {
  long long yy = (long long)y - 1;
  return yy * 365 + (long long)floor(yy / 4.0) - (long long)floor(yy / 100.0) +
         (long long)floor(yy / 400.0);
}

static inline long long ziran_days_before_month(int y, int m) {
  static const int dbm[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  return dbm[m - 1] + (m > 2 && ziran_is_leap_year(y) ? 1 : 0);
}

static inline long long ziran_ymd_to_ord(int y, int m, int d) {
  return ziran_days_before_year(y) + ziran_days_before_month(y, m) + d;
}

static inline int ziran_weekday_of(int y, int m, int d) {
  return (int)(((ziran_ymd_to_ord(y, m, d) - 1) % 7 + 7) %
               7); /* 0 = Monday .. 6 = Sunday */
}

/* Converts a day ordinal to a proleptic Gregorian YYYYMMDD value. */
static inline double ziran_calendar_date(double day) {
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
static inline double ziran_day_ordinal(double date) {
  double month = fmod(floor(date / 100), 100);
  double year = floor(date / 10000) - (month <= 2 ? 1 : 0);
  double era = floor(year / 400);
  double year_of_era = year - era * 400;
  double month_index = month + (month > 2 ? -3 : 9);
  double day_of_year = floor((153 * month_index + 2) / 5) + fmod(date, 100) - 1;
  return era * 146097 + year_of_era * 365 + floor(year_of_era / 4) -
         floor(year_of_era / 100) + day_of_year - 719468;
}

/* Ordinal 1 is January 1 of year 1. Callers enforce their public date range. */
static inline void ziran_ord_to_ymd(long long n, int *y, int *m, int *d) {
  double date = ziran_calendar_date((double)n - 719163);
  *y = (int)floor(date / 10000);
  int tail = (int)(date - *y * 10000.0);
  *m = tail / 100;
  *d = tail % 100;
}

/* Days from 1970-01-01 to a proleptic Gregorian date. The year is any
 * integral binary64 and the day may run past the month in either direction,
 * so callers can normalize overflowing fields and range-check the result. */
static inline double ziran_days_from_civil(double year, int month, double day) {
  static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  double previous = year - 1;
  double days = 365 * (year - 1970) + floor(previous / 4) - floor(previous / 100) +
                floor(previous / 400) - 477;
  days += before[month - 1] + day - 1;
  if (month > 2 && !fmod(year, 4) && (fmod(year, 100) || !fmod(year, 400))) {
    days++;
  }
  return days;
}

/* The proleptic Gregorian date of an integral day count from 1970-01-01. */
static inline void ziran_civil_from_days(double days, double *year, int *month,
                                         int *day) {
  double date = ziran_calendar_date(days);
  *year = floor(date / 10000);
  int tail = (int)(date - *year * 10000);
  *month = tail / 100;
  *day = tail % 100;
}

/* Weekday of a day count from 1970-01-01: 0 = Sunday .. 6 = Saturday. */
static inline int ziran_days_weekday(double days) {
  double weekday = fmod(days + 4, 7);
  return (int)(weekday < 0 ? weekday + 7 : weekday);
}
#endif
