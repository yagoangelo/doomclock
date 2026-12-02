#include "pause.h"

#define FADE_MS 900

void playback_advance(Playback *p, int64_t now_ms)
{
    if (now_ms < p->last_ms)
        return;
    int64_t delta = now_ms - p->last_ms;
    p->last_ms = now_ms;
    if (!p->paused)
        p->elapsed_ms += delta;
    int step = delta > FADE_MS ? FADE_MS : (int)delta;
    p->fade_ms += p->paused ? step : -step;
    if (p->fade_ms < 0) p->fade_ms = 0;
    if (p->fade_ms > FADE_MS) p->fade_ms = FADE_MS;
}

void playback_toggle(Playback *p)
{
    p->paused = !p->paused;
}

int playback_blend(const Playback *p)
{
    int64_t t = p->fade_ms * 1000 / FADE_MS;
    return (int)(t * t * (3000 - 2 * t) / 1000000);
}
