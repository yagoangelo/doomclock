#ifndef AURA_H
#define AURA_H
#include <stdint.h>

/* Soft, symmetric halo derived from glyph pixels, clipped to the screen. */
void aura_build(uint8_t *aura, const uint8_t *mask, int w, int h);
int aura_pulse(int64_t elapsed_ms); /* gentle 80..100% breathing */
uint32_t aura_color(uint32_t fire_rgb, uint8_t glow, int glyph,
                    int blend, int pulse);
#endif
