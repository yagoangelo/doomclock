#include "theme.h"

void theme_palette(const TimerView *view, uint8_t palette[THEME_COLORS][3])
{
    for (int i = 0; i <= FIRE_MAX_INTENSITY; i++) {
        int r = FIRE_PALETTE[i][0];
        int g = FIRE_PALETTE[i][1];
        int b = FIRE_PALETTE[i][2];
        if (view->blue) {
            /* Preserve the original intensity progression, from navy to icy white. */
            palette[i][0] = (uint8_t)b;
            palette[i][1] = (uint8_t)((r + g) / 2);
            palette[i][2] = (uint8_t)r;
        } else {
            /* Blend a subtle red backdrop most strongly into the darkest pixels. */
            palette[i][0] = (uint8_t)(r + view->background_red * (255 - r) / 255);
            palette[i][1] = (uint8_t)g;
            palette[i][2] = (uint8_t)b;
        }
    }
    palette[THEME_GLYPH][0] = 255;
    palette[THEME_GLYPH][1] = view->digits == DIGITS_RED ? 48 :
                            view->digits == DIGITS_YELLOW ? 220 : 255;
    palette[THEME_GLYPH][2] = view->digits == DIGITS_RED ? 48 :
                            view->digits == DIGITS_YELLOW ? 48 : 255;
}
