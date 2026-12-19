/*
 * draw_icicles.[ch] - Blizzard Pass's icicle clusters (see draw_icicles.h).
 */
#include "render/draw_icicles.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define INK     0x1b2b5a
#define ICE_RIM 0xf4fbff
#define ICE_HI  0xcfe6fb
#define ICE_MID 0x8fb6e8
#define ICE_DEEP 0x5b82c4

/* One tooth: `w` wide at the top, `len` long, hanging from (x, y): its right edge lit, its left in shadow, a rim of light along the lit side and a bright tip. */
static void tooth(SDL_Renderer *renderer, int x, int y, int w, int len)
{
    for (int row = 0; row < len; row++) {
        const int half = (w * (len - row) + len - 1) / len;                          /* narrowing to a point */
        const int left = x - half / 2;
        for (int k = 0; k < half; k++) {
            const bool lit = k >= half - 1;
            const bool shade = k == 0 && half > 2;
            fill_square(renderer, lit ? ICE_RIM : (shade ? ICE_DEEP : (row < len / 2 ? ICE_HI : ICE_MID)), left + k, y + row, 1);
        }
        fill_square(renderer, INK, left - 1, y + row, 1);
        fill_square(renderer, INK, left + half, y + row, 1);
    }
    fill_square(renderer, INK, x, y + len, 1);
}

void draw_icicle_at(SDL_Renderer *renderer, int sx, int top_y, int variant, float shake)
{
    const int jitter = (int)floorf(shake * 1.4f + 0.5f);
    static const int k_len[3][3] = { { 6, 12, 8 }, { 9, 11, 5 }, { 7, 8, 12 } };
    const int *len = k_len[variant % 3];
    tooth(renderer, sx - 4 + jitter, top_y, 3, len[0]);
    tooth(renderer, sx + jitter, top_y, 4, len[1]);
    tooth(renderer, sx + 4 + jitter, top_y, 3, len[2]);
}

void draw_icicle_field(SDL_Renderer *renderer, const IcicleField *field, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *icicle = &field->items[i];
        if (!icicle->active || icicle->state == ICICLE_SHATTERED) {
            continue;
        }
        const int sx = origin_x + (int)floorf(icicle->x + 0.5f);
        if (sx < -12 || sx > view_w + 12) {
            continue;
        }
        const float shake = icicle->state == ICICLE_SHAKING ? sinf(icicle->timer * 90.0f) : 0.0f;
        draw_icicle_at(renderer, sx, (int)floorf(icicle->top + icicle->fell + 0.5f), icicle->variant, shake);
    }
}

void draw_icicles(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    draw_icicle_field(renderer, &game->pass.icicles, origin_x, view_w);
}
