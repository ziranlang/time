/* RFC 5545 sections 3.3.10 and 3.8.5.3. All arithmetic stays in DTSTART's
 * civil frame. A UTC suffix is explicit and no host timezone is consulted. */
#include "gregorian.h"
#include <stdlib.h>
#include <string.h>
#include <zx.h>

enum { YEARLY, MONTHLY, WEEKLY, DAILY, HOURLY, MINUTELY, SECONDLY };

enum {
  FREQ,
  INTERVAL,
  COUNT,
  UNTIL,
  WKST,
  MONTH,
  WEEK,
  YDAY,
  MDAY,
  DAY,
  HOUR,
  MINUTE,
  SECOND,
  POS,
  PARTS
};

typedef struct {
  int date, seconds, width;
} Stamp;

typedef struct {
  Stamp start, end;
  int freq, step, count, wkst, ordinal;
  unsigned char seen[PARTS], month[13], week[107], yday[733], mday[63], day[749],
      pos[733];
  int hours[24], minutes[60], seconds[60], nh, nm, ns;
} Rule;

static int digits(const char *s, int n) {
  int v = 0;
  for (int i = 0; i < n; i++) {
    if (s[i] < '0' || s[i] > '9') {
      return -1;
    }
    v = v * 10 + s[i] - '0';
  }
  return v;
}

static int stamp(const char *s, Stamp *t) {
  int n = strlen(s);
  if (n != 8 && n != 15 && !(n == 16 && s[15] == 'Z')) {
    return 0;
  }
  int date = digits(s, 8);
  if (date < 10101 || date % 100 < 1 ||
      date % 100 > ziran_days_in_month(date / 10000, date / 100 % 100)) {
    return 0;
  }
  t->date = date;
  t->width = n;
  t->seconds = 0;
  if (n == 8) {
    return 1;
  }
  int h = digits(s + 9, 2), m = digits(s + 11, 2), b = digits(s + 13, 2);
  if (s[8] != 'T' || h < 0 || h > 23 || m < 0 || m > 59 || b < 0 || b > 60) {
    return 0;
  }
  t->seconds = h * 3600 + m * 60 + (b == 60 ? 59 : b);
  return 1;
}

static int weekday_name(const char *s) {
  const char *names = "MOTUWETHFRSASU";
  if (strlen(s) != 2) {
    return -1;
  }
  for (int i = 0; i < 7; i++) {
    if (names[2 * i] == s[0] && names[2 * i + 1] == s[1]) {
      return i;
    }
  }
  return -1;
}

static int part_value(Rule *r, int k, const char *s) {
  static const char *freqs[] = {"YEARLY", "MONTHLY",  "WEEKLY",  "DAILY",
                                "HOURLY", "MINUTELY", "SECONDLY"};
  if (k == FREQ) {
    for (int i = 0; i <= SECONDLY; i++) {
      if (!strcmp(s, freqs[i])) {
        r->freq = i;
        return 1;
      }
    }
    return 0;
  }
  if (k == WKST) {
    r->wkst = weekday_name(s);
    return r->wkst >= 0;
  }
  if (k == UNTIL) {
    return stamp(s, &r->end) && r->end.width == r->start.width;
  }
  int sign = 1;
  if (*s == '+' || *s == '-') {
    if (!((k >= WEEK && k <= DAY) || k == POS)) {
      return 0;
    }
    if (*s == '-') {
      sign = -1;
    }
    s++;
    if (*s < '0' || *s > '9') {
      return 0;
    }
  }
  int v = 0, n = 0;
  while (*s >= '0' && *s <= '9') {
    int d = *s++ - '0';
    if (v > 214748364 || (v == 214748364 && d > 7)) {
      return 0;
    }
    v = v * 10 + d;
    n++;
  }
  if (k == DAY) {
    int wd = weekday_name(s);
    if (wd < 0 || n > 2 || (n && v == 0) || v > 53) {
      return 0;
    }
    if (n) {
      r->ordinal = 1;
    }
    r->day[(53 + sign * v) * 7 + wd] = 1;
    return 1;
  }
  if (*s || !n) {
    return 0;
  }
  if (k == COUNT) {
    r->count = v;
    return v > 0;
  }
  if (k == INTERVAL) {
    r->step = v;
    return v > 0;
  }
  if (n > 3 || (n > 2 && k != POS && k != YDAY)) {
    return 0;
  }
  if (k == HOUR && v < 24) {
    r->hours[v] = 1;
    return 1;
  }
  if (k == MINUTE && v < 60) {
    r->minutes[v] = 1;
    return 1;
  }
  if (k == SECOND && v <= 60) {
    r->seconds[v == 60 ? 59 : v] = 1;
    return 1;
  }
  if (!v) {
    return 0;
  }
  if (k == MONTH && v <= 12) {
    r->month[v] = 1;
  } else if (k == WEEK && v <= 53) {
    r->week[53 + sign * v] = 1;
  } else if (k == YDAY && v <= 366) {
    r->yday[366 + sign * v] = 1;
  } else if (k == MDAY && v <= 31) {
    r->mday[31 + sign * v] = 1;
  } else if (k == POS && v <= 366) {
    r->pos[366 + sign * v] = 1;
  } else {
    return 0;
  }
  return 1;
}

static int times(int *list, int size, int supplied, int initial) {
  int n = 0;
  for (int i = 0; i < size; i++) {
    if (supplied ? list[i] : i == initial) {
      list[n++] = i;
    }
  }
  return n;
}

static int parse(Rule *r, char *s) {
  static const char *keys[] = {
      "FREQ",      "INTERVAL",   "COUNT", "UNTIL",  "WKST",     "BYMONTH",  "BYWEEKNO",
      "BYYEARDAY", "BYMONTHDAY", "BYDAY", "BYHOUR", "BYMINUTE", "BYSECOND", "BYSETPOS"};
  if (!strncmp(s, "RRULE:", 6)) {
    s += 6;
  }
  r->step = 1;
  r->count = 2147483647;
  int by = 0;
  unsigned char *seen = r->seen;
  for (;;) {
    char *key = s;
    while (*s && *s != '=') {
      s++;
    }
    if (!*s) {
      return 0;
    }
    *s++ = 0;
    int k = 0;
    while (k < PARTS && strcmp(key, keys[k])) {
      k++;
    }
    if (k == PARTS || seen[k]) {
      return 0;
    }
    seen[k] = 1;
    if (k >= MONTH && k < POS) {
      by = 1;
    }
    char delim;
    do {
      char *val = s;
      while (*s && *s != ',' && *s != ';') {
        s++;
      }
      delim = *s;
      *s = 0;
      if (!part_value(r, k, val) || (delim == ',' && k < MONTH)) {
        return 0;
      }
      if (delim) {
        s++;
      }
    } while (delim == ',');
    if (!delim) {
      break;
    }
  }
  int f = r->freq;
  if (!seen[FREQ] || (seen[COUNT] && seen[UNTIL]) || (seen[POS] && !by) ||
      (seen[WEEK] && f != YEARLY) || (seen[YDAY] && f >= MONTHLY && f <= DAILY) ||
      (seen[MDAY] && f == WEEKLY) || (r->ordinal && (f > MONTHLY || seen[WEEK])) ||
      (r->start.width == 8 &&
       (f > DAILY || seen[HOUR] || seen[MINUTE] || seen[SECOND]))) {
    return 0;
  }
  int t = r->start.seconds;
  r->nh = f >= HOURLY ? 1 : times(r->hours, 24, seen[HOUR], t / 3600);
  r->nm = f >= MINUTELY ? 1 : times(r->minutes, 60, seen[MINUTE], t / 60 % 60);
  r->ns = f >= SECONDLY ? 1 : times(r->seconds, 60, seen[SECOND], t % 60);
  return 1;
}

/* Ordinal 1 is Monday. Week one contains January 4 for any WKST. */
static int week_start(int ord, int wkst) {
  return ord - (ord + 6 - wkst) % 7;
}

static int first_week(int y, int wkst) {
  return week_start((int)ziran_ymd_to_ord(y, 1, 4), wkst);
}

static int matches(Rule *r, int date, int ord) {
  int y = date / 10000, m = date / 100 % 100, d = date % 100, wd = (ord - 1) % 7;
  int yd = ord - (int)ziran_days_before_year(y), len = 365 + ziran_is_leap_year(y),
      dim = ziran_days_in_month(y, m);
  unsigned char *has = r->seen;
  if (has[MONTH] && !r->month[m]) {
    return 0;
  }
  if (has[MDAY] && !r->mday[31 + d] && !r->mday[31 + d - dim - 1]) {
    return 0;
  }
  if (has[YDAY] && !r->yday[366 + yd] && !r->yday[366 + yd - len - 1]) {
    return 0;
  }
  if (has[WEEK]) {
    int a = first_week(y, r->wkst), b = first_week(y + 1, r->wkst);
    if (ord < a) {
      b = a;
      a = first_week(y - 1, r->wkst);
    } else if (ord >= b) {
      a = b;
      b = first_week(y + 2, r->wkst);
    }
    if (!r->week[54 + (ord - a) / 7] && !r->week[52 - (b - ord - 1) / 7]) {
      return 0;
    }
  }
  if (has[DAY]) {
    if (r->freq == MONTHLY || has[MONTH]) {
      yd = d;
      len = dim;
    }
    return r->day[53 * 7 + wd] || r->day[(54 + (yd - 1) / 7) * 7 + wd] ||
           r->day[(52 - (len - yd) / 7) * 7 + wd];
  }
  int start = r->start.date;
  if (r->freq == WEEKLY) {
    return wd == ziran_weekday_of(start / 10000, start / 100 % 100, start % 100);
  }
  if (r->freq <= MONTHLY && !has[MDAY] && !has[YDAY] && !has[WEEK]) {
    return d == start % 100 &&
           (r->freq == MONTHLY || has[MONTH] || m == start / 100 % 100);
  }
  return 1;
}

static zx_value render(int date, int t, int width) {
  char buf[17];
  buf[8] = 'T';
  buf[15] = 'Z';
  for (int i = 7; i >= 0; i--) {
    buf[i] = '0' + date % 10;
    date /= 10;
  }
  int time = t / 3600 * 10000 + t / 60 % 60 * 100 + t % 60;
  for (int i = 14; i >= 9; i--) {
    buf[i] = '0' + time % 10;
    time /= 10;
  }
  buf[width] = 0;
  return zxv_string(buf);
}

/* A period is a sorted Cartesian product. Select ranks directly, including
 * negative positions, without allocating the product or emitting duplicates. */
static int emit(Rule *r, zx_value out, int *dates, int n, int base) {
  int nh = r->freq >= HOURLY ? 1 : r->nh, nm = r->freq >= MINUTELY ? 1 : r->nm,
      ns = r->freq >= SECONDLY ? 1 : r->ns;
  int size = n * nh * nm * ns;
  for (int i = 0; i < size; i++) {
    if (r->seen[POS]) {
      if (i >= 366 && i < size - 366) {
        i = size - 366;
      }
      if (!(i < 366 && r->pos[367 + i]) &&
          !(size - i <= 366 && r->pos[366 + i - size])) {
        continue;
      }
    }
    int date = dates[i / (nh * nm * ns)], t = base;
    if (r->freq < HOURLY) {
      t += 3600 * r->hours[i / (nm * ns) % nh];
    }
    if (r->freq < MINUTELY) {
      t += 60 * r->minutes[i / ns % nm];
    }
    if (r->freq < SECONDLY) {
      t += r->seconds[i % ns];
    }
    if (date < r->start.date || (date == r->start.date && t < r->start.seconds)) {
      continue;
    }
    if (r->seen[UNTIL] &&
        (date > r->end.date || (date == r->end.date && t > r->end.seconds))) {
      return 1;
    }
    zxv_set(out, zxv_number(zxv_length(out)), render(date, t, r->start.width));
    if (zxv_length(out) >= r->count) {
      return 1;
    }
  }
  return 0;
}

static int ordinal(int date) {
  return (int)ziran_ymd_to_ord(date / 10000, date / 100 % 100, date % 100);
}

static int calendar(int ord) {
  return (int)ziran_calendar_date(ord - 719163);
}

/* Repeated interval steps visit exactly one residue class modulo the
 * greatest common divisor of the stride and one day. Detect unreachable
 * clock filters before walking the calendar. */
static int reachable(Rule *r, int unit) {
  int period = 86400 / unit, step = r->step;
  while (step) {
    int rem = period % step;
    period = step;
    step = rem;
  }
  for (int t = (r->start.seconds / unit % period) * unit; t < 86400;
       t += period * unit) {
    if ((!r->seen[HOUR] || r->hours[t / 3600]) &&
        (r->freq < MINUTELY || !r->seen[MINUTE] || r->minutes[t / 60 % 60]) &&
        (r->freq < SECONDLY || !r->seen[SECOND] || r->seconds[t % 60])) {
      return 1;
    }
  }
  return 0;
}

static zx_value expand(Rule *r) {
  zx_value out = zxv_array();
  int dates[366];
  int start = r->start.date, first = ordinal(start),
      last = r->seen[UNTIL] ? ordinal(r->end.date) : 3652059;
  int f = r->freq;
  if (r->seen[POS]) {
    int days = f == YEARLY ? 366 : f == MONTHLY ? 31 : f == WEEKLY ? 7 : 1;
    int size = days * r->nh * r->nm * r->ns;
    int i = 1;
    while (i <= size && i <= 366 && !r->pos[366 + i] && !r->pos[366 - i]) {
      i++;
    }
    if (i > size || i > 366) {
      return out;
    }
  }
  if (f == WEEKLY) {
    first = week_start(first, r->wkst);
  }
  if (f > DAILY) {
    /* Keep the interval phase across midnight and filtered dates. */
    int unit = f == HOURLY ? 3600 : f == MINUTELY ? 60 : 1;
    if (!reachable(r, unit)) {
      return out;
    }
    double stride = (double)unit * r->step;
    double tick = r->start.seconds / unit * unit;
    int previous = 0, allowed = 0;
    while (tick < (last - first + 1) * 86400.0) {
      int day = (int)floor(tick / 86400), t = (int)(tick - day * 86400.0);
      if (first + day != previous) {
        previous = first + day;
        dates[0] = calendar(previous);
        allowed = matches(r, dates[0], previous);
      }
      int skip = 0;
      if (!allowed) {
        skip = 86400 - t;
      } else if (r->seen[HOUR] && !r->hours[t / 3600]) {
        skip = 3600 - t % 3600;
      } else if (f >= MINUTELY && r->seen[MINUTE] && !r->minutes[t / 60 % 60]) {
        skip = 60 - t % 60;
      } else if (f == SECONDLY && r->seen[SECOND] && !r->seconds[t % 60]) {
        skip = 1;
      } else if (emit(r, out, dates, 1, t)) {
        break;
      }
      tick += skip > stride ? ceil(skip / stride) * stride : stride;
    }
    return out;
  }
  while (first <= last) {
    int end = first + (f == WEEKLY ? 7 : 1);
    double next = first + (f == WEEKLY ? 7.0 : 1.0) * r->step;
    if (f <= MONTHLY) {
      int date = calendar(first), y = date / 10000,
          m = f == YEARLY ? 1 : date / 100 % 100;
      first = (int)ziran_ymd_to_ord(y, m, 1);
      end = first +
            (f == YEARLY ? 365 + ziran_is_leap_year(y) : ziran_days_in_month(y, m));
      next = 3652060;
      if (r->step < 120000) {
        int month = y * 12 + m - 1 + r->step * (f == YEARLY ? 12 : 1);
        if (month < 120000) {
          next = ziran_ymd_to_ord(month / 12, month % 12 + 1, 1);
        }
      }
    }
    int n = 0;
    for (int ord = first < 1 ? 1 : first; ord < end && ord <= 3652059; ord++) {
      int date = calendar(ord);
      if (matches(r, date, ord)) {
        dates[n++] = date;
      }
    }
    if (emit(r, out, dates, n, 0) || next > last) {
      break;
    }
    first = (int)next;
  }
  return out;
}

static int ascii(zx_value text, char *buf, int capacity) {
  if (!zxv_is_string(text) || zxv_length(text) >= capacity) {
    return 0;
  }
  int n = (int)zxv_length(text);
  for (int i = 0; i < n; i++) {
    int c = (int)zxv_char_code(text, i);
    if (c < 33 || c > 126) {
      return 0;
    }
    buf[i] = c >= 'a' && c <= 'z' ? c - 32 : c;
  }
  buf[n] = 0;
  return 1;
}

static zx_value expand_rule(zx_value start, zx_value rule, double limit) {
  Rule r;
  memset(&r, 0, sizeof(r));
  char date[17];
  if (!(limit >= 0 && limit <= 2147483647 && floor(limit) == limit) ||
      !ascii(start, date, sizeof(date)) || !stamp(date, &r.start) ||
      !zxv_is_string(rule) || zxv_length(rule) > 2147483646) {
    return zxv_null();
  }
  int capacity = (int)zxv_length(rule) + 1;
  char *text = malloc(capacity);
  if (!text) {
    return zxv_null();
  }
  int valid = ascii(rule, text, capacity) && parse(&r, text);
  free(text);
  if (!valid) {
    return zxv_null();
  }
  if (limit < r.count) {
    r.count = (int)limit;
  }
  return r.count ? expand(&r) : zxv_array();
}

static void zx_module_init(void) {
  zxv_export("expandRRule", zxv_callback(expand_rule));
  zxv_type_source("export declare function expandRRule(start: string, rule: string, "
                  "limit: number): string[] | null;\n");
}
