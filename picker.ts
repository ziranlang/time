import {
  zx_time_picker_clamp,
  zx_time_picker_offset,
  zx_time_picker_part,
  zx_time_picker_pick,
  zx_time_picker_step
} from "./time.c";

// A negative one means no chosen time.
export const pickerClamp: (value: number) => number = zx_time_picker_clamp as (
  value: number
) => number;

export const pickerPart: (value: number, column: number) => number =
  zx_time_picker_part as (value: number, column: number) => number;

export const pickerPick: (value: number, column: number, row: number) => number =
  zx_time_picker_pick as (value: number, column: number, row: number) => number;

export const pickerStep: (
  value: number,
  anchor: number,
  column: number,
  delta: number
) => number = zx_time_picker_step as (
  value: number,
  anchor: number,
  column: number,
  delta: number
) => number;

export const pickerOffset: (row: number, visible: number, count: number) => number =
  zx_time_picker_offset as (row: number, visible: number, count: number) => number;
