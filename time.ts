import { native } from "ziran/host";

export const now: () => number = native("time.now");

export const localDate: (seconds: number) => number = native("time.localDate");

// The persisted minute is 1..1440. Zero is reserved for an unknown time.
export const localMinute: (seconds: number) => number = native("time.localMinute");

export const today: () => number = native("time.today");

export const clockText: (minute: number) => string = native("time.clockText");

export const clockMinute: (text: string) => number = native("time.clockMinute");

export const dateText: (date: number) => string = native("time.dateText");

// Uses the first occurrence of a repeated wall time and rejects a skipped time.
export const fromLocalMinute: (date: number, minute: number) => number =
  native("time.fromLocalMinute");
