#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "pause.h"
#include "aura.h"
#include "timer.h"

int main(void)
{
    Playback p = {0};
    playback_advance(&p, 250);
    assert(p.elapsed_ms == 250);
    playback_toggle(&p);
    playback_advance(&p, 700);
    assert(p.elapsed_ms == 250 && playback_blend(&p) > 0 && playback_blend(&p) < 1000);
    int halfway = playback_blend(&p);
    playback_toggle(&p);
    assert(playback_blend(&p) == halfway); /* reversing a fade must not jump */
    playback_advance(&p, 1150);
    assert(p.elapsed_ms == 700 && playback_blend(&p) == 0);
    playback_toggle(&p);
    playback_advance(&p, 100000);
    assert(p.elapsed_ms == 700 && playback_blend(&p) == 1000);
    playback_toggle(&p);
    playback_advance(&p, 100300);
    assert(p.elapsed_ms == 1000);
    TimerConfig cfg = {1, 2, 1};
    assert(timer_view(&cfg, p.elapsed_ms).phase == TIMER_ALERT);
    playback_advance(&p, 105300);
    assert(timer_view(&cfg, p.elapsed_ms).phase == TIMER_COOLDOWN);
    playback_toggle(&p);
    playback_advance(&p, 999999);
    assert(timer_view(&cfg, p.elapsed_ms).seconds == 2);
    playback_toggle(&p);
    playback_advance(&p, 1001999);
    assert(timer_view(&cfg, p.elapsed_ms).phase == TIMER_COUNTDOWN);

    uint8_t mask[49] = {0}, aura[49];
    mask[3*7+3] = 1;
    aura_build(aura, mask, 7, 7);
    assert(aura[3*7+2] > aura[3*7+1]);
    assert(aura[3*7+2] == aura[3*7+4]);
    assert(aura[0] == 0);
    assert(aura_color(0xff3000, 120, 0, 0, 1000) == 0xff3000);
    assert(aura_color(0xff3000, 120, 0, 1000, 1000) == 0x787878);
    assert(aura_color(0xff3000, 120, 1, 1000, 800) == 0xffffff);
    assert(aura_color(0x600000, 0, 0, 1000, 1000) == 0);
    uint32_t middle = aura_color(0xff3000, 120, 0, 500, 1000);
    assert(middle != 0xff3000 && middle != 0x787878);
    assert(aura_pulse(0) != aura_pulse(1200));
    uint8_t guard[] = {17, 0, 23}, one[] = {1};
    aura_build(guard+1, one, 1, 1);
    assert(guard[0] == 17 && guard[2] == 23);
    puts("Pause timing, reversible fades, aura colors and bounds passed.");
}
