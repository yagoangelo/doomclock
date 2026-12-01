# Countdown implementation plan

Goal: configurable MM:SS countdown, five-second zero alert, optional blue cooldown, and optional repeat after cooldown.

Architecture: derive timer state from elapsed monotonic milliseconds; keep parsing/state in timer.c and colors in theme.c. The renderer colors glyphs independently of flames and invalidates cached cells when the theme changes. Keep the clock and F/Q controls.

Constraints: C11/POSIX, no new runtime dependencies; duration 00:01–99:59; yellow digits at <=60 seconds, red at <=10, a subtle red background ramp during the last minute; blink 00:00 for exactly five seconds before cooldown. Cooldown stays blue, including its last seconds. Repeat only with both durations; otherwise hold zero on completion.

- [x] Add CLI and deterministic timing tests for boundaries, rounding, delayed frames, repeat, invalid durations/flag combinations, and clock defaults; observe failure.
- [x] Implement timer configuration and elapsed-time state evaluation. Extend the bitmap renderer to MM:SS up to 99:59 while preserving clock limits.
- [x] Implement blue flame palette, independent yellow/red digits and red backdrop; integrate with cache invalidation and blinking.
- [x] Build and run unit/CLI tests, terminal lifecycle checks (including resize and F), sanitizer checks, and inspect real terminal captures.
- [x] Document commands and behavior, review changes, commit and push to the existing GitHub repository.
