# Changelog

## Unreleased
- Native callers can format UTC timestamps with fixed or optional milliseconds.
- Wall clock reads preserve fractional ticks near second boundaries on Windows and web.
- Web programs can wait on realtime and monotonic deadlines and read each clock’s resolution.
- Read TZif offsets and convert Unix seconds and normalized civil dates with typed calendar and time zone functions.
- Web applications can read IANA time zone transitions from their packaged database.
- Linux and Android callers can wait on POSIX clock deadlines and read the kernel timezone fields.
- Embedded apps can use calendar functions without requesting access to POSIX clocks.
- Share IANA zone transitions and recurring daylight-saving rules across date libraries.
- Expand iCalendar recurrence rules and convert dates to Julian and modern Thai Buddhist calendars.
- Parse ISO ordinal and week dates and preserve precise fractions and announced leap seconds in UTC text, including annotated timestamps.

- Linux programs can read POSIX clocks, resolution, thread CPU time and timezone names, and request clock updates subject to host permissions.
