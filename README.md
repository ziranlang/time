# Time

`clock` exports `monotonicMilliseconds(): number`. Values are nonnegative safe
integers from a host monotonic clock, rounded down to whole milliseconds. Use
differences for local deadlines. The origin is unspecified; do not persist or
exchange readings or treat them as Unix timestamps. Failure to read the clock
throws. The existing `time` entry reexports the same function.

The provider uses POSIX `clock_gettime(CLOCK_MONOTONIC)` on Linux and Android,
Windows `QueryPerformanceCounter`, and Emscripten `emscripten_get_now` on the web.
It shares one portable C99 entry and does not substitute wall time. These are
existing platform APIs; no third-party clock implementation was copied. Calendar
algorithms and their existing public APIs remain in their established C99 files.

The same host header exposes `zx_time_read_realtime` to native clients of
`clockRequest(0, 0)`. Both use the platform wall clock and split signed Unix
seconds from nanoseconds before any floating-point conversion. Windows uses
100 ns FILETIME ticks. POSIX hosts use `CLOCK_REALTIME`.

From the SDK checkout, run `./ziran run modules/time/tests/clock.ts` to exercise
the direct entry and the existing `time` import on the real host.

## Civil dates and intervals

The `civil` entry takes Gregorian `YYYYMMDD` integers from 0001-01-01 through
9999-12-31. `addDays` counts calendar days. `addMonths` clamps to the last
valid day. `isoWeekDate` returns `YYYYWWD` with Monday equal to 1. `overlap`
returns the length of the intersection of two half-open numeric intervals.
Invalid dates, reversed intervals and out-of-range results return NaN.

`occurrence(start, frequency, interval, index)` implements date-only DAILY,
WEEKLY, MONTHLY and YEARLY expansion with a positive integer interval.
Index zero is DTSTART. Invalid dates are skipped as required by RFC 5545
§3.3.10. This entry does not parse RRULE strings or BY* clauses.
`zx_time_local_instant` in `time.c` resolves the host zone's zero-based
minute of day to Unix seconds. Fold 0 chooses the earlier occurrence, fold 1
the later one. A gap returns NaN.

```ts
import { addMonths, occurrence } from "ziran/time/civil";
const clamped = addMonths(20240131, 1); // 20240229
const next = occurrence(20240131, "MONTHLY", 1, 1); // 20240331
```

The existing Gregorian and zone headers supply the arithmetic and transition
resolution. libical 3 (MPL-2.0 or LGPL-2.1) provides a much broader native
calendar engine and would bring its own parsing and timezone dependencies.
The portable subset uses the RFC rules directly. The SDK coverage probes use
date-fns 4.1.0, Day.js 1.11.13, Luxon 3.6.1 and Pendulum 3.1.0 (MIT),
python-dateutil 2.9.0 (Apache-2.0 or BSD) and CPython 3.13.5 (PSF) as test
references only. No upstream implementation is bundled.

## Linux clock requests

`clockRequest` uses the system POSIX clock and pthread APIs directly. CPython
3.13.5 (PSF) is the comparison oracle. No upstream code is copied. Operations
0 and 1 read a clock ID or its resolution. Operation 2 sets a clock using
whole seconds and nanoseconds, subject to host permissions. Results start
with zero and carry separate seconds and nanoseconds to retain precision.
Errors return the system error number and message. Operations 3 and 4 read
the standard and daylight zone names, with 4 first calling `tzset`. Operation
5 returns the CPU clock ID of the current thread. Only the current live
pthread handle can be validated safely. Other handles return ESRCH.

Operations 6 and 7 call the host's POSIX `clock_nanosleep` with a clock ID,
whole seconds and nanoseconds. Use 6 for a duration or 7 for an absolute
deadline. An interrupted duration returns EINTR followed by the remaining
seconds and nanoseconds. Other errors retain the error number and message.
Operation 8 reads the kernel timezone fields for `gettimeofday`. They are
independent of the process timezone. These operations use Linux and Android
system APIs directly, without importing an upstream implementation.

Run `./ziran run modules/time/tests/posix.ts` on Linux to read the current
thread clock. Python probes use an invalid clock ID for setter errors.

## Web clock deadlines

The web provider uses Emscripten libc `clock_getres` and `clock_nanosleep`
for realtime and monotonic clocks. Operations 6 and 7 share duration validation
with Linux. The wait is synchronous on the calling thread. Use asynchronous
scheduling for long delays in interactive pages. The provider rejects other
clock IDs for waits because the browser cannot honor Linux CPU clock deadlines.
`tests/deadlines.ts` checks both clocks, relative waits, absolute deadlines
and invalid arguments on Linux and in Chromium.

## Timestamp precision

`utc.formatUtc` and native `zx_format_utc` in `utc-format.h` share the existing
Gregorian calendar arithmetic and a 25-byte ASCII buffer. The default omits
zero milliseconds. Native callers can retain `.000` for fixed-width records.
The formatter requires no locale, platform date library or external code.

`utc.parseIsoDate` accepts basic and extended calendar, ordinal and ISO week
dates for years 0001–9999. It returns YYYYMMDD or NaN. `rfc3339.normalizeRfc3339`
returns UTC text, preserving every fractional digit and the `:60` marker at
announced leap seconds. Invalid input or a UTC year outside 0001–9999 returns
an empty string. `parseRfc3339` keeps its numeric Unix millisecond contract.
It truncates extra digits and maps an inserted second onto the following
POSIX second. Leap validation uses the UTC transitions in IANA 2026f after
applying the offset. Update the list when IERS announces a new leap second.

`rfc3339.normalizeIxdtf` consumes RFC 9557 annotations. It uses the timestamp
offset to select an instant and ignores elective display hints. Critical UTC,
Etc/UTC, numeric offsets and gregory or iso8601 calendar tags are understood.
Unsupported critical hints and conflicting critical offsets are rejected.
The implementation uses the existing portable Gregorian and UTF-16 helpers.
Host `strptime` cannot preserve arbitrary fractions or validate these annotations.

`civil.dayOfYear` is one-based. `julianDate` converts a Gregorian date to its
proleptic Julian calendar date, while `julianDayNumber` gives the integer day
number at noon. `buddhistDate` uses the modern Thai solar year offset (+543).
These functions use the shared Gregorian ordinal and four-year Julian cycle.
ICU 76.1 provides independent comparison data without a runtime dependency.

`recurrence.expandRRule(start, rule, limit)` takes basic iCalendar dates or
floating/UTC timestamps. It returns ordered strings or null for invalid input.
Use `FREQ=MONTHLY;BYDAY=MO;BYSETPOS=-1;COUNT=3` for the last Monday of each
month. The caller supplies an output bound even for rules without COUNT or
UNTIL. Expansion stays in the supplied civil frame and does not resolve TZID.

## IANA zone rules

`tzif.h` shares the portable TZif parser originally implemented in
`ziran/python-datetime` (BSD-3-Clause). Both ZoneInfo and Temporal use the
same transition table and POSIX future rules. The host reads installed TZif
files under system zone roots. It never changes the process time zone. Hosts
without zone files cannot resolve named regions. The parser follows RFC 9636
and the DST inference used by CPython 3.13.5 (PSF). The tests use IANA 2026f
(public domain). No system calendar library is required for the calculations.
