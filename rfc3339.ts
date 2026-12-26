import {
  zx_time_parse_rfc3339,
  zx_time_normalize_rfc3339,
  zx_time_normalize_ixdtf
} from "./time.c";

// Parses UTC offsets and arbitrary fractional precision as integer Unix milliseconds.
export const parseRfc3339: (text: string) => number = zx_time_parse_rfc3339 as (
  text: string
) => number;

// UTC text keeps arbitrary fractional precision and the leap second marker.
export const normalizeRfc3339: (text: string) => string = zx_time_normalize_rfc3339 as (
  text: string
) => string;

export const normalizeIxdtf: (text: string) => string = zx_time_normalize_ixdtf as (
  text: string
) => string;
