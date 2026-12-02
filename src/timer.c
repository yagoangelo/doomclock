#include "timer.h"

#include <string.h>

int timer_parse_duration(const char *text, int *seconds)
{
    if (!text || strlen(text) != 5 || text[2] != ':')
        return -1;
    for (int i = 0; i < 5; i++)
        if (i != 2 && (text[i] < '0' || text[i] > '9'))
            return -1;
    int minutes = (text[0] - '0') * 10 + text[1] - '0';
    int secs = (text[3] - '0') * 10 + text[4] - '0';
    if (secs > 59 || (minutes == 0 && secs == 0))
        return -1;
    *seconds = minutes * 60 + secs;
    return 0;
}

int timer_parse_args(int argc, char **argv, TimerConfig *config)
{
    *config = (TimerConfig){0, 0, 0};
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
            return 1;
        if (strcmp(argv[i], "--repeat-after-cooldown") == 0) {
            if (config->repeat)
                return -1;
            config->repeat = 1;
            continue;
        }
        int *duration = NULL;
        if (strcmp(argv[i], "--countdown") == 0)
            duration = &config->countdown;
        else if (strcmp(argv[i], "--cooldown") == 0)
            duration = &config->cooldown;
        if (!duration || *duration || ++i >= argc ||
            timer_parse_duration(argv[i], duration) != 0)
            return -1;
    }
    if ((!config->countdown && config->cooldown) ||
        (config->repeat && (!config->countdown || !config->cooldown)))
        return -1;
    return 0;
}

void timer_usage(FILE *stream)
{
    fputs("Usage: doomfire [--countdown MM:SS [--cooldown MM:SS]\n"
          "                 [--repeat-after-cooldown]]\n"
          "       doomfire --help\n\n"
          "No options: show the local clock (HH:MM).\n"
          "Durations: 00:01 to 99:59, displayed as MM:SS.\n"
          "--countdown MM:SS          Start a countdown.\n"
          "--cooldown MM:SS           Follow the 5-second zero alert with blue fire.\n"
          "--repeat-after-cooldown    Repeat the cycle; requires both durations.\n\n"
          "Last minute: yellow digits and a gradually redder background.\n"
          "Last 10 seconds: red digits. At zero: blink for 5 seconds.\n"
          "Cooldown stays blue. Without repeat, hold 00:00 after completion.\n"
          "Keys: P pauses/resumes timers with a white aura; F toggles floor fire; Q, Esc or Ctrl+C quits.\n", stream);
}

TimerView timer_view(const TimerConfig *config, int64_t elapsed_ms)
{
    TimerView view = {TIMER_CLOCK, 0, 1, 0, DIGITS_WHITE, 0};
    if (!config->countdown)
        return view;
    if (elapsed_ms < 0)
        elapsed_ms = 0;
    int64_t work = (int64_t)config->countdown * 1000;
    int64_t rest = (int64_t)config->cooldown * 1000;
    int64_t cycle = work + 5000 + rest;
    if (config->repeat && rest > 0)
        elapsed_ms %= cycle;
    if (elapsed_ms < work) {
        int64_t remaining = work - elapsed_ms;
        view.phase = TIMER_COUNTDOWN;
        view.seconds = (int)((remaining + 999) / 1000);
        if (view.seconds <= 60) {
            view.digits = view.seconds <= 10 ? DIGITS_RED : DIGITS_YELLOW;
            /* Keep the background a subdued dark red, even at zero. */
            view.background_red = (int)((60000 - remaining) * 96 / 60000);
        }
    } else if (elapsed_ms < work + 5000) {
        view.phase = TIMER_ALERT;
        view.visible = ((elapsed_ms - work) / 500) % 2 == 0;
        view.digits = DIGITS_RED;
        view.background_red = 96;
    } else {
        view.blue = config->cooldown > 0;
        if (elapsed_ms < cycle) {
            view.phase = TIMER_COOLDOWN;
            view.seconds = (int)((cycle - elapsed_ms + 999) / 1000);
        } else {
            view.phase = TIMER_DONE;
            if (!view.blue) {
                view.digits = DIGITS_RED;
                view.background_red = 96;
            }
        }
    }
    return view;
}
