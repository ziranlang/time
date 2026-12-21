#define _POSIX_C_SOURCE 200809L
#include "clock-host.h"
#include "zx/runtime.h"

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
  zx_register_native(runtime, "time.monotonicMilliseconds", monotonic);
}
