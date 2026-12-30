#define _DEFAULT_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "clock-host.h"
#include "zx/runtime.h"
#include "zone-file.h"
#include <errno.h>
#include <string.h>
#include <time.h>
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
#include <pthread.h>
#include <sys/time.h>
#endif

static ZxValue text(ZxRuntime *r, const char *s) {
  return zx_byte_string(r, s, strlen(s));
}

static ZxValue failure(ZxRuntime *r, int code) {
  ZxValue result[] = {zx_number(code), text(r, strerror(code))};
  return zx_array(r, result, 2);
}

#if defined(__linux__) || defined(__EMSCRIPTEN__)
static ZxValue clock_wait(ZxRuntime *r, const ZxValue *args, size_t n, clockid_t clock,
                          int absolute) {
  double seconds = zx_check_number(args, n, 2, "time.clock");
  double nanos = zx_check_number(args, n, 3, "time.clock");
  double limit = sizeof(time_t) == 4 ? 0x1p31 : 0x1p63;
  if (!(seconds >= 0 && seconds < limit && floor(seconds) == seconds && nanos >= 0 &&
        nanos < 1e9 && floor(nanos) == nanos)) {
    return failure(r, EINVAL);
  }
  struct timespec request = {(time_t)seconds, (long)nanos}, left = {0, 0};
  int error = clock_nanosleep(clock, absolute ? TIMER_ABSTIME : 0, &request, &left);
  if (error == EINTR && !absolute) {
    ZxValue remaining[] = {zx_number(error), zx_number(left.tv_sec),
                           zx_number(left.tv_nsec)};
    return zx_array(r, remaining, 3);
  }
  if (error) {
    return failure(r, error);
  }
  ZxValue result[] = {zx_number(0), zx_number(seconds), zx_number(nanos)};
  return zx_array(r, result, 3);
}
#endif

/* Keep seconds and nanoseconds separate across the numeric host boundary. */
static ZxValue clock_request(ZxRuntime *r, ZxValue self, const ZxValue *args,
                             size_t n) {
  (void)self;
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
  double op = zx_check_number(args, n, 0, "time.clock");
  if (op == 8) {
    struct timeval tv;
    struct timezone zone;
    if (gettimeofday(&tv, &zone)) {
      return failure(r, errno);
    }
    ZxValue info[] = {zx_number(0), zx_number(zone.tz_minuteswest),
                      zx_number(zone.tz_dsttime)};
    return zx_array(r, info, 3);
  }
  if (op == 3 || op == 4) {
    if (op == 4) {
      tzset();
    }
    ZxValue names[] = {zx_number(0), text(r, tzname[0]), text(r, tzname[1])};
    return zx_array(r, names, 3);
  }
  double id = op == 5 ? zx_optional_number(
                            args, n, 1, (double)(uintptr_t)pthread_self(), "time.clock")
                      : zx_check_number(args, n, 1, "time.clock");
  struct timespec ts = {0, 0};
  if (op == 5) {
    /* A foreign pointer is not a safe pthread_t. Only the executing thread
       has a live handle known to this provider. */
    pthread_t thread = pthread_self();
    if (id != (double)(uintptr_t)thread) {
      return failure(r, ESRCH);
    }
    clockid_t clock;
    int error = pthread_getcpuclockid(thread, &clock);
    if (error) {
      return failure(r, error);
    }
    ts.tv_sec = clock;
  } else {
    if (!(id >= INT32_MIN && id <= INT32_MAX && floor(id) == id)) {
      return failure(r, EINVAL);
    }
    clockid_t clock = (clockid_t)id;
    if (op == 0) {
      if (clock_gettime(clock, &ts)) {
        return failure(r, errno);
      }
    } else if (op == 1) {
      if (clock_getres(clock, &ts)) {
        return failure(r, errno);
      }
    } else if (op == 6 || op == 7) {
      return clock_wait(r, args, n, clock, op == 7);
    } else if (op == 2) {
      double seconds = zx_check_number(args, n, 2, "time.clock");
      double nanos = zx_check_number(args, n, 3, "time.clock");
      double limit = sizeof(time_t) == 4 ? 0x1p31 : 0x1p63;
      if (!(seconds >= -limit && seconds < limit && floor(seconds) == seconds &&
            nanos >= 0 && nanos < 1e9 && floor(nanos) == nanos)) {
        return failure(r, EINVAL);
      }
      ts.tv_sec = (time_t)seconds;
      ts.tv_nsec = (long)nanos;
      if (clock_settime(clock, &ts)) {
        return failure(r, errno);
      }
    } else {
      return failure(r, EINVAL);
    }
  }
  ZxValue result[] = {zx_number(0), zx_number(ts.tv_sec), zx_number(ts.tv_nsec)};
  return zx_array(r, result, 3);
#else
  /* Existing portable wall, monotonic and process clocks remain available
     even where POSIX clock IDs and setters are absent. */
  double op = zx_check_number(args, n, 0, "time.clock");
#ifdef __EMSCRIPTEN__
  /* Emscripten supports these two clocks for both reads and deadlines.
   * Its sleep implementation does not validate arbitrary Linux clock IDs. */
  if (op == 1 || op == 6 || op == 7) {
    double id = zx_check_number(args, n, 1, "time.clock");
    if (id != CLOCK_MONOTONIC && id != CLOCK_REALTIME) {
      return failure(r, EINVAL);
    }
    if (op != 1) {
      return clock_wait(r, args, n, (clockid_t)id, op == 7);
    }
    struct timespec resolution;
    if (clock_getres((clockid_t)id, &resolution)) {
      return failure(r, errno);
    }
    ZxValue result[] = {zx_number(0), zx_number(resolution.tv_sec),
                        zx_number(resolution.tv_nsec)};
    return zx_array(r, result, 3);
  }
#endif
  if (op != 0) {
    return failure(r, ENOSYS);
  }
  double id = zx_check_number(args, n, 1, "time.clock");
  double seconds;
  if (id == 1) {
    double ms;
    if (!zx_time_read_monotonic(&ms)) {
      return failure(r, EIO);
    }
    seconds = ms / 1000;
  } else if (id == 2) {
    clock_t ticks = clock();
    if (ticks == (clock_t)-1) {
      return failure(r, EIO);
    }
    seconds = (double)ticks / CLOCKS_PER_SEC;
  } else if (id == 0) {
#ifdef _WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER ticks;
    ticks.LowPart = ft.dwLowDateTime;
    ticks.HighPart = ft.dwHighDateTime;
    seconds = ((double)ticks.QuadPart - 116444736000000000.0) / 10000000;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts)) {
      return failure(r, errno);
    }
    seconds = ts.tv_sec + ts.tv_nsec / 1e9;
#endif
  } else {
    return failure(r, ENOSYS);
  }
  ZxValue result[] = {zx_number(0), zx_number(floor(seconds)),
                      zx_number(floor((seconds - floor(seconds)) * 1e9))};
  return zx_array(r, result, 3);
#endif
}

static ZxValue monotonic(ZxRuntime *runtime, ZxValue self, const ZxValue *args,
                         size_t count) {
  (void)self;
  (void)args;
  (void)count;
  double value;
  if (!zx_time_read_monotonic(&value)) {
    zx_throw_error(runtime, ZX_BUILTIN_ERROR, "Cannot read the monotonic clock");
  }
  return zx_number(value);
}

void zx_time_register(ZxRuntime *runtime, void *platform) {
  (void)platform;
  zx_register_native(runtime, "time.zoneFile", zone_file);
  zx_register_native(runtime, "time.clock", clock_request);
  zx_register_native(runtime, "time.monotonicMilliseconds", monotonic);
}
