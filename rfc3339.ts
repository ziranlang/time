import { zx_time_parse_rfc3339 } from "./time.c";

// Parses UTC offsets and arbitrary fractional precision as integer Unix milliseconds.
export const parseRfc3339: (text: string) => number = zx_time_parse_rfc3339 as (
  text: string
) => number;

// UTC text keeps arbitrary fractional precision and the leap second marker.
export {
  zx_time_normalize_rfc3339 as normalizeRfc3339,
  zx_time_normalize_ixdtf as normalizeIxdtf
} from "./time.c";
