import { zx_time_month_grid, zx_time_month_start } from "./time.c";

export interface Month {
  year: number;
  month: number;
  first: number;
  days: number;
  leading: number;
  weeks: number[][];
}

// Offsets cross year boundaries without using a timezone.
export const monthStart: (date: number, offset?: number) => number =
  zx_time_month_start as (date: number, offset?: number) => number;

export const monthGrid: (
  date: number,
  offset?: number,
  firstWeekday?: number
) => Month = zx_time_month_grid as (
  date: number,
  offset?: number,
  firstWeekday?: number
) => Month;
