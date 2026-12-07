/*
 * hud.h - Where the money counter sits on the screen ("$ 123", top right).
 *
 * Just the arithmetic of its layout, shared by the renderer, which draws it,
 * and fx.c, which flies each coin Bernie takes into it. The letters are a 5x7
 * bitmap font drawn `scale` times as large (see render.c).
 */
#ifndef BERNIE_HUD_H
#define BERNIE_HUD_H

enum {
    HUD_SCALE = 2,          /* the counter's usual size; it swells to 3 as a coin lands */
    HUD_GLYPH_W = 5,        /* a glyph's bitmap, in bitmap pixels */
    HUD_GLYPH_H = 7,
    HUD_MARGIN = 7          /* screen pixels from the top and right edges */
};

typedef struct HudMoney {
    int x, y;               /* the top-left of the text, screen pixels */
    int width, height;
    int digits;
    int dollar_x;           /* the left of the "$" (glyphs advance 6 * scale) */
    int dollar_cx, dollar_cy;   /* the middle of the "$" */
    int number_x;           /* the left of the first digit */
} HudMoney;

/* Number of digits of `amount` (at least 1; a negative amount counts as 0). */
int hud_digits(int amount);

/* The counter for `amount`, its bitmap pixels `scale` screen pixels across,
 * right-aligned in a screen `view_w` wide. */
HudMoney hud_money_layout(int view_w, int amount, int scale);

#endif /* BERNIE_HUD_H */
