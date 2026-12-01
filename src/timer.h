#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
    int countdown; /* seconds; zero selects the wall clock */
    int cooldown;  /* seconds; zero disables the cooldown */
    int repeat;
} TimerConfig;

typedef enum { TIMER_CLOCK, TIMER_COUNTDOWN, TIMER_ALERT, TIMER_COOLDOWN, TIMER_DONE } TimerPhase;
typedef enum { DIGITS_WHITE, DIGITS_YELLOW, DIGITS_RED } DigitColor;
typedef struct {
    TimerPhase phase;
    int seconds;
    int visible;
    int blue;
    DigitColor digits;
    int background_red;
} TimerView;

/* Strict MM:SS, 00:01 through 99:59. Returns 0 on success, -1 on error. */
int timer_parse_duration(const char *text, int *seconds);
/* Returns 0 for valid options, 1 for help, -1 for invalid options. */
int timer_parse_args(int argc, char **argv, TimerConfig *config);
void timer_usage(FILE *stream);
/* Pure evaluation: elapsed milliseconds from a monotonic clock, no frame drift. */
TimerView timer_view(const TimerConfig *config, int64_t elapsed_ms);

#endif
