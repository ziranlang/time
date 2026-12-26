export declare function zx_time_weekday(day: number): number;

export declare function zx_time_last_day(year: number, month: number): number;

export declare function zx_time_calendar_date(day: number): number;

export declare function zx_time_contains_day(mask: number, index: number): number;

export declare function zx_time_day_ordinal(date: number): number;

export declare function zx_time_duration_text(seconds: number): string;

export declare function zx_time_month_start(date: number, offset?: number): number;

export declare function zx_time_month_grid(
  date: number,
  offset?: number,
  firstWeekday?: number
): unknown;

export declare function zx_time_picker_clamp(value: number): number;

export declare function zx_time_picker_part(value: number, column: number): number;

export declare function zx_time_picker_pick(
  value: number,
  column: number,
  row: number
): number;

export declare function zx_time_picker_step(
  value: number,
  anchor: number,
  column: number,
  delta: number
): number;

export declare function zx_time_picker_offset(
  row: number,
  visible: number,
  count: number
): number;

export declare function zx_time_parse_utc(text: string): number;

export declare function zx_time_format_utc(milliseconds: number): string;

export declare function zx_time_parse_rfc3339(text: string): number;

export declare function zx_time_now(): number;

export declare function zx_time_today(): number;

export declare function zx_time_local_date(seconds: number): number;

export declare function zx_time_local_minute(seconds: number): number;

export declare function zx_time_clock_text(minute: number): string;

export declare function zx_time_clock_minute(text: string): number;

export declare function zx_time_date_text(date: number): string;

export declare function zx_time_from_local_minute(date: number, minute: number): number;

export declare function zx_time_local_instant(
  date: number,
  minute: number,
  fold: number
): number;

export declare function zx_time_parse_iso_date(text: string): number;

export declare function zx_time_normalize_rfc3339(text: string): string;

export declare function zx_time_normalize_ixdtf(text: string): string;
