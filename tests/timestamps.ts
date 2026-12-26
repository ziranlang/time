import { print } from "ziran";
import { normalizeRfc3339, normalizeIxdtf, parseRfc3339 } from "../rfc3339";
import { parseIsoDate } from "../utc";

export function main(): void {
  print(parseIsoDate("2024-060"), parseIsoDate("2020W537"), parseIsoDate("2021-W53-1"));
  print(normalizeRfc3339("2017-01-01T05:44:60.123456789+05:45"));
  print(parseRfc3339("2016-12-31T23:59:60.001Z"));
  print(normalizeIxdtf("2024-03-01T01:02:03+02:00[Europe/Paris][u-ca=gregory]"));
  print(normalizeIxdtf("2024-03-01T01:02:03+02:00[!UTC]") === "");
}
