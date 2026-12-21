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

From the SDK checkout, run `./ziran run modules/time/tests/clock.ts` to exercise
the direct entry and the existing `time` import on the real host.
