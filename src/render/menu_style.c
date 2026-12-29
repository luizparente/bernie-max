#include "render/menu_style.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"

const uint32_t k_menu_gold_rows[FONT_H] = { 0xfff3a0, 0xfff3a0, 0xffd23f, 0xffd23f,
                                            0xffc02f, 0xff9e2c, 0xff9e2c };

void menu_fill(SDL_Renderer *renderer, int x, int y, int w, int h, uint32_t rgb,
               int alpha)
{
    SDL_SetRenderDrawBlendMode(renderer, alpha < 255 ? SDL_BLENDMODE_BLEND
                                                     : SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), (Uint8)alpha);
    const SDL_Rect box = { x, y, w, h };
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

float menu_progress(float now, float start, float seconds)
{
    return clampf((now - start) / seconds, 0.0f, 1.0f);
}

bool menu_blink_on(float time, float period)
{
    return fmodf(time, period) < period / 2.0f;
}

TextStyle menu_gradient(const uint32_t rows[FONT_H], uint32_t outline,
                        uint32_t extrude, int depth)
{
    TextStyle style = { .top = 0, .top_edge = false, .outline = outline,
                        .outlined = true, .extrude = extrude, .depth = depth,
                        .alpha = 255 };
    for (int row = 0; row < FONT_H; row++) {
        style.face[row] = rows[row];
    }
    return style;
}

void menu_hint(SDL_Renderer *renderer, const char *text, int view_w, int y, float time)
{
    if (menu_blink_on(time, 1.0f)) {
        TextStyle cyan = text_style_plain(MENU_INK, MENU_CYAN, MENU_CYAN);
        cyan.outlined = false;
        cyan.top_edge = false;
        text_draw(renderer, text, (view_w - text_width(text, 1)) / 2, y, 1, &cyan);
    }
}

void menu_panel(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    menu_fill(renderer, x - 3, y - 3, w + 6, h + 6, MENU_RED, 255);
    menu_fill(renderer, x - 2, y - 2, w + 4, h + 4, MENU_INK, 255);
    menu_fill(renderer, x - 1, y - 1, w + 2, h + 2, MENU_GOLD, 255);
    menu_fill(renderer, x, y, w, h, MENU_INK, 255);
}
