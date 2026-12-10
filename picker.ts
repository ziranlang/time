import { native } from "ziran/host";

// A negative one means no chosen time.
export const pickerClamp: (value: number) => number = native("time.pickerClamp");

export const pickerPart: (value: number, column: number) => number =
  native("time.pickerPart");

export const pickerPick: (value: number, column: number, row: number) => number =
  native("time.pickerPick");

export const pickerStep: (
  value: number,
  anchor: number,
  column: number,
  delta: number
) => number = native("time.pickerStep");

export const pickerOffset: (row: number, visible: number, count: number) => number =
  native("time.pickerOffset");
