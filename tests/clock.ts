import { print } from "ziran";
import { monotonicMilliseconds } from "../clock.c";
import { monotonicMilliseconds as fromTime } from "../time";
import { sleep } from "../../process/process.ts";

export function main(): void {
  const before = monotonicMilliseconds();
  if (!Number.isSafeInteger(before) || before < 0 || fromTime() < before) {
    throw new Error("monotonic clock contract");
  }
  sleep(20);
  const after = monotonicMilliseconds();
  if (!Number.isSafeInteger(after) || after <= before) {
    throw new Error("monotonic clock did not advance");
  }
  print("PASS:time/clock");
}
