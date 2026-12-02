#include "aura.h"
#include <stddef.h>

void aura_build(uint8_t *aura, const uint8_t *mask, int w, int h)
{
    if (!aura || !mask || w <= 0 || h <= 0)
        return;
    size_t count = (size_t)w * (size_t)h;
    /* Two-pass Manhattan distance transform, bounded so byte values never wrap. */
    for (size_t i = 0; i < count; i++)
        aura[i] = mask[i] == 1 ? 0 : 254;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t i = (size_t)y * (size_t)w + (size_t)x;
            int d = aura[i];
            if (x > 0 && aura[i-1] + 1 < d) d = aura[i-1] + 1;
            if (y > 0 && aura[i-w] + 1 < d) d = aura[i-w] + 1;
            aura[i] = (uint8_t)d;
        }
    for (int y = h-1; y >= 0; y--)
        for (int x = w-1; x >= 0; x--) {
            size_t i = (size_t)y * (size_t)w + (size_t)x;
            int d = aura[i];
            if (x+1 < w && aura[i+1] + 1 < d) d = aura[i+1] + 1;
            if (y+1 < h && aura[i+w] + 1 < d) d = aura[i+w] + 1;
            aura[i] = (uint8_t)d;
        }
    int radius = h / 14;
    if (radius < 2) radius = 2;
    if (radius > 6) radius = 6;
    for (size_t i = 0; i < count; i++) {
        int distance = aura[i];
        aura[i] = distance > radius ? 0 :
                  (uint8_t)(160 * (radius + 1 - distance) / (radius + 1));
    }
}

int aura_pulse(int64_t elapsed_ms)
{
    int t = (int)(elapsed_ms % 2400);
    if (t < 0) t = 0;
    if (t > 1200) t = 2400 - t;
    int64_t u = t * 1000 / 1200;
    return 800 + (int)(200 * u * u * (3000 - 2 * u) / 1000000000);
}

uint32_t aura_color(uint32_t fire_rgb, uint8_t glow, int glyph,
                    int blend, int pulse)
{
    if (blend <= 0)
        return fire_rgb;
    if (blend > 1000) blend = 1000;
    unsigned gray = glyph ? 255 : (unsigned)(glow * pulse / 1000);
    uint32_t rgb = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        unsigned from = (fire_rgb >> shift) & 255u;
        unsigned value = (from * (1000 - blend) + gray * blend) / 1000;
        rgb |= value << shift;
    }
    return rgb;
}
