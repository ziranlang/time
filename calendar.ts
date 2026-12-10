import { native } from "ziran/host";

// Calendar arithmetic uses day ordinals. Persisted dates are local YYYYMMDD values.
export const weekday: (day: number) => number = native("time.weekday");

export const lastDayOfMonth: (year: number, month: number) => number =
  native("time.lastDayOfMonth");

// Returns YYYYMMDD using the proleptic Gregorian calendar.
export const calendarDate: (day: number) => number = native("time.calendarDate");

export const containsDay: (mask: number, index: number) => number =
  native("time.containsDay");

// Converts a Gregorian YYYYMMDD date to a day ordinal.
export const dayOrdinal: (date: number) => number = native("time.dayOrdinal");
