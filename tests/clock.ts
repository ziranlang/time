import { print } from "ziran";
import { clockRequest, monotonicMilliseconds } from "../clock.c";
import { monotonicMilliseconds as fromTime } from "../time";
import { sleep } from "../../process/process.ts";

export function main(): void {
  const wall = clockRequest(0, 0);
  const nanos = Number(wall[2]);
  if (
    wall[0] !== 0 ||
    !Number.isSafeInteger(wall[1]) ||
    !Number.isInteger(nanos) ||
    nanos < 0 ||
    nanos >= 1e9
  ) {
    throw new Error("realtime clock contract");
  }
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
