#ifndef FIRE_H
#define FIRE_H

#include <stdint.h>

/* Intensity range 0..FIRE_MAX_INTENSITY (classic doom-fire 37-color palette). */
#define FIRE_MAX_INTENSITY 36

/*
 * Fire buffer in "pixel" space. Pixel (x, y) is px[y * w + x], y = 0 is the TOP row.
 * The renderer maps 2 vertical pixels to 1 terminal cell (half blocks), so
 * h is normally rows * 2 and w is cols.
 */
typedef struct {
    int w, h;
    uint8_t *px;
} Fire;

/* Allocates w*h zeroed pixels. Returns 0 on success, -1 on allocation failure. */
int  fire_init(Fire *f, int w, int h);
void fire_free(Fire *f);

/* Reallocates to the new size, all pixels zeroed. Returns 0 / -1. */
int  fire_resize(Fire *f, int w, int h);

/*
 * Heat sources / coolers. mask has the same w*h layout as px. For every i:
 *   mask[i] == 1 -> px[i] = FIRE_MAX_INTENSITY  (glyph pixel, white-hot)
 *   mask[i] == 2 -> px[i] = 0                   (cold pixel: hole inside a glyph box)
 *   otherwise    -> untouched
 */
void fire_apply_sources(Fire *f, const uint8_t *mask);

/*
 * Sets the bottom row (y = h-1) to the given intensity (0 = off), used for an optional
 * floor fire.
 */
void fire_set_floor(Fire *f, int intensity);

/*
 * One simulation step of a doom-fire style spread algorithm, NO net wind:
 * for every pixel (x, y) with y >= 1, processed bottom-up:
 *     dx    = random from {-1, 0, 0, +1}       (symmetric jitter, flames rise straight)
 *     dst_x = x + dx                           (skip if outside 0..w-1)
 *     decay = random integer with mean D (see below)
 *     px[(y-1)*w + dst_x] = max(px[y*w + x] - decay, 0)
 * Flame height must scale with the buffer: a flame born at intensity 36 should die out
 * after roughly 0.34 * h pixels, so D = 36 / (0.34 * h), clamped to [0.25, 2.65].
 * Implement decay as floor(D) + (1 with probability frac(D)), using fixed-point
 * thresholds against PRNG bits (no floats inside the inner loop; compute the
 * threshold once per call from f->h).
 * Use a fast local PRNG (e.g. xorshift32), not rand().
 */
void fire_step(Fire *f);

/* RGB palette, index = intensity 0..36 (0 = black, 36 = white). */
extern const uint8_t FIRE_PALETTE[FIRE_MAX_INTENSITY + 1][3];

#endif
