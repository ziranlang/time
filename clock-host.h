#ifndef ZIRAN_TIME_CLOCK_HOST_H
#define ZIRAN_TIME_CLOCK_HOST_H

#include <math.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

/* Host I/O only. This clock has no relationship to civil time or the epoch. */
static int zx_time_read_monotonic(double *milliseconds) {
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
