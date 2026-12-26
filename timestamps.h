/* A POSIX timestamp alone cannot distinguish an inserted second from
 * midnight. Preserve both the leap marker and every decimal digit here. */
typedef struct {
  double seconds;
  int leap, offset, zulu, fraction;
  double end;
} Instant;

/* IANA tzdata 2026f leapseconds, positive UTC adjustments since 1972.
 * Match the following midnight after applying the numeric offset. */
static int leap_midnight(double seconds) {
  static const int dates[] = {
      19720630, 19721231, 19731231, 19741231, 19751231, 19761231, 19771231,
      19781231, 19791231, 19810630, 19820630, 19830630, 19850630, 19871231,
      19891231, 19901231, 19920630, 19930630, 19940630, 19951231, 19970630,
      19981231, 20051231, 20081231, 20120630, 20150630, 20161231};
  if (fmod(seconds, 86400) != 0) {
    return 0;
  }
  double d = ziran_calendar_date(seconds / 86400 - 1);
  for (int i = 0; i < 27; i++) {
    if (d == dates[i]) {
      return 1;
    }
  }
  return 0;
}

static int numeric_offset(zx_value text, double at, int *minutes) {
  int sign = unit(text, at);
  if ((sign != '+' && sign != '-') || unit(text, at + 3) != ':') {
    return 0;
  }
  int h = digits(text, at + 1, at + 3), m = digits(text, at + 4, at + 6);
  if (h < 0 || h > 23 || m < 0 || m > 59) {
    return 0;
  }
  *minutes = (h * 60 + m) * (sign == '-' ? -1 : 1);
  return 1;
}

static int read_instant(zx_value text, double length, Instant *out) {
  int sep = unit(text, 10);
  if (length < 20 || (sep != 'T' && sep != 't')) {
    return 0;
  }
  double base = timestamp_base(text, 1);
  if (base != base) {
    return 0;
  }
  double at = 19;
  int fraction = 0;
  if (unit(text, at) == '.') {
    at++;
    while (at < length && unit(text, at) >= '0' && unit(text, at) <= '9') {
      if (at < 23) {
        fraction = 10 * fraction + (int)unit(text, at) - '0';
      }
      at++;
    }
    if (at == 20) {
      return 0;
    }
    if (at == 21) {
      fraction *= 100;
    }
    if (at == 22) {
      fraction *= 10;
    }
  }
  int offset = 0, zulu = (unit(text, at) == 'Z' || unit(text, at) == 'z');
  if (zulu ? at + 1 != length
           : (at + 6 != length || !numeric_offset(text, at, &offset))) {
    return 0;
  }
  out->seconds = base / 1000 - offset * 60;
  out->offset = offset;
  out->zulu = zulu;
  out->fraction = fraction;
  out->end = at;
  out->leap = digits(text, 17, 19) == 60;
  return !out->leap || leap_midnight(out->seconds);
}

static double parse_rfc3339(zx_value text) {
  Instant t;
  return read_instant(text, zxv_length(text), &t) ? t.seconds * 1000 + t.fraction
                                                  : undefined_number();
}

static int alpha(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int decimal_digit(int c) {
  return c >= '0' && c <= '9';
}

static int zone_name(zx_value s, int start, int end) {
  int part = start;
  for (int i = start; i <= end; i++) {
    int c = i == end ? '/' : (int)unit(s, i);
    if (c == '/') {
      if (i == part ||
          (unit(s, part) == '.' &&
           (i == part + 1 || (i == part + 2 && unit(s, part + 1) == '.')))) {
        return 0;
      }
      part = i + 1;
    } else if (!alpha(c) && c != '_' && c != '.' &&
               !(i > part && (decimal_digit(c) || c == '+' || c == '-'))) {
      return 0;
    }
  }
  return 1;
}

/* RFC 9557. Elective zone hints do not replace the timestamp offset. Reject
 * critical zones that this portable parser cannot independently verify. */
static int annotations(zx_value s, int at, int length, Instant *t) {
  int first = 1, calendar = 0;
  while (at < length) {
    if (unit(s, at++) != '[') {
      return 0;
    }
    int critical = unit(s, at) == '!';
    at += critical;
    int start = at, eq = -1;
    while (at < length && unit(s, at) != ']') {
      if (unit(s, at) == '=') {
        eq = at;
      }
      at++;
    }
    if (at == length || at == start) {
      return 0;
    }
    if (eq < 0) {
      if (!first) {
        return 0;
      }
      int offset = 0;
      if (unit(s, start) == '+' || unit(s, start) == '-') {
        if (at - start != 6 || !numeric_offset(s, start, &offset)) {
          return 0;
        }
      } else {
        if (!zone_name(s, start, at)) {
          return 0;
        }
        zx_value name = zxv_units(s, start, at - start);
        if (critical && !zxv_equal(name, zxv_string("UTC")) &&
            !zxv_equal(name, zxv_string("Etc/UTC"))) {
          return 0;
        }
      }
      if (critical && !t->zulu && offset != t->offset) {
        return 0;
      }
    } else {
      if (eq == start || eq + 1 == at || unit(s, start) == '_') {
        return 0;
      }
      for (int i = start; i < eq; i++) {
        int c = unit(s, i);
        if (!(c >= 'a' && c <= 'z') &&
            !(i > start && (decimal_digit(c) || c == '_' || c == '-'))) {
          return 0;
        }
      }
      for (int i = eq + 1; i < at; i++) {
        int c = unit(s, i);
        if (!alpha(c) && !decimal_digit(c) &&
            !(c == '-' && i > eq + 1 && i + 1 < at && unit(s, i - 1) != '-')) {
          return 0;
        }
      }
      if (zxv_equal(zxv_units(s, start, eq - start), zxv_string("u-ca"))) {
        if (calendar && (critical || calendar == 2)) {
          return 0;
        }
        if (critical &&
            !zxv_equal(zxv_units(s, eq + 1, at - eq - 1), zxv_string("iso8601")) &&
            !zxv_equal(zxv_units(s, eq + 1, at - eq - 1), zxv_string("gregory"))) {
          return 0;
        }
        calendar = 1 + critical;
      } else if (critical) {
        return 0;
      }
    }
    first = 0;
    at++;
  }
  return 1;
}

static zx_value utc_text(zx_value text, int annotated) {
  int length = zxv_length(text), end = 0;
  while (end < length && unit(text, end) != '[') {
    end++;
  }
  Instant t;
  if (!read_instant(text, end, &t) ||
      (end < length && (!annotated || !annotations(text, end, length, &t)))) {
    return zxv_string("");
  }
  zx_value stamp = format_utc((t.seconds - t.leap) * 1000);
  if (!zxv_length(stamp)) {
    return stamp;
  }
  zx_value result = t.leap ? zxv_concat(zxv_units(stamp, 0, 17), zxv_string("60"))
                           : zxv_units(stamp, 0, 19);
  return zxv_concat(zxv_concat(result, zxv_units(text, 19, t.end - 19)),
                    zxv_string("Z"));
}

/* ISO calendar, ordinal and week dates in basic or extended notation. */
static double parse_iso_date(zx_value text) {
  int n = zxv_length(text), year = digits(text, 0, 4), extended = unit(text, 4) == '-',
      pos = 4 + extended;
  if (year < 1) {
    return undefined_number();
  }
  double jan = ziran_days_from_civil(year, 1, 1);
  if (unit(text, pos) == 'W') {
    if (n != pos + 4 + extended || (extended && unit(text, pos + 3) != '-')) {
      return undefined_number();
    }
    int w = digits(text, pos + 1, pos + 3), d = digits(text, n - 1, n);
    if (w < 1 || w > 53 || d < 1 || d > 7) {
      return undefined_number();
    }
    double mon = jan + 3 - ziran_weekday_of(year, 1, 4) + 7 * (w - 1);
    double result = ziran_calendar_date(mon + d - 1);
    if (floor(ziran_calendar_date(mon + 3) / 10000) == year && result <= 99991231) {
      return result;
    }
  } else if (n == pos + 3) {
    int ordinal = digits(text, pos, n);
    if (ordinal >= 1 && ordinal <= 365 + ziran_is_leap_year(year)) {
      return ziran_calendar_date(jan + ordinal - 1);
    }
  } else if (n == pos + 4 + extended && (!extended || unit(text, pos + 2) == '-')) {
    int m = digits(text, pos, pos + 2), d = digits(text, n - 2, n);
    if (d >= 1 && d <= ziran_days_in_month(year, m)) {
      return year * 10000 + m * 100 + d;
    }
  }
  return undefined_number();
}
