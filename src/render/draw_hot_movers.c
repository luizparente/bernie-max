/*
 * draw_hot_movers.[ch] - What he rides over the hot water (see draw_hot_movers.h).
 */
#include "render/draw_hot_movers.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"
#include "render/paint.h"

#define INK     0x0e1622
#define BARK_HI 0xc88a58
#define BARK    0x8c5638
#define BARK_SH 0x5a3030
#define CUT_HI  0xf8d09c
#define CUT     0xd8a068
#define MOSS_HI 0xa4d884
#define MOSS    0x549464
#define WOOD_HI 0xf4c084
#define WOOD    0xc08450
#define WOOD_SH 0x80503a
#define ROPE    0xe4c898
#define ROPE_SH 0x8c6c54
#define RED     0xd83c30
#define RED_HI  0xff8c62
#define GOLD    0xf0c048
#define FOAM    0xf0fff0
#define JADE    0x8adcc4
#define JADE_M  0x54b0ac

/* The end of a log, seen on: rings in the cut wood. */
static void end_ring(SDL_Renderer *renderer, int cx, int cy)
{
    for (int dy = -5; dy <= 5; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            const float d = sqrtf((float)(dx * dx) / 16.0f + (float)(dy * dy) / 25.0f);
            if (d <= 1.15f) {
                const uint32_t rgb = d > 0.92f ? INK : (d > 0.74f ? BARK_SH : (d > 0.50f ? CUT_HI : (d > 0.30f ? CUT : CUT_HI)));
                fill_square(renderer, d < 0.14f ? BARK_SH : rgb, cx + dx, cy + dy, 1);
            }
        }
    }
}

static void ripples(SDL_Renderer *renderer, int x, int y, int w, float time)
{
    for (int k = 0; k < w + 8; k++) {
        if ((k + (int)(time * 11.0f)) % 7 < 4) {
            fill_square(renderer, FOAM, x - 4 + k, y + (k / 7) % 2, 1);
        }
    }
}

static void log_raft(SDL_Renderer *renderer, int x, int y, int w, float time)
{
    fill_row(renderer, x + 3, y - 1, w - 6, INK);
    static const uint32_t k_round[10] = { BARK_HI, BARK_HI, BARK, BARK, BARK, BARK, BARK_SH, BARK_SH, BARK_SH, INK };
    for (int row = 0; row < 10; row++) {
        fill_row(renderer, x + 2, y + row, w - 4, k_round[row]);
    }
    for (int k = 6; k < w - 8; k += 9) {                                 /* bark furrows */
        fill_row(renderer, x + k + (k / 9) % 3, y + 2 + (k / 9) % 3, 4, BARK_SH);
        fill_row(renderer, x + k + 3, y + 6 + (k / 9) % 2, 5, INK);
        fill_row(renderer, x + k + 3, y + 5 + (k / 9) % 2, 4, BARK_HI);
    }
    for (int k = 5; k < w - 6; k++) {                                    /* moss along the top, hanging in tufts */
        if (hash2(k / 3, w, 0x1060u) % 3u == 0u) {
            fill_square(renderer, MOSS_HI, x + k, y, 1);
            fill_square(renderer, MOSS, x + k, y + 1, k % 3 == 0 ? 1 : 1);
            if (k % 3 == 1) {
                fill_square(renderer, MOSS, x + k, y + 2, 1);
            }
        }
    }
    end_ring(renderer, x + 3, y + 4);
    end_ring(renderer, x + w - 4, y + 4);
    ripples(renderer, x, y + 9, w, time);
}

static void raft(SDL_Renderer *renderer, int x, int y, int w, float time)
{
    fill_row(renderer, x, y - 1, w, INK);
    for (int k = 0; k < w; k++) {
        const int plank = k % 10;
        fill_square(renderer, plank == 9 ? INK : WOOD_HI, x + k, y, 1);
        for (int row = 1; row < 5; row++) {
            fill_square(renderer, plank == 9 ? INK : (plank == 0 ? WOOD_HI : (row == 4 ? WOOD_SH : WOOD)), x + k, y + row, 1);
        }
        fill_square(renderer, INK, x + k, y + 5, 1);
    }
    for (int row = 0; row < 5; row++) {                                  /* the two floats under it: bamboo lashed in bundles */
        const uint32_t rgb = row == 0 ? 0xf8eaa4 : (row < 3 ? 0xd2b058 : (row == 3 ? 0x9a7834 : INK));
        fill_row(renderer, x + 2, y + 6 + row, w / 2 - 4, rgb);
        fill_row(renderer, x + w / 2 + 2, y + 6 + row, w / 2 - 4, rgb);
    }
    for (int k = 4; k < w - 3; k += 10) {
        for (int row = 1; row < 10; row++) {
            fill_square(renderer, row % 2 == 0 ? ROPE : ROPE_SH, x + k + (row > 5 ? 1 : 0), y + row, 2);
        }
    }
    for (int side = 0; side < 2; side++) {                               /* a red post at each corner, a gold cap: low, he stands between them */
        const int px = side == 0 ? x : x + w - 3;
        for (int row = -7; row < 6; row++) {
            fill_square(renderer, side == 0 ? RED : RED_HI, px + 1, y + row, 1);
            fill_square(renderer, RED, px, y + row, 1);
            fill_square(renderer, INK, px - 1, y + row, 1);
            fill_square(renderer, INK, px + 2 + 0, y + row, 1);
        }
        fill_row(renderer, px - 1, y - 9, 4, GOLD);
        fill_row(renderer, px - 1, y - 8, 4, 0xb07c24);
        fill_row(renderer, px, y - 10, 2, 0xfff0a0);
    }
    ripples(renderer, x, y + 10, w, time);
}

/* A deck riding a column of hot water that reaches down to where it rises from. */
static void geyser_deck(SDL_Renderer *renderer, int x, int y, int w, int foot, float time)
{
    const int mid = x + w / 2;
    for (int k = y + 7; k < foot; k++) {
        const int half = (int)lroundf(5.0f + sinf((float)k * 0.5f - time * 20.0f) * 1.5f + (float)(k - y) * 0.03f);
        for (int dx = -half; dx <= half; dx++) {
            const float grain = ((float)bayer4(mid + dx, k) + 0.5f) / 16.0f;
            const float stream = sinf((float)dx * 1.2f + sinf((float)k * 0.2f - time * 8.0f)) + (float)dx / (float)(half + 1) + (grain - 0.5f);
            fill_square(renderer, stream > 0.6f ? FOAM : (stream > -0.4f ? JADE : JADE_M), mid + dx, k, 1);
        }
    }
    hot_puff(renderer, mid - 8, y + 10, 8.0f, 0.7f, 0.95f, &k_hot_steam, 3u);
    hot_puff(renderer, mid + 8, y + 10, 8.0f + sinf(time * 8.0f), 0.7f, 0.95f, &k_hot_steam, 7u);
    for (int k = 0; k < 8; k++) {
        const float t = fmodf(time * 2.0f + (float)k * 0.125f, 1.0f);
        const int side = k % 2 == 0 ? 1 : -1;
        fill_square(renderer, FOAM, mid + side * (int)(8.0f + t * (float)(w / 2)), y + 8 + (int)(t * t * 16.0f - t * 6.0f), 1);
    }
    fill_row(renderer, x, y - 1, w, INK);
    fill_row(renderer, x, y, w, WOOD_HI);
    fill_row(renderer, x, y + 1, w, WOOD);
    fill_row(renderer, x, y + 2, w, WOOD);
    fill_row(renderer, x, y + 3, w, WOOD_SH);
    fill_row(renderer, x, y + 4, w, INK);
    fill_row(renderer, x + 3, y + 5, w - 6, BARK_SH);
    fill_row(renderer, x + 5, y + 6, w - 10, INK);
    for (int k = 0; k < w; k += 8) {
        fill_square(renderer, INK, x + k, y + 1, 1);
        fill_square(renderer, INK, x + k, y + 2, 1);
        fill_square(renderer, GOLD, x + k + 4, y + 2, 1);
    }
    fill_square(renderer, INK, x - 1, y, 1);
    fill_square(renderer, INK, x + w, y, 1);
}

void draw_hot_movers(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->hotsprings.movers.items[i];
        if (!mover->active) {
            continue;
        }
        const int x = origin_x + to_pixel(mover->pos.x);
        const int y = to_pixel(mover->pos.y);
        const int w = to_pixel(mover->width);
        if (x > view_w + 8 || x + w < -8) {
            continue;
        }
        if (mover->kind == MOVER_LIFT) {
            raft(renderer, x, y, w, time);
        } else if (mover->kind == MOVER_PISTON) {
            const int low = to_pixel(mover->from.y > mover->to.y ? mover->from.y : mover->to.y) + TILE_SIZE;
            geyser_deck(renderer, x, y, w, low > SCREEN_H ? SCREEN_H : low, time);
        } else {
            log_raft(renderer, x, y, w, time);
        }
    }
}
