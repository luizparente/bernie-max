/*
 * hud.h - Where the money counter sits on the screen ("$ 123", top right).
 *
 * Just the arithmetic of its layout, shared by the renderer, which draws it,
 * and fx.c, which flies each coin Bernie takes into it. The letters are a 5x7
 * bitmap font drawn `scale` times as large (see render.c).
 */
#ifndef BERNIE_HUD_H
#define BERNIE_HUD_H

/* Bitmap pixels to screen pixels: the counter's usual size, and the size it swells
 * to for a moment as a coin lands (a pixel is then drawn 1 or 2 px wide in turn). */
#define HUD_SCALE 1.0f
#define HUD_SWELL 1.5f

enum {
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

/* The counter for `amount`, its bitmap pixels `scale` screen pixels across (not
 * necessarily a whole number), right-aligned in a screen `view_w` wide. Where
 * a bitmap pixel `n` starts is `lroundf(n * scale)` from the glyph's left. */
HudMoney hud_money_layout(int view_w, int amount, float scale);

#endif /* BERNIE_HUD_H */
