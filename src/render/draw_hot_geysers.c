/*
 * draw_hot_geysers.[ch] - The springs' geysers (see draw_hot_geysers.h).
 */
#include "render/draw_hot_geysers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"
#include "render/paint.h"

#define INK    0x0e1622
#define FROTH  0xfffcec
#define FOAM   0xdcf8dc
#define JADE   0x8adcc4
#define JADE_M 0x54b0ac
#define JADE_D 0x2e7480
#define CRUST_HI 0xf8dcb0
#define CRUST    0xd09c84
#define CRUST_SH 0x8c6070

/* The mouth: a low ring of pale mineral crust with hot water in it. */
static void mouth(SDL_Renderer *renderer, int x, int floor_y, float time, float energy)
{
    fill_row(renderer, x - 11, floor_y - 1, 23, CRUST_SH);               /* no ink under it: it is part of the floor */
    fill_row(renderer, x - 11, floor_y - 2, 23, CRUST_SH);
    fill_row(renderer, x - 10, floor_y - 3, 21, CRUST);
    fill_row(renderer, x - 8, floor_y - 4, 17, CRUST_HI);
    fill_row(renderer, x + 2, floor_y - 3, 8, CRUST_HI);
    fill_row(renderer, x - 6, floor_y - 4, 13, JADE_D);
    fill_row(renderer, x - 5, floor_y - 3, 11, JADE_M);
    fill_row(renderer, x - 2, floor_y - 3, 5, JADE);
    fill_square(renderer, INK, x - 12, floor_y - 1, 1);
    fill_square(renderer, INK, x + 12, floor_y - 1, 1);
    for (int k = 0; k < 2 + (int)(energy * 6.0f); k++) {                 /* bubbles, more and higher as it wakes */
        const float t = fmodf(time * (1.6f + energy * 2.0f) + (float)k * 0.29f, 1.0f);
        const int bx = x - 6 + (k * 7 + 3) % 13;
        const int by = floor_y - 4 - (int)(t * (1.5f + energy * 11.0f));
        const int size = k % 3 == 0 ? 2 : 1;
        fill_square(renderer, t < 0.5f ? FROTH : FOAM, bx, by, size);
        fill_square(renderer, JADE_M, bx, by + size, 1);
    }
}

static void column(SDL_Renderer *renderer, int x, int floor_y, float time, int height)
{
    for (int k = 3; k < height; k++) {
        const float up = (float)k / (float)height;
        const int y = floor_y - k;
        const float flare = clampf((up - 0.72f) / 0.28f, 0.0f, 1.0f);                        /* it bursts wide at the head */
        const int half = (int)lroundf(7.0f + up * 2.0f + flare * flare * 8.0f + sinf((float)k * 0.55f - time * 22.0f) * 1.8f + sinf((float)k * 0.23f - time * 13.0f) * 1.4f);
        for (int dx = -half - 1; dx <= half + 1; dx++) {
            const bool rim = dx < -half || dx > half;
            const float grain = ((float)bayer4(x + dx, y) + 0.5f) / 16.0f;
            if (rim && grain > 0.45f) {
                continue;
            }
            const float stream = sinf((float)dx * 1.3f + sinf((float)k * 0.2f - time * 9.0f)) + (float)dx / (float)(half + 1) * 1.1f + (grain - 0.5f);
            const bool ripple = (int)((float)k + time * 90.0f + fabsf((float)dx) * 1.6f) % 11 == 0;     /* rings of water racing up it */
            const uint32_t rgb = rim ? FOAM : (ripple && dx < half / 2 ? JADE : (stream > -0.5f ? FROTH : (stream > -1.2f ? FOAM : (stream > -1.7f ? JADE : JADE_M))));
            fill_square(renderer, rgb, x + dx, y, 1);
        }
        if ((int)((float)k + time * 130.0f) % 9 == 0) {
            fill_square(renderer, FROTH, x - 2 + (k % 3), y, 2);
        }
    }
    const int top = floor_y - height;
    for (int side = -1; side <= 1; side += 2) {                          /* two sheets of water falling back off the head */
        for (int k = 0; k < height * 2 / 3; k++) {
            const int x1 = x + side * (15 + (int)lroundf(sqrtf((float)k) * 1.5f));
            if ((int)((float)k - time * 70.0f + 700.0f) % 6 < 3) {
                fill_square(renderer, FOAM, x1, top + 4 + k, 1);
                fill_square(renderer, JADE, x1 - side, top + 4 + k, 1);
            }
        }
    }
    for (int k = 0; k < 28; k++) {                                       /* the crown: drops flung up and out, falling back */
        const float t = fmodf(time * 2.3f + (float)k * 0.0357f, 1.0f);
        const int side = k % 2 == 0 ? 1 : -1;
        const int dx = side * (int)(5.0f + t * (float)(8 + (k * 5) % 17));
        const int dy = (int)(-t * (float)(16 + (k * 3) % 9) + t * t * 34.0f);
        fill_square(renderer, t < 0.5f ? FROTH : FOAM, x + dx, top + dy, k % 4 == 0 && t < 0.6f ? 2 : 1);
    }
    hot_puff(renderer, x - 8, top + 1, 11.0f, 0.75f, 0.95f, &k_hot_steam, 11u);
    hot_puff(renderer, x + 9, top - 1, 10.0f, 0.75f, 0.92f, &k_hot_steam, 29u);
    hot_puff(renderer, x, top - 7, 10.0f + sinf(time * 7.0f), 0.8f, 0.92f, &k_hot_steam, 47u);
    hot_puff(renderer, x - 11, floor_y - 4, 6.0f, 0.55f, 0.8f, &k_hot_scald, 5u);
    hot_puff(renderer, x + 11, floor_y - 4, 6.0f, 0.55f, 0.8f, &k_hot_scald, 9u);
}

void draw_hot_geysers(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &game->hotsprings.geysers.items[i];
        if (!geyser->active) {
            continue;
        }
        const int x = origin_x + to_pixel(geyser->x);
        if (x < -30 || x > view_w + 30) {
            continue;
        }
        const int floor_y = to_pixel(geyser->floor_y);
        const float energy = geyser_energy(geyser);
        mouth(renderer, x, floor_y, time + (float)i * 0.4f, energy);
        if (geyser->state == GEYSER_ERUPTING) {
            const float t = clampf(fminf(geyser->timer / 0.16f, (GEYSER_ERUPT_TIME - geyser->timer) / 0.18f), 0.12f, 1.0f);   /* it leaps up, stands, and sinks back */
            column(renderer, x, floor_y, time, (int)(t * (float)(GEYSER_HEIGHT_ROWS * TILE_SIZE - 6)));
        } else {
            for (int k = 0; k < 3; k++) {                                /* steam: a thread at rest, a gathering cloud as it bubbles */
                const float t = fmodf(time * 0.5f + (float)k * 0.333f + (float)i * 0.21f, 1.0f);
                hot_puff(renderer, x + (int)lroundf(sinf(t * 6.0f + (float)k) * 3.0f), floor_y - 8 - (int)(t * (16.0f + energy * 18.0f)), 2.0f + t * (3.0f + energy * 5.0f), 0.85f,
                         (0.45f + energy * 0.4f) * (1.0f - t), &k_hot_scald, (uint32_t)(i * 3 + k));
            }
        }
    }
}
