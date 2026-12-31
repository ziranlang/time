#ifndef ZIRAN_TIME_UTC_FORMAT_H
#define ZIRAN_TIME_UTC_FORMAT_H

#include "gregorian.h"

static inline void zx_utc_digits(char *end, int value, int count) {
  while (count > 0) {
    --count;
    end[count] = (char)('0' + value % 10);
    value /= 10;
  }
}

/* Write a NUL-terminated UTC timestamp into 25 bytes. Return its length, or
 * zero for non-integral milliseconds or dates outside years 0001..9999.
 * Fixed precision keeps the .000 suffix even on whole seconds. */
static inline int zx_format_utc(char *out, double milliseconds, int fixed_millis) {
  if (floor(milliseconds) != milliseconds || milliseconds < -62135596800000.0 ||
      milliseconds > 253402300799999.0) {
    out[0] = 0;
    return 0;
  }
  double ordinal = floor(milliseconds / 86400000);
  int date = (int)ziran_calendar_date(ordinal);
  int time = (int)(milliseconds - ordinal * 86400000);
  int seconds = time / 1000, fraction = time % 1000;
  zx_utc_digits(out, date / 10000, 4);
  out[4] = '-';
  zx_utc_digits(out + 5, date / 100 % 100, 2);
  out[7] = '-';
  zx_utc_digits(out + 8, date % 100, 2);
  out[10] = 'T';
  zx_utc_digits(out + 11, seconds / 3600, 2);
  out[13] = ':';
  zx_utc_digits(out + 14, seconds / 60 % 60, 2);
  out[16] = ':';
  zx_utc_digits(out + 17, seconds % 60, 2);
  int length = 19;
  if (fraction || fixed_millis) {
    out[19] = '.';
    zx_utc_digits(out + 20, fraction, 3);
    length = 23;
  }
  out[length] = 'Z';
  out[length + 1] = 0;
  return length + 1;
}
#endif
