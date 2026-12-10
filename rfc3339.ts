import { native } from "ziran/host";

// Parses UTC offsets and arbitrary fractional precision as integer Unix milliseconds.
export const parseRfc3339: (text: string) => number = native("time.parseRfc3339");
