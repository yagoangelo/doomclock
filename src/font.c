#define _POSIX_C_SOURCE 200809L

#include "font.h"

#include <string.h>

#define GLYPH_W 5
#define GLYPH_H 7

/* Each row: low 5 bits, MSB (bit 4) = leftmost column. */
static const uint8_t digits[10][GLYPH_H] = {
    /* 0 */ {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
    /* 1 */ {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    /* 2 */ {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
    /* 3 */ {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    /* 4 */ {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
    /* 5 */ {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    /* 6 */ {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},
    /* 7 */ {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    /* 8 */ {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
    /* 9 */ {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
};

/* Colon: 1 column x 7 rows, dots at rows 2 and 4. */
static const uint8_t colon[GLYPH_H] = {0, 0, 1, 0, 1, 0, 0};
static const uint8_t colon_off[GLYPH_H] = {0, 0, 0, 0, 0, 0, 0};

/* Fill a rectangle with a value, clipped to the buffer. */
static void fill_rect(uint8_t *mask, int w, int h, long x, long y, long rw, long rh,
                      uint8_t val)
{
    long x0 = x < 0 ? 0 : x;
    long y0 = y < 0 ? 0 : y;
    long x1 = x + rw;
    long y1 = y + rh;
    if (x1 > w) x1 = w;
    if (y1 > h) y1 = h;
    for (long yy = y0; yy < y1; yy++)
        for (long xx = x0; xx < x1; xx++)
            mask[yy * w + xx] = val;
}

static void draw_glyph(uint8_t *mask, int w, int h, long ox, long oy, int s,
                       const uint8_t *rows, int gw)
{
    /* Whole glyph box first (value 2), then on-pixels (value 1). */
    fill_rect(mask, w, h, ox, oy, (long)gw * s, (long)GLYPH_H * s, 2);
    for (int r = 0; r < GLYPH_H; r++) {
        for (int c = 0; c < gw; c++) {
            if (rows[r] & (1u << (gw - 1 - c)))
                fill_rect(mask, w, h, ox + (long)c * s, oy + (long)r * s, s, s, 1);
        }
    }
}

static void render_pair(uint8_t *mask, int w, int h, int hour, int minute, int colon_on)
{
    if (!mask || w <= 0 || h <= 0)
        return;

    memset(mask, 0, (size_t)w * (size_t)h);

    if (hour < 0) hour = 0;
    if (hour > 99) hour = 99;
    if (minute < 0) minute = 0;
    if (minute > 59) minute = 59;

    /* Largest s with 25*s <= 0.90*w and 7*s <= 0.55*h (integer arithmetic). */
    int s = 1;
    while (25L * (s + 1) * 10 <= 9L * w && 7L * (s + 1) * 20 <= 11L * h)
        s++;

    long tw = 25L * s;
    long th = 7L * s;

    long x0 = ((long)w - tw) / 2;
    if (w < tw)
        x0 = -((tw - w) / 2); /* symmetric clipping when too narrow */

    long bottom = (long)h * 85 / 100;
    long y0 = bottom - th;
    if (y0 + th > h)
        y0 = h - th;
    if (y0 < 0)
        y0 = 0;

    /* Glyph column offsets in font units. */
    static const int col_x[5] = {0, 6, 12, 14, 20};
    int vals[4] = {hour / 10, hour % 10, minute / 10, minute % 10};

    draw_glyph(mask, w, h, x0 + (long)col_x[0] * s, y0, s, digits[vals[0]], GLYPH_W);
    draw_glyph(mask, w, h, x0 + (long)col_x[1] * s, y0, s, digits[vals[1]], GLYPH_W);
    draw_glyph(mask, w, h, x0 + (long)col_x[2] * s, y0, s,
               colon_on ? colon : colon_off, 1);
    draw_glyph(mask, w, h, x0 + (long)col_x[3] * s, y0, s, digits[vals[2]], GLYPH_W);
    draw_glyph(mask, w, h, x0 + (long)col_x[4] * s, y0, s, digits[vals[3]], GLYPH_W);
}

void font_render_time(uint8_t *mask, int w, int h, int hour, int minute, int colon_on)
{
    if (hour > 23) hour = 23;
    render_pair(mask, w, h, hour, minute, colon_on);
}

void font_render_duration(uint8_t *mask, int w, int h, int seconds)
{
    if (seconds < 0) seconds = 0;
    if (seconds > 5999) seconds = 5999;
    render_pair(mask, w, h, seconds / 60, seconds % 60, 1);
}
