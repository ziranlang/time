import { print } from "ziran";
import { clockRequest } from "../clock.c";

function read(id: number): number {
  const now = clockRequest(0, id);
  if (now[0]) {
    throw new Error("clock read failed");
  }
  return Number(now[1]) * 1000 + Number(now[2]) / 1e6;
}

export function main(): void {
  for (const id of [0, 1]) {
    const resolution = clockRequest(1, id);
    if (resolution[0] || !(Number(resolution[1]) || Number(resolution[2]))) {
      throw new Error("clock resolution missing");
    }
    const start = read(1);
    if (clockRequest(6, id, 0, 5000000)[0] || read(1) - start < 4) {
      throw new Error("relative wait ended early");
    }
    const target = Math.floor(read(id)) + 5;
    if (
      clockRequest(7, id, Math.floor(target / 1000), (target % 1000) * 1e6)[0] ||
      read(id) < target - 1
    ) {
      throw new Error("absolute wait ended early");
    }
    if (!clockRequest(6, id, 0, 1e9)[0] || !clockRequest(7, id, -1, 0)[0]) {
      throw new Error("invalid timespec accepted");
    }
  }
  print("PASS:time/deadlines");
}
