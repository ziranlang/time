import { print } from "ziran";
import { clockRequest } from "../clock.c";

export function main(): void {
  const current = clockRequest(5);
  if (current[0] !== 0 || typeof current[1] !== "number") {
    throw new Error("pthread_getcpuclockid failed");
  }
  const reading = clockRequest(0, Number(current[1]));
  if (reading[0] !== 0 || Number(reading[1]) < 0 || Number(reading[2]) < 0) {
    throw new Error("cannot read current pthread CPU clock");
  }
  const start = clockRequest(0, 1);
  const duration = clockRequest(6, 1, 0, 1000000);
  const end = clockRequest(0, 1);
  const ns =
    (Number(end[1]) - Number(start[1])) * 1e9 + Number(end[2]) - Number(start[2]);
  if (start[0] || end[0] || duration[0] || !(ns >= 1000000)) {
    throw new Error("relative clock wait ended early");
  }
  if (
    clockRequest(7, 1, Number(end[1]), Number(end[2]))[0] ||
    clockRequest(6, 1, 0, 1e9)[0] !== 22 ||
    clockRequest(8)[0]
  ) {
    throw new Error("clock deadline, duration validation or timezone query failed");
  }
  print("PASS:time/posix");
}
