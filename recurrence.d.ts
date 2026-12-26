/** Basic iCalendar DATE or floating/UTC DATE-TIME in and out. Invalid input returns null. */
export declare function expandRRule(
  start: string,
  rule: string,
  limit: number
): string[] | null;
