/*
 * draw_hotsprings_peek.c - The way into the Hot Springs (see draw_hotsprings_peek.h).
 */
#include "render/draw_hotsprings_peek.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "render/draw_util.h"
#include "render/hot_house_art.h"
#include "render/hot_prop_art.h"
#include "render/hot_puff.h"
#include "render/lighting.h"
#include "render/snow_monkey_art.h"

#define INK       0x0e1622
#define WOOD_LIT  0xf4c084
#define WOOD      0xc08450
#define WOOD_SH   0x80503a
#define WOOD_DEEP 0x3a2020
#define SNOW_HI   0xffffff
#define SNOW      0xe4e4f8
#define STONE_HI  0xc4b6cc
#define STONE     0x7c6e92
#define STONE_SH  0x46385c
#define PALE      0xfff4d8
#define POOL_DEEP 17

/* The sign's own small capitals, 3 by 5, a row of three bits each: H O T S P R I N G. */
static const char k_letters[] = "HOTSPRING";
static const uint8_t k_small[9][5] = { { 5, 5, 7, 5, 5 }, { 7, 5, 5, 5, 7 }, { 7, 2, 2, 2, 2 }, { 7, 4, 7, 1, 7 }, { 7, 5, 7, 4, 4 },
                                       { 6, 5, 6, 5, 5 }, { 7, 2, 2, 2, 7 }, { 6, 5, 5, 5, 5 }, { 7, 4, 5, 5, 7 } };

static void small_word(SDL_Renderer *renderer, const char *word, int mid, int y)
{
    int x = mid - ((int)strlen(word) * 4 - 1) / 2;
    for (const char *c = word; *c != '\0'; c++, x += 4) {
        const int glyph = (int)(strchr(k_letters, *c) - k_letters);
        for (int row = 0; row < 5; row++) {
            for (int bit = 0; bit < 3; bit++) {
                if (k_small[glyph][row] & (4 >> bit)) {
                    fill_square(renderer, PALE, x + bit, y + row, 1);
                }
            }
        }
    }
}

/* The signpost: a small board on one post behind the pool, HOT SPRINGS under a cap of snow. */
static void sign(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int w = 33, y = floor_y - 55, x0 = mid - w / 2;
    for (int row = 15; row < 55 - 12; row++) {
        fill_square(renderer, INK, mid - 3, y + row, 1);
        fill_square(renderer, WOOD_SH, mid - 2, y + row, 1);
        fill_square(renderer, WOOD, mid - 1, y + row, 2);
        fill_square(renderer, WOOD_LIT, mid + 1, y + row, 1);
        fill_square(renderer, INK, mid + 2, y + row, 1);
    }
    for (int row = -1; row <= 15; row++) {
        fill_row(renderer, x0 - 1, y + row, w + 2, INK);
        if (row >= 0 && row < 15) {
            fill_row(renderer, x0, y + row, w, row == 0 ? WOOD_LIT : WOOD);
            if (row >= 1 && row < 14) {
                fill_row(renderer, x0 + 1, y + row, w - 2, WOOD_DEEP);               /* a dark panel, so the small capitals read */
            }
        }
    }
    fill_row(renderer, x0 + 1, y - 3, w - 4, SNOW_HI);
    fill_row(renderer, x0, y - 2, w, SNOW_HI);
    fill_row(renderer, x0 - 1, y - 1, w / 2, SNOW);
    fill_row(renderer, x0 + w / 2 + 6, y - 1, w / 2 - 5, SNOW);
    small_word(renderer, "HOT", mid, y + 2);
    small_word(renderer, "SPRINGS", mid, y + 8);
}

/* A round basalt boulder with a lit crown: what the pool is walled with. */
static void boulder(SDL_Renderer *renderer, int cx, int floor_y, int half, int tall)
{
    for (int dy = 0; dy < tall; dy++) {
        const float u = (float)dy / (float)tall;
        const int reach = dy < tall / 2 ? half : (int)lroundf((float)half * sqrtf(1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)));
        const int y = floor_y - 1 - dy;
        fill_square(renderer, INK, cx - reach - 1, y, 1);
        fill_row(renderer, cx - reach, y, reach * 2 + 1, dy > tall - 4 ? STONE_HI : (dy < 3 ? STONE_SH : STONE));
        fill_row(renderer, cx - reach, y, reach / 2 + 1, STONE_SH);
        fill_square(renderer, INK, cx + reach + 1, y, 1);
    }
    fill_row(renderer, cx - half / 2, floor_y - 1 - tall, half + 1, INK);
}

/* Deep milky jade between the boulders, from its skin `POOL_DEEP` px above the floor down to it; a little of what is under the skin shows through. */
static void water(SDL_Renderer *renderer, int x, int floor_y, int w, float time)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int y = floor_y - POOL_DEEP; y < floor_y; y++) {
        const int d = y - (floor_y - POOL_DEEP);
        const uint32_t rgb = d < 1 ? 0xfffcec : (d < 3 ? 0xc4f4dc : (d < 7 ? 0x86dcc0 : (d < 11 ? 0x54b8ac : 0x2e8c88)));
        SDL_SetRenderDrawColor(renderer, (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb, (uint8_t)(d < 1 ? 255 : (d < 7 ? 208 : 244)));
        const SDL_Rect band = { x, y, w, 1 };
        SDL_RenderFillRect(renderer, &band);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    for (int k = 0; k < w; k++) {
        if ((k + (int)(time * 8.0f)) % 11 < 3) {
            fill_square(renderer, 0xfffcec, x + k, floor_y - POOL_DEEP + 3 + (k / 11) % 3, 1);
        }
    }
    for (int k = 0; k < 9; k++) {                                        /* bubbles coming up from the deep */
        const float t = fmodf(time * 0.6f + (float)k * 0.13f, 1.0f);
        fill_square(renderer, 0xc4f4dc, x + 3 + (k * 23) % (w - 6), floor_y - 2 - (int)(t * (float)(POOL_DEEP - 4)), k % 3 == 0 ? 2 : 1);
    }
}

void draw_hotsprings_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time)
{
    if (renderer == NULL || sheet == NULL) {
        return;
    }
    const int skin = floor_y - POOL_DEEP;
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, left_x + 46, floor_y - 34, 90);
    hot_art_draw(renderer, &art_hot_house_pine, k_hot_house_keys, left_x + 30, floor_y - 12, false, INK);      /* behind the sign, its foot under the water */
    hot_art_draw(renderer, &art_hot_house_bamboo, k_hot_house_keys, left_x + 57, floor_y - 12, false, INK);
    for (int k = 0; k < 6; k++) {                                        /* steam rising off the water: what gives the springs away */
        const float t = fmodf(time * 0.16f + (float)k * 0.167f, 1.0f);
        hot_puff(renderer, left_x + 18 + k * 9 + (int)lroundf(sinf(t * 5.0f + (float)k) * 3.0f), skin - 8 - (int)(t * 44.0f), 4.0f + t * 6.0f, 0.75f, 0.95f * (1.0f - t),
                 &k_hot_steam, (uint32_t)k + 2u);
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_WARM, left_x + 66, floor_y - 47, (int)(150.0f + 30.0f * sinf(time * 2.7f)));
    sign(renderer, left_x + 18, floor_y);
    /* A baby snow monkey up to its middle in the water, waving, then splashing. */
    const bool splash = fmodf(time, 1.6f) > 0.8f;
    hot_art_draw(renderer, splash ? &art_snow_monkey_bath1 : &art_snow_monkey_bath0, k_snow_monkey_keys, left_x + 45, skin + 7 - (splash ? 2 : 0), false, INK);
    water(renderer, left_x + 4, floor_y, 72, time);
    fill_row(renderer, left_x + 33, skin, 8, 0xfffcec);                  /* the ripple it makes */
    fill_row(renderer, left_x + 51, skin, 8, 0xfffcec);
    fill_row(renderer, left_x + 28, skin + 1, 7, 0xc4f4dc);
    fill_row(renderer, left_x + 57, skin + 1, 7, 0xc4f4dc);
    boulder(renderer, left_x + 6, floor_y, 6, 21);
    boulder(renderer, left_x + 15, floor_y, 4, 9);
    boulder(renderer, left_x + 73, floor_y, 6, 20);
    boulder(renderer, left_x + 64, floor_y, 4, 8);
    hot_art_draw(renderer, &art_hot_prop_lantern, k_hot_prop_keys, left_x + 73, floor_y - 21, true, INK);   /* its foot on the tall boulder */
    for (int k = 0; k < 9; k++) {                                        /* its splash */
        const float t = fmodf(time * 1.5f + (float)k * 0.111f, 1.0f);
        const int side = k % 2 == 0 ? 1 : -1;
        fill_square(renderer, k % 3 == 0 ? 0xfffcec : 0xb4ecd0, left_x + 45 + side * (13 + (int)(t * 9.0f)), skin - (int)(t * (1.0f - t) * (float)(30 + 4 * k)), 1 + (k % 4 == 0));
    }
    hot_puff(renderer, left_x + 24, skin + 1, 8.0f, 0.4f, 0.7f, &k_hot_scald, 3u);
}
