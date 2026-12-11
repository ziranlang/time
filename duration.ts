import { zx_time_duration_text } from "./time.c";

// Compact elapsed time with whole hours or minutes and a two-digit remainder.
export const durationText: (seconds: number) => string = zx_time_duration_text as (
  seconds: number
) => string;
