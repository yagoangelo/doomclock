#ifndef PAUSE_H
#define PAUSE_H
#include <stdint.h>

typedef struct {
    int64_t last_ms;
    int64_t elapsed_ms;
    int fade_ms;
    int paused;
} Playback;

/* Zero-initialize, then advance with monotonic milliseconds since startup. */
void playback_advance(Playback *p, int64_t now_ms);
void playback_toggle(Playback *p);
int playback_blend(const Playback *p); /* eased 0..1000, fire -> aura */
#endif
