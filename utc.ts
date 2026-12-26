import {
  zx_time_format_utc,
  zx_time_parse_utc,
  zx_time_parse_iso_date
} from "./time.c";

// Formats four-digit years and includes milliseconds when nonzero.
export const formatUtc: (milliseconds: number) => string = zx_time_format_utc as (
  milliseconds: number
) => string;

export const parseUtc: (text: string) => number = zx_time_parse_utc as (
  text: string
) => number;

export const parseIsoDate: (text: string) => number = zx_time_parse_iso_date as (
  text: string
) => number;
