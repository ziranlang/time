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
  print("PASS:time/posix");
}
