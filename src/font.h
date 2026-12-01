#ifndef FONT_H
#define FONT_H

#include <stdint.h>

/*
 * Big-digit clock rasterizer.
 *
 * Built-in bitmap font: glyphs '0'..'9' are 5 columns x 7 rows; ':' is 1 column x 7 rows
 * (two dots, at rows 2 and 4). Glyphs are separated by 1 empty column.
 * So "HH:MM" is 5+1+5+1+1+1+5+1+5 = 25 columns x 7 rows in font units.
 *
 * font_render_time() clears mask (w*h bytes, mask[y*w + x], y = 0 is top) and draws
 * "HH:MM" into it:
 *   1 = "on" glyph pixel,
 *   2 = "off" pixel that lies inside a glyph's own scaled box (5s x 7s for digits,
 *       1s x 7s for the colon) -- these get cooled to black so holes in digits like
 *       0, 4, 6, 8, 9 stay readable. When colon_on == 0, the colon box is all 2.
 *   0 = everything else (including the 1-unit gaps between glyphs).
 *   - integer scale s = largest value such that 25*s <= w*0.90 and 7*s <= h*0.55,
 *     minimum 1. (If even s = 1 doesn't fit, draw what fits, clipped; never write
 *     outside the buffer.)
 *   - Horizontally centered.
 *   - Vertically: the text's bottom edge sits at 85% of h (leaving room above for
 *     flames to rise), clamped so the text stays inside the buffer.
 *   - If colon_on == 0, the ':' glyph is left empty (blinking colon), but its
 *     space is still reserved so digits don't move.
 *   - hour 0..23, minute 0..59, always 2 digits each, zero padded.
 */
void font_render_time(uint8_t *mask, int w, int h, int hour, int minute, int colon_on);

/* MM:SS duration, clamped to 00:00..99:59, with a steady colon. */
void font_render_duration(uint8_t *mask, int w, int h, int seconds);

#endif
