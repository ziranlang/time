import { native } from "ziran/host";

// Compact elapsed time with whole hours or minutes and a two-digit remainder.
export const durationText: (seconds: number) => string = native("time.durationText");
