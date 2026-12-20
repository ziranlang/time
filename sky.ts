import {
  sunLongitude as sun,
  moonLongitude as moon,
  moonPhase as phase
} from "./sky.c";

// Valid Gregorian YYYYMMDD and fractional UTC hours. Calendar estimates only.
type SkyAt = (date: number, utcHour: number) => number;

/** Approximate geocentric ecliptic longitude of date in degrees [0, 360). */
export const sunLongitude: SkyAt = sun;
/** Approximate geocentric ecliptic longitude of date in degrees [0, 360). */
export const moonLongitude: SkyAt = moon;
/** Lunar elongation in turns [0, 1), with 0 new and 0.5 full. */
export const moonPhase: SkyAt = phase;
