#include "render/draw_map_banner.h"

#include <math.h>

#include "render/menu_style.h"
#include "render/text.h"

enum {
    TEXT_Y = 5,
    RIBBON_Y = 2,
    RIBBON_H = 21,
    CAP = 18,                   /* room for a star at each end, px */
    GLINT_WIDTH = 7
};

#define GLINT_EVERY 5.0f        /* seconds between glints */
#define GLINT_SECONDS 0.9f      /* how long one takes to cross */

static void draw_star(SDL_Renderer *renderer, int x, int y, int arm, int alpha)
{
    menu_fill(renderer, x - arm, y, 2 * arm + 1, 1, MENU_GOLD, alpha);
    menu_fill(renderer, x, y - arm, 1, 2 * arm + 1, MENU_GOLD, alpha);
    menu_fill(renderer, x, y, 1, 1, 0xffffff, alpha);
}

void draw_map_banner(SDL_Renderer *renderer, const char *name, int view_w, float time)
{
    const int scale = text_width(name, 2) + 2 * CAP + 16 <= view_w ? 2 : 1;
    const int text_w = text_width(name, scale);
    const int text_x = (view_w - text_w) / 2;
    const int ribbon_w = text_w + 2 * CAP;
    const int ribbon_x = (view_w - ribbon_w) / 2;

    menu_fill(renderer, ribbon_x + 1, RIBBON_Y + 2, ribbon_w, RIBBON_H, 0x050c24, 120);      /* its shadow */
    menu_fill(renderer, ribbon_x, RIBBON_Y, ribbon_w, RIBBON_H, MENU_GOLD, 255);
    menu_fill(renderer, ribbon_x + 1, RIBBON_Y + 1, ribbon_w - 2, RIBBON_H - 2, MENU_INK, 255);
    menu_fill(renderer, ribbon_x + 1, RIBBON_Y + RIBBON_H - 4, ribbon_w - 2, 3, MENU_RED, 255);
    menu_fill(renderer, ribbon_x + 1, RIBBON_Y + RIBBON_H - 4, ribbon_w - 2, 1, 0xff4a62, 255);
    /* The stars at either end take turns to blaze. */
    const float turn = 0.5f + 0.5f * sinf(time * 2.6f);
    draw_star(renderer, ribbon_x + CAP / 2, RIBBON_Y + RIBBON_H / 2 - 1, 3, 120 + (int)(135.0f * turn));
    draw_star(renderer, ribbon_x + ribbon_w - CAP / 2 - 1, RIBBON_Y + RIBBON_H / 2 - 1, 3,
              120 + (int)(135.0f * (1.0f - turn)));

    const TextStyle style = menu_gradient(k_menu_gold_rows, MENU_INK, MENU_DARK_RED, 1);
    text_draw(renderer, name, text_x, TEXT_Y, scale, &style);

    /* The glint: the same letters in white, but only inside a thin band that moves across them. */
    const float sweep = fmodf(time, GLINT_EVERY) / GLINT_SECONDS;
    if (sweep < 1.0f) {
        const int band = text_x - GLINT_WIDTH + (int)(sweep * (float)(text_w + 2 * GLINT_WIDTH));
        const SDL_Rect clip = { band, TEXT_Y - 2, GLINT_WIDTH, 2 * FONT_H + 6 };
        const TextStyle white = text_style_plain(MENU_INK, 0xffffff, 0xffffff);
        SDL_RenderSetClipRect(renderer, &clip);
        text_draw(renderer, name, text_x, TEXT_Y, scale, &white);
        SDL_RenderSetClipRect(renderer, NULL);
    }
}
