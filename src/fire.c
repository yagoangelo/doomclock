#define _POSIX_C_SOURCE 200809L

#include "fire.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

const uint8_t FIRE_PALETTE[FIRE_MAX_INTENSITY + 1][3] = {
    {0x00, 0x00, 0x00}, {0x1F, 0x07, 0x07}, {0x2F, 0x0F, 0x07}, {0x47, 0x0F, 0x07},
    {0x57, 0x17, 0x07}, {0x67, 0x1F, 0x07}, {0x77, 0x1F, 0x07}, {0x8F, 0x27, 0x07},
    {0x9F, 0x2F, 0x07}, {0xAF, 0x3F, 0x07}, {0xBF, 0x47, 0x07}, {0xC7, 0x47, 0x07},
    {0xDF, 0x4F, 0x07}, {0xDF, 0x57, 0x07}, {0xDF, 0x57, 0x07}, {0xD7, 0x5F, 0x07},
    {0xD7, 0x5F, 0x07}, {0xD7, 0x67, 0x0F}, {0xCF, 0x6F, 0x0F}, {0xCF, 0x77, 0x0F},
    {0xCF, 0x7F, 0x0F}, {0xCF, 0x87, 0x17}, {0xC7, 0x87, 0x17}, {0xC7, 0x8F, 0x17},
    {0xC7, 0x97, 0x1F}, {0xBF, 0x9F, 0x1F}, {0xBF, 0x9F, 0x1F}, {0xBF, 0xA7, 0x27},
    {0xBF, 0xA7, 0x27}, {0xBF, 0xAF, 0x2F}, {0xB7, 0xAF, 0x2F}, {0xB7, 0xB7, 0x2F},
    {0xB7, 0xB7, 0x37}, {0xCF, 0xCF, 0x6F}, {0xDF, 0xDF, 0x9F}, {0xEF, 0xEF, 0xC7},
    {0xFF, 0xFF, 0xFF},
};

static uint32_t rng_state = 0;

static inline uint32_t rng_next(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static void rng_seed_once(void)
{
    if (rng_state != 0)
        return;
    struct timespec ts;
    uint32_t s = 0;
    if (clock_gettime(CLOCK_REALTIME, &ts) == 0)
        s = (uint32_t)ts.tv_nsec ^ (uint32_t)ts.tv_sec * 2654435761u;
    if (s == 0)
        s = 0x9E3779B9u;
    rng_state = s;
}

static int fire_alloc(Fire *f, int w, int h)
{
    if (w <= 0 || h <= 0) {
        f->w = 0;
        f->h = 0;
        f->px = NULL;
        return -1;
    }
    uint8_t *p = calloc((size_t)w * (size_t)h, 1);
    if (!p) {
        f->w = 0;
        f->h = 0;
        f->px = NULL;
        return -1;
    }
    f->w = w;
    f->h = h;
    f->px = p;
    return 0;
}

int fire_init(Fire *f, int w, int h)
{
    rng_seed_once();
    return fire_alloc(f, w, h);
}

void fire_free(Fire *f)
{
    free(f->px);
    f->px = NULL;
    f->w = 0;
    f->h = 0;
}

int fire_resize(Fire *f, int w, int h)
{
    free(f->px);
    f->px = NULL;
    return fire_alloc(f, w, h);
}

void fire_apply_sources(Fire *f, const uint8_t *mask)
{
    if (!f->px || !mask)
        return;
    size_t n = (size_t)f->w * (size_t)f->h;
    for (size_t i = 0; i < n; i++)
        if (mask[i] == 1)
            f->px[i] = FIRE_MAX_INTENSITY;
        else if (mask[i] == 2)
            f->px[i] = 0;
}

void fire_set_floor(Fire *f, int intensity)
{
    if (!f->px || f->h <= 0)
        return;
    if (intensity < 0)
        intensity = 0;
    if (intensity > FIRE_MAX_INTENSITY)
        intensity = FIRE_MAX_INTENSITY;
    memset(f->px + (size_t)(f->h - 1) * (size_t)f->w, intensity, (size_t)f->w);
}

void fire_step(Fire *f)
{
    if (!f->px)
        return;
    rng_seed_once();

    const int w = f->w, h = f->h;
    uint8_t *px = f->px;
    uint32_t s = rng_state;

    /* Slightly fuller flames: 34% of the height, with modest cooling on small screens. */
    int d256 = 27106 / (h > 0 ? h : 1);
    if (d256 < 64)
        d256 = 64;
    if (d256 > 678)
        d256 = 678;
    const int base = d256 >> 8;
    const uint32_t thr = (uint32_t)(d256 & 255);

    for (int y = h - 1; y >= 1; y--) {
        const uint8_t *src = px + (size_t)y * w;
        uint8_t *dst = px + (size_t)(y - 1) * w;
        uint32_t bits = 0;
        int left = 0;
        for (int x = 0; x < w; x++) {
            if (left == 0) {
                s ^= s << 13;
                s ^= s >> 17;
                s ^= s << 5;
                bits = s;
                left = 3; /* 10 bits per pixel: 2 for dx, 8 for decay */
            }
            uint32_t r = bits & 3u;
            uint32_t q = (bits >> 2) & 255u;
            bits >>= 10;
            left--;
            int dx = x + (int)((r + 1u) >> 1) - 1; /* r: 0->-1, 1,2->0, 3->+1 */
            if (dx < 0 || dx >= w)
                continue;
            int v = (int)src[x] - base - (q < thr ? 1 : 0);
            dst[dx] = (uint8_t)(v > 0 ? v : 0);
        }
    }
    rng_state = s;
}
