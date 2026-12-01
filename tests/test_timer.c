#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "timer.h"
#include "theme.h"
#include "font.h"

static void durations(void)
{
    int seconds = 0;
    assert(timer_parse_duration("00:01", &seconds) == 0 && seconds == 1);
    assert(timer_parse_duration("25:00", &seconds) == 0 && seconds == 1500);
    assert(timer_parse_duration("99:59", &seconds) == 0 && seconds == 5999);
    const char *invalid[] = {"", "00:00", "100:00", "01:60", "-1:00", "+1:00", "1:00", "01:0", "01:01x", " 01:00", "999999999999:00"};
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; i++)
        assert(timer_parse_duration(invalid[i], &seconds) != 0);
    TimerConfig config;
    char *normal[] = {"doomfire"};
    assert(timer_parse_args(1, normal, &config) == 0 && config.countdown == 0);
    char *valid[] = {"doomfire", "--cooldown", "05:00", "--repeat-after-cooldown", "--countdown", "25:00"};
    assert(timer_parse_args(6, valid, &config) == 0);
    assert(config.countdown == 1500 && config.cooldown == 300 && config.repeat);
    char *duplicate[] = {"doomfire", "--countdown", "25:00", "--countdown", "01:00"};
    assert(timer_parse_args(5, duplicate, &config) < 0);
}

static void boundaries(void)
{
    TimerConfig cfg = {120, 30, 0};
    TimerView v = timer_view(&cfg, 0);
    assert(v.phase == TIMER_COUNTDOWN && v.seconds == 120 && v.digits == DIGITS_WHITE);
    v = timer_view(&cfg, 59999);
    assert(v.seconds == 61 && v.digits == DIGITS_WHITE && v.background_red == 0);
    v = timer_view(&cfg, 60000);
    assert(v.seconds == 60 && v.digits == DIGITS_YELLOW);
    v = timer_view(&cfg, 90000);
    assert(v.seconds == 30 && v.background_red > 0 && v.background_red < 96);
    v = timer_view(&cfg, 109999);
    assert(v.seconds == 11 && v.digits == DIGITS_YELLOW);
    v = timer_view(&cfg, 110000);
    assert(v.seconds == 10 && v.digits == DIGITS_RED);
    v = timer_view(&cfg, 119999);
    assert(v.seconds == 1 && v.phase == TIMER_COUNTDOWN);
    v = timer_view(&cfg, 120000);
    assert(v.phase == TIMER_ALERT && v.seconds == 0 && v.visible && !v.blue);
    v = timer_view(&cfg, 120500);
    assert(v.phase == TIMER_ALERT && !v.visible);
    v = timer_view(&cfg, 121000);
    assert(v.visible);
    v = timer_view(&cfg, 124999);
    assert(v.phase == TIMER_ALERT && !v.visible);
    v = timer_view(&cfg, 125000);
    assert(v.phase == TIMER_COOLDOWN && v.seconds == 30 && v.blue && v.visible);
    assert(v.digits == DIGITS_WHITE && v.background_red == 0);
    v = timer_view(&cfg, 145000);
    assert(v.seconds == 10 && v.blue && v.digits == DIGITS_WHITE);
    v = timer_view(&cfg, 155000);
    assert(v.phase == TIMER_DONE && v.seconds == 0 && v.visible && v.blue);
    cfg.repeat = 1;
    v = timer_view(&cfg, 155000);
    assert(v.phase == TIMER_COUNTDOWN && v.seconds == 120 && !v.blue);
    /* A delayed frame catches up across several complete cycles, without drift. */
    v = timer_view(&cfg, 465001);
    assert(v.phase == TIMER_COUNTDOWN && v.seconds == 120);
    cfg = (TimerConfig){1, 0, 0};
    assert(timer_view(&cfg, 5999).phase == TIMER_ALERT);
    v = timer_view(&cfg, 6000);
    assert(v.phase == TIMER_DONE && v.seconds == 0 && v.visible && !v.blue);
}

static void colors_and_font(void)
{
    TimerConfig cfg = {120, 30, 0};
    uint8_t palette[THEME_COLORS][3];
    TimerView v = timer_view(&cfg, 60000);
    theme_palette(&v, palette);
    assert(palette[THEME_GLYPH][0] > 200 && palette[THEME_GLYPH][1] > 180 && palette[THEME_GLYPH][2] < 100);
    v = timer_view(&cfg, 110000);
    theme_palette(&v, palette);
    assert(palette[THEME_GLYPH][0] > 200 && palette[THEME_GLYPH][1] < 100);
    assert(palette[0][0] > palette[0][1]);
    v = timer_view(&cfg, 125000);
    theme_palette(&v, palette);
    assert(palette[12][2] > palette[12][0]);
    assert(palette[0][0] == 0 && palette[0][1] == 0 && palette[0][2] == 0);
    assert(palette[THEME_GLYPH][0] == 255 && palette[THEME_GLYPH][2] == 255);
    uint8_t clock[80*48], duration[80*48], other[80*48];
    font_render_time(clock, 80, 48, 23, 59, 1);
    font_render_duration(duration, 80, 48, 23*60+59);
    assert(memcmp(clock, duration, sizeof clock) == 0);
    font_render_duration(other, 80, 48, 99*60+59);
    assert(memcmp(other, duration, sizeof other) != 0);
    uint8_t tiny[] = {99, 0, 99};
    font_render_duration(tiny+1, 1, 1, 5999);
    assert(tiny[0] == 99 && tiny[2] == 99);
}

int main(void)
{
    durations(); boundaries(); colors_and_font();
    puts("Timer, threshold, repeat, palette and font tests passed.");
    return 0;
}
