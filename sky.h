#ifndef ZIRAN_TIME_SKY_H
#define ZIRAN_TIME_SKY_H

#include "gregorian.h"

/* Calendar approximations from Meeus, Astronomical Algorithms, 2nd ed.,
 * chapters 25 and 47. Valid Gregorian YYYYMMDD and fractional UTC hours.
 * Treat UTC as dynamical time for this truncated, modern-date model. */
static inline double sky_centuries(double date, double hour) {
  return (ziran_day_ordinal(date) - 10957.5 + hour / 24.0) / 36525.0;
}

static inline double sky_wrap(double degrees) {
  double angle = fmod(degrees, 360.0);
  if (angle < 0) {
    angle += 360.0;
  }
  return angle == 360.0 ? 0.0 : angle;
}

static inline double sky_sin(double degrees) {
  return sin(degrees * 0.017453292519943295);
}

static inline double sky_solar_anomaly(double t) {
  return 357.5291092 + 35999.0502909 * t - 0.0001536 * t * t;
}

/* Dominant nutation in longitude, common to both apparent positions. */
static inline double sky_nutation(double t) {
  return -0.00478 * sky_sin(125.04 - 1934.136 * t);
}

/* Geocentric ecliptic longitudes of date in degrees [0, 360). */
static inline double ziran_sun_longitude(double date, double hour) {
  double t = sky_centuries(date, hour);
  double m = sky_solar_anomaly(t);
  double mean = 280.46646 + 36000.76983 * t + 0.0003032 * t * t;
  double center = (1.914602 - 0.004817 * t - 0.000014 * t * t) * sky_sin(m) +
                  (0.019993 - 0.000101 * t) * sky_sin(2 * m) +
                  0.000289 * sky_sin(3 * m);
  return sky_wrap(mean + center - 0.00569 + sky_nutation(t));
}

static inline double ziran_moon_longitude(double date, double hour) {
  double t = sky_centuries(date, hour);
  double mean = 218.3164477 + 481267.88123421 * t - 0.0015786 * t * t;
  /* Mean elongation, solar and lunar anomalies, argument of latitude. */
  double d = 297.8501921 + 445267.1114034 * t - 0.0018819 * t * t;
  double m = sky_solar_anomaly(t);
  double p = 134.9633964 + 477198.8675055 * t + 0.0087414 * t * t;
  double f = 93.272095 + 483202.0175233 * t - 0.0036539 * t * t;
  double correction =
      6.288774 * sky_sin(p) + 1.274027 * sky_sin(2 * d - p) +
      0.658314 * sky_sin(2 * d) + 0.213618 * sky_sin(2 * p) - 0.185116 * sky_sin(m) -
      0.114332 * sky_sin(2 * f) + 0.058793 * sky_sin(2 * d - 2 * p) +
      0.057066 * sky_sin(2 * d - m - p) + 0.053322 * sky_sin(2 * d + p) +
      0.045758 * sky_sin(2 * d - m) - 0.040923 * sky_sin(m - p) - 0.03472 * sky_sin(d) -
      0.030383 * sky_sin(m + p) + 0.015327 * sky_sin(2 * d - 2 * f) -
      0.012528 * sky_sin(p + 2 * f) + 0.01098 * sky_sin(p - 2 * f) +
      0.010675 * sky_sin(4 * d - p) - 0.004778 * sky_sin(2 * d - 2 * p - m);
  return sky_wrap(mean + correction + sky_nutation(t));
}

/* Eastward elongation in turns [0, 1), new at 0 and full at 0.5. */
static inline double ziran_moon_phase(double date, double hour) {
  return sky_wrap(ziran_moon_longitude(date, hour) - ziran_sun_longitude(date, hour)) /
         360.0;
}

#endif
