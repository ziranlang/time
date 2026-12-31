#ifndef ZIRAN_TIME_CLOCK_HOST_H
#define ZIRAN_TIME_CLOCK_HOST_H

#include <math.h>
#include <stdint.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#elif defined(_WIN32)
#include <windows.h>
#endif

/* Signed Unix seconds rounded down, with a nonnegative fractional part.
 * Split before conversion so subsecond ticks never round into the next second. */
static inline int zx_time_read_realtime(int64_t *seconds, long *nanoseconds) {
#ifdef _WIN32
  FILETIME ft;
  ULARGE_INTEGER ticks;
  GetSystemTimeAsFileTime(&ft);
  ticks.LowPart = ft.dwLowDateTime;
  ticks.HighPart = ft.dwHighDateTime;
  *seconds = (int64_t)(ticks.QuadPart / 10000000) - INT64_C(11644473600);
  *nanoseconds = (long)(ticks.QuadPart % 10000000) * 100;
#else
  struct timespec reading;
  if (clock_gettime(CLOCK_REALTIME, &reading)) {
    return 0;
  }
  *seconds = reading.tv_sec;
  *nanoseconds = reading.tv_nsec;
#endif
  return 1;
}

/* Host I/O only. This clock has no relationship to civil time or the epoch. */
static inline int zx_time_read_monotonic(double *milliseconds) {
  double value;
#ifdef __EMSCRIPTEN__
  value = emscripten_get_now();
#elif defined(_WIN32)
  LARGE_INTEGER ticks, frequency;
  if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0 ||
      !QueryPerformanceCounter(&ticks)) {
    return 0;
  }
  value = (double)ticks.QuadPart * 1000 / (double)frequency.QuadPart;
#else
  struct timespec reading;
  if (clock_gettime(CLOCK_MONOTONIC, &reading)) {
    return 0;
  }
  value = (double)reading.tv_sec * 1000 + (double)reading.tv_nsec / 1000000;
#endif
  if (!(value >= 0 && value <= 9007199254740991.0)) {
    return 0;
  }
  *milliseconds = floor(value);
  return 1;
}
#endif
