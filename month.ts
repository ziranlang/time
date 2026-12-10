import { native } from "ziran/host";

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
  native("time.monthStart");

export const monthGrid: (
  date: number,
  offset?: number,
  firstWeekday?: number
) => Month = native("time.monthGrid");
