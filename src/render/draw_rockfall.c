/*
 * draw_rockfall.c - Abandoned Mine's falling rock (see draw_rockfall.h).
 */
#include "render/draw_rockfall.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_rock_shards.h"
#include "render/draw_util.h"

#define STONE_LIT   0x7a869c
#define STONE       0x55607a
#define STONE_DARK  0x353d52
#define STONE_INK   0x171b28
#define GOLD        0xd9b44a
#define DUST        0x8d97ab
#define DUST_LIGHT  0xb8c0d2

/* A stalactite: a fang that narrows to a point, lit on the right, with a drip of water on its tip now and then. */
static void paint_stalactite(SDL_Renderer *renderer, const Rock *rock, int cx, int top, float time)
{
    const int shake = rock->state == ROCK_WARNING ? ((int)(rock->timer * 50.0f) & 1) * 2 - 1 : 0;        /* it trembles before it lets go */
    const int length = (int)STALACTITE_LENGTH_PX;
    for (int row = 0; row < length; row++) {
        const float t = (float)row / (float)length;
        const int half = (int)((1.0f - t * 0.92f) * STALACTITE_WIDTH_PX / 2.0f + 0.6f);
        const int x = cx + shake;
        fill_row(renderer, x - half, top + row, 2 * half, STONE);
        fill_row(renderer, x - half, top + row, 1, STONE_DARK);
        fill_row(renderer, x + half - 1, top + row, 1, STONE_LIT);
        if (half > 1) {
            fill_row(renderer, x - half, top + row, 1, STONE_INK);
        }
    }
    fill_square(renderer, STONE_INK, cx + shake, top + length - 1, 1);
    if (rock->variant == 1) {
        fill_square(renderer, GOLD, cx + shake, top + 3, 1);                                            /* a fleck of gold in it */
    }
    if (rock->state == ROCK_HANGING && ((int)(time * 0.7f + (float)rock->variant * 1.3f) & 3) == 0) {
        fill_square(renderer, 0x9ad0ee, cx + shake, top + length + 1 + (int)fmodf(time * 9.0f, 4.0f), 1);   /* a drip leaves the tip */
    }
}

/* A rock: a lumpy stone, lit from the upper right, with a dark crack; the boulder has a gold seam and is round. */
static void paint_rock(SDL_Renderer *renderer, const Rock *rock, int cx, int cy, bool boulder, float spin)
{
    const int r = (int)(rock->body.size.x / 2.0f + 0.5f);
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            const float d = sqrtf((float)(dx * dx + dy * dy));
            const float lump = (float)(rng_hash((uint32_t)((dx + 16) * 73856093) ^ (uint32_t)((dy + 16) * 19349663) ^ (uint32_t)rock->variant) % 3u) * 0.35f;
            if (d > (float)r + 0.4f - lump * (boulder ? 0.3f : 1.0f)) {
                continue;
            }
            const bool edge = d > (float)r - 0.9f - lump * 0.3f;
            uint32_t rgb = edge ? STONE_INK : (dx - dy > r / 2 ? STONE_LIT : (dx - dy < -r / 2 ? STONE_DARK : STONE));
            if (boulder) {
                const float a = atan2f((float)dy, (float)dx) + spin;
                if (!edge && fabsf(sinf(a * 2.0f + 0.7f)) < 0.16f && d > 1.0f) {
                    rgb = GOLD;                                                                         /* a seam of gold turning with the roll */
                }
            }
            fill_square(renderer, rgb, cx + dx, cy + dy, 1);
        }
    }
}

/* The dust that shakes down from the roof over a column about to fall. */
static void paint_dust(SDL_Renderer *renderer, int cx, int roof, float t, float time)
{
    for (int k = 0; k < 9; k++) {
        const float phase = fmodf(time * 1.7f + (float)k * 0.37f, 1.0f);
        fill_square(renderer, k % 3 == 0 ? DUST_LIGHT : DUST, cx + (int)(sinf((float)k * 2.1f) * 5.0f), roof + 1 + (int)(phase * 14.0f), phase < 0.5f ? 2 : 1);
    }
    (void)t;
}

void draw_rockfall(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const RockfallField *field = &game->mine.rockfall;
    for (int i = 0; i < MAX_ROCKS; i++) {
        const Rock *rock = &field->items[i];
        if (!rock->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(rock->body.pos.x + rock->body.size.x / 2.0f);
        if (cx < -SHARD_REACH_X || cx > view_w + SHARD_REACH_X) {
            continue;
        }
        if (rock->state == ROCK_BROKEN) {
            draw_rock_shards(renderer, rock, origin_x);                                                 /* it burst where it hit: only the pieces are left */
            continue;
        }
        const int top = to_pixel(rock->body.pos.y);
        const int cy = to_pixel(rock->body.pos.y + rock->body.size.y / 2.0f);
        switch (rock->kind) {
        case ROCK_STALACTITE:
            paint_stalactite(renderer, rock, cx, top, time);
            if (rock->state == ROCK_WARNING) {
                paint_dust(renderer, cx, top, rock->timer, time);
            }
            break;
        case ROCK_PEBBLE:
            fill_square(renderer, STONE_LIT, cx, cy, 2);
            fill_square(renderer, STONE_INK, cx, cy + 1, 1);
            break;
        case ROCK_FALLING:
            if (rock->state == ROCK_WARNING) {
                paint_dust(renderer, cx, to_pixel((float)(CAVE_ROOF_ROWS * TILE_SIZE)), rock->timer, time);
            } else {
                paint_rock(renderer, rock, cx, cy, false, 0.0f);
            }
            break;
        case ROCK_BOULDER:
        default:
            paint_rock(renderer, rock, cx, cy, true, rock->timer * 5.0f);
            break;
        }
    }
}
