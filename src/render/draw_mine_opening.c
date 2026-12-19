/*
 * draw_mine_opening.c - The way out at the end of Abandoned Mine (see draw_mine_opening.h).
 */
#include "render/draw_mine_opening.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/backdrop_lake.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"

#define BAND_PX        2            /* the arch is cut out of the wall in bands this tall */
#define LIP_PX         11           /* the rock round the opening */
#define FLAKES         14
#define FANGS          9
#define SNOW_LIT       0xf1f6ff
#define SNOW_SHADE     0xb4cdee
#define SNOW_DEEP      0x8fb0dc
#define ROCK_INK       0x0c0f18
#define ROCK_BODY      0x3a4254
#define ROCK_LIT       0x5c6680
#define ROCK_DARK      0x232836
#define SHIP_HULL      0x3c4a6a     /* far off in the day's haze: blue-grey, lighter than the rock */
#define SHIP_DARK      0x2a3550
#define SHIP_SAIL      0xaab8d4
#define SHIP_SNOW      0xeaf2ff

/* Half the opening's width at row `y`: a round arch over (almost) straight sides. */
static int half_width_at(int y, int top, int half_w)
{
    if (y >= top + half_w) {
        return half_w;
    }
    const float v = (float)(top + half_w - y) / (float)half_w;
    return (int)((float)half_w * sqrtf(fmaxf(1.0f - v * v, 0.0f)));
}

static uint32_t rock_at(int x, int y, int depth, bool lit_side)
{
    const uint32_t g = hash2(x, y, 0x3a17u);
    if (depth == 0) {
        return ROCK_INK;
    }
    if (depth <= 1) {
        return lit_side ? ROCK_LIT : ROCK_BODY;
    }
    return (g & 7u) == 0 ? ROCK_DARK : ((g & 15u) == 5 ? ROCK_LIT : ROCK_BODY);
}

/* A ship frozen into the ice far off, seen through the arch: a hull heeled over, two raked masts, a torn sail and a cap of snow on the rail. `x` is its stern, `base` the ice. */
static void wreck(SDL_Renderer *renderer, int x, int base)
{
    for (int row = 0; row < 8; row++) {                                  /* the hull: deep amidships, narrowing to the keel, the bow rising to a prow at the right */
        const int inset = row > 4 ? (row - 4) * 2 : 0;
        const uint32_t tone = row == 7 ? SHIP_SNOW : (row > 3 ? SHIP_DARK : (row < 2 ? SHIP_SNOW : SHIP_HULL));
        fill_row(renderer, x + inset, base - 1 - row, 34 - 2 * inset, tone);
    }
    for (int p = 0; p < 6; p++) {                                       /* the prow */
        fill_square(renderer, SHIP_HULL, x + 31 + p / 2, base - 8 - p, 1);
        fill_square(renderer, SHIP_DARK, x + 31 + p / 2 + 1, base - 8 - p, 1);
    }
    for (int m = 0; m < 2; m++) {
        const int mx = x + 9 + m * 13;
        for (int h = 0; h < 22 - m * 5; h++) {
            fill_square(renderer, SHIP_DARK, mx + h / 9, base - 8 - h, 1);                         /* a mast, raked */
        }
        for (int s = 0; s < 8 - m * 2; s++) {
            fill_row(renderer, mx - 3 + s / 3, base - 18 - m * 3 + s, 7 - s / 2, s % 3 == 2 ? SHIP_SAIL : SHIP_HULL);   /* a square sail, ragged at the foot */
        }
        fill_row(renderer, mx - 4, base - 20 - m * 3, 9, SHIP_DARK);                              /* its yard */
    }
}

void draw_mine_opening(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int camera_px, float time)
{
    if (!game->mine.present || !game->has_goal) {
        return;
    }
    const int mid = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int half_w = MINE_OPENING_COLS * TILE_SIZE / 2;
    if (mid + half_w + LIP_PX < 0 || mid - half_w - LIP_PX > sheet->view_w) {
        return;
    }
    const int top = 2;
    const int bottom = game->goal_row * TILE_SIZE;

    /* The day outside, in bands: each is the next stage's own backdrop shown through the arch's width at that height. */
    for (int y = top; y < bottom; y += BAND_PX) {
        const int half = half_width_at(y + BAND_PX / 2, top, half_w);
        const SDL_Rect band = { mid - half, y, 2 * half, bottom - y < BAND_PX ? bottom - y : BAND_PX };
        SDL_RenderSetClipRect(renderer, &band);
        backdrop_lake_draw(renderer, &sheet->lake_backdrop, &sheet->lighting, camera_px, time);
    }
    SDL_RenderSetClipRect(renderer, NULL);
    wreck(renderer, mid + 24, bottom - 3);                                                     /* beside the pole's cage, on the far ice */
    const SDL_Rect window = { mid - half_w, top, 2 * half_w, bottom - top };                  /* the sun's glow stays in the window: it must not light the wall round it or the ground under it */
    SDL_RenderSetClipRect(renderer, &window);
    lighting_glow(renderer, &sheet->lighting, GLOW_MOON, mid, top + half_w, 230);
    SDL_RenderSetClipRect(renderer, NULL);

    for (int i = 0; i < FLAKES; i++) {                                                       /* flakes drifting through the light, only inside the opening */
        const uint32_t h = hash2(i, 7, 0xf1a5u);
        const float fall = fmodf(time * (14.0f + (float)(h & 7u) * 2.0f) + (float)(h >> 8 & 255u), (float)(bottom - top));
        const int y = top + (int)fall;
        const int x = mid - half_w + (int)(h >> 4) % (2 * half_w) + (int)(3.0f * sinf(time * 1.4f + (float)i));
        if (abs(x - mid) < half_width_at(y, top, half_w) - 2) {
            fill_square(renderer, SNOW_LIT, x, y, (h & 3u) == 0 ? 2 : 1);
        }
    }
    for (int x = mid - half_w; x < mid + half_w; x++) {                                      /* drifts blown in over the sill */
        const float u = (float)(x - (mid - half_w)) / (float)(2 * half_w);
        const int heap = 3 + (int)(3.0f * sinf(u * 9.0f + 1.0f) + 2.0f * sinf(u * 23.0f)) + (int)(hash2(x, 3, 0x5a1u) % 2u);
        for (int d = 0; d < heap && d < 8; d++) {
            fill_square(renderer, d == heap - 1 ? SNOW_LIT : (d > heap - 3 ? SNOW_SHADE : SNOW_DEEP), x, bottom - 1 - d, 1);
        }
    }

    /* The rock: a rim LIP_PX thick hugging the arch (the same arch, larger, is its outer edge), dark against the day at its inner edge, grained beyond. */
    for (int y = 0; y < bottom; y++) {
        const int half = y < top ? 0 : half_width_at(y, top, half_w);
        const int outer = half_width_at(y, top - LIP_PX, half_w + LIP_PX);
        for (int x = mid - outer; x < mid + outer; x++) {
            const int gap = abs(x - mid) - half;                                              /* how far into the rock from the arch's edge: 0 is the dark outline against the day */
            if (gap >= 0) {
                fill_square(renderer, rock_at(x, y, gap < LIP_PX ? gap : LIP_PX, x < mid), x, y, 1);
            }
        }
    }
    for (int i = 0; i < FANGS; i++) {                                                         /* fangs of stone hanging from the arch's crown, longer toward the middle */
        const uint32_t h = hash2(i, 11, 0xfa4au);
        const float u = ((float)i + 0.5f) / (float)FANGS;
        const int x = mid - half_w + (int)(u * (float)(2 * half_w));
        const int base = top + (int)((float)half_w * (1.0f - sqrtf(fmaxf(1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f), 0.0f))));
        const int len = 3 + (int)(h % 8u);
        for (int d = 0; d < len; d++) {
            const int w = (len - d) / 3;
            for (int dx = -w; dx <= w; dx++) {
                fill_square(renderer, d == len - 1 || dx == -w ? ROCK_INK : (dx < 0 ? ROCK_LIT : ROCK_BODY), x + dx, base + d, 1);
            }
        }
    }
}
