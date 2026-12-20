#include "sky.h"
#include <zx.h>

static void zx_module_init(void) {
  zxv_export("sunLongitude", zxv_callback(ziran_sun_longitude));
  zxv_export("moonLongitude", zxv_callback(ziran_moon_longitude));
  zxv_export("moonPhase", zxv_callback(ziran_moon_phase));
}
