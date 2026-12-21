import {
  zx_time_clock_minute,
  zx_time_clock_text,
  zx_time_date_text,
  zx_time_from_local_minute,
  zx_time_local_date,
  zx_time_local_minute,
  zx_time_now,
  zx_time_today
} from "./time.c";

export { monotonicMilliseconds } from "./clock.c";

export const now: () => number = zx_time_now as () => number;

export const localDate: (seconds: number) => number = zx_time_local_date as (
  seconds: number
) => number;

// The persisted minute is 1..1440. Zero is reserved for an unknown time.
export const localMinute: (seconds: number) => number = zx_time_local_minute as (
  seconds: number
) => number;

export const today: () => number = zx_time_today as () => number;

export const clockText: (minute: number) => string = zx_time_clock_text as (
  minute: number
) => string;

export const clockMinute: (text: string) => number = zx_time_clock_minute as (
  text: string
) => number;

export const dateText: (date: number) => string = zx_time_date_text as (
  date: number
) => string;

// Uses the first occurrence of a repeated wall time and rejects a skipped time.
export const fromLocalMinute: (date: number, minute: number) => number =
  zx_time_from_local_minute as (date: number, minute: number) => number;
