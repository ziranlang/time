/* Calendar fields use whole seconds from the Unix epoch. Callers retain
 * subsecond precision separately and choose how to handle ambiguous times. */
#include <zx.h>
#include <stdlib.h>
#include <string.h>
#include "tzif.h"

static void invalid_zone(void) {
  zxv_throw(zx("invalid TZif data"));
}

static Value read_zone(Value key) {
  return zxv_call1(zxv_native("time.zoneFile"), key);
}

static Value parse_zone(Value data) {
  Value z = zxv_object();
  load_tzif(z, data);
  return z;
}

static double civil_days(double year, double month, double day) {
  double years = floor((month - 1) / 12);
  return ziran_days_from_civil(year + years, (int)(month - years * 12), day);
}

static Value civil_fields(double seconds) {
  double days = floor(seconds / 86400), year;
  int month, day;
  ziran_civil_from_days(days, &year, &month, &day);
  return zx_list(year, month, day, ziran_days_weekday(days));
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface ZoneOffset { offset: number; dst: number; name: string; }\n"
      "export interface ZoneRules { before: ZoneOffset; at: number[]; trans: "
      "ZoneOffset[]; }\n"
      "export declare function readZone(key: string): string | null;\n"
      "export declare function parseZone(data: string | number[] | Uint8Array): "
      "ZoneRules;\n"
      "export declare function zoneAt(zone: ZoneRules, seconds: number): ZoneOffset;\n"
      "export declare function civilDays(year: number, month: number, day: number): "
      "number;\n"
      "export declare function civilFields(seconds: number): [number, number, number, "
      "number];\n");
  zxv_export("readZone", zxv_callback(read_zone));
  zxv_export("parseZone", zxv_callback(parse_zone));
  zxv_export("zoneAt", zxv_callback(type_at));
  zxv_export("civilDays", zxv_callback(civil_days));
  zxv_export("civilFields", zxv_callback(civil_fields));
}
