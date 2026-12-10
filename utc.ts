import { native } from "ziran";

// Formats four-digit years and includes milliseconds when nonzero.
export const formatUtc: (milliseconds: number) => string = native("time.formatUtc");

export const parseUtc: (text: string) => number = native("time.parseUtc");
