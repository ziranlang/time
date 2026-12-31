import { print } from "ziran";
import { normalizeRfc3339, normalizeIxdtf, parseRfc3339 } from "../rfc3339";
import { formatUtc, parseIsoDate } from "../utc";

export function main(): void {
  if (
    formatUtc(-62135596800000) !== "0001-01-01T00:00:00Z" ||
    formatUtc(-1) !== "1969-12-31T23:59:59.999Z" ||
    formatUtc(0) !== "1970-01-01T00:00:00Z" ||
    formatUtc(951782400007) !== "2000-02-29T00:00:00.007Z" ||
    formatUtc(253402300799999) !== "9999-12-31T23:59:59.999Z" ||
    formatUtc(253402300800000) !== "" ||
    formatUtc(0.5) !== "" ||
    formatUtc(NaN) !== ""
  ) {
    throw new Error("UTC formatter boundary mismatch");
  }
  print(parseIsoDate("2024-060"), parseIsoDate("2020W537"), parseIsoDate("2021-W53-1"));
  print(normalizeRfc3339("2017-01-01T05:44:60.123456789+05:45"));
  print(parseRfc3339("2016-12-31T23:59:60.001Z"));
  print(normalizeIxdtf("2024-03-01T01:02:03+02:00[Europe/Paris][u-ca=gregory]"));
  print(normalizeIxdtf("2024-03-01T01:02:03+02:00[!UTC]") === "");
}
