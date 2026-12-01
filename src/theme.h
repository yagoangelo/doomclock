#ifndef THEME_H
#define THEME_H

#include "fire.h"
#include "timer.h"

#define THEME_GLYPH (FIRE_MAX_INTENSITY + 1)
#define THEME_COLORS (THEME_GLYPH + 1)

/* Fire colors plus a separate glyph color: warnings never recolor the flames. */
void theme_palette(const TimerView *view, uint8_t palette[THEME_COLORS][3]);

#endif
