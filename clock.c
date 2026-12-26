#include <ziran_value.h>

static double monotonic_milliseconds(void) {
  return zxv_as_number(zxv_call0(zxv_native("time.monotonicMilliseconds")));
}

static void zx_module_init(void) {
  zxv_export("clockRequest", zxv_native("time.clock"));
  zxv_export("monotonicMilliseconds", zxv_callback(monotonic_milliseconds));
  zxv_type_source("export declare function clockRequest(operation: number, id?: "
                  "number, seconds?: number, nanos?: number): [number, number | "
                  "string, number?] | [number, string, string];\n"
                  "export declare function monotonicMilliseconds(): number;\n");
}
