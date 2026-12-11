import {
  zx_time_calendar_date,
  zx_time_contains_day,
  zx_time_day_ordinal,
  zx_time_last_day,
  zx_time_weekday
} from "./time.c";

// Calendar arithmetic uses day ordinals. Persisted dates are local YYYYMMDD values.
export const weekday: (day: number) => number = zx_time_weekday as (
  day: number
) => number;

export const lastDayOfMonth: (year: number, month: number) => number =
  zx_time_last_day as (year: number, month: number) => number;

// Returns YYYYMMDD using the proleptic Gregorian calendar.
export const calendarDate: (day: number) => number = zx_time_calendar_date as (
  day: number
) => number;

export const containsDay: (mask: number, index: number) => number =
  zx_time_contains_day as (mask: number, index: number) => number;

// Converts a Gregorian YYYYMMDD date to a day ordinal.
export const dayOrdinal: (date: number) => number = zx_time_day_ordinal as (
  date: number
) => number;
