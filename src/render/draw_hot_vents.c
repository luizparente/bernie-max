/*
 * draw_hot_vents.[ch] - The hot-vent grates (see draw_hot_vents.h).
 */
#include "render/draw_hot_vents.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"

#define INK     0x0e1622
#define IRON_HI 0x93a0bc
#define IRON    0x59627e
#define IRON_SH 0x39405a
#define EMBER   0xf4904c
#define EMBER_D 0x9c4440

void draw_hot_vents(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *vent = &game->hotsprings.vents.items[i];
        if (!vent->active) {
            continue;
        }
        const int x = origin_x + to_pixel(vent->base.x);
        if (x < -20 || x > view_w + 20) {
            continue;
        }
        const int y = to_pixel(vent->base.y);
        const bool hot = steam_state(vent) != STEAM_REST;
        fill_row(renderer, x - 11, y - 1, 23, IRON_SH);                  /* no ink under it: it stands in the floor */
        fill_row(renderer, x - 11, y - 2, 23, IRON);
        fill_row(renderer, x - 10, y - 5, 21, IRON);
        fill_row(renderer, x - 10, y - 4, 21, IRON_SH);
        fill_row(renderer, x - 10, y - 3, 21, IRON_SH);
        fill_row(renderer, x - 9, y - 6, 19, IRON_HI);                   /* the raised rim, lit from the right */
        fill_row(renderer, x + 3, y - 5, 7, IRON_HI);
        fill_row(renderer, x - 9, y - 7, 19, INK);
        fill_square(renderer, INK, x - 11, y - 5, 1);
        fill_square(renderer, INK, x + 11, y - 5, 1);
        for (int k = -1; k <= 1; k += 2) {                              /* a brass stud at each end */
            fill_square(renderer, 0xffd070, x + k * 9, y - 2, 2);
        }
        for (int k = -7; k <= 5; k += 3) {                               /* the slots, glowing when it is about to go */
            for (int row = 2; row <= 4; row++) {
                fill_square(renderer, hot ? (row == 2 ? EMBER_D : EMBER) : INK, x + k, y - row - 1, 1);
                fill_square(renderer, hot ? (row == 4 ? 0xffe0a0 : EMBER) : INK, x + k + 1, y - row - 1, 1);
            }
        }
    }
}

void draw_hot_vent_steam(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *vent = &game->hotsprings.vents.items[i];
        if (!vent->active) {
            continue;
        }
        const int x = origin_x + to_pixel(vent->base.x);
        if (x < -30 || x > view_w + 30) {
            continue;
        }
        const int y = to_pixel(vent->base.y) - 6;
        const SteamState state = steam_state(vent);
        if (state == STEAM_BURST) {                                      /* a column of puffs racing up, billowing at the top */
            const float height = (float)(STEAM_JET_ROWS * TILE_SIZE);
            for (int k = 0; k < 9; k++) {
                const float t = fmodf(time * 2.6f + (float)k / 9.0f, 1.0f);
                hot_puff(renderer, x + (int)lroundf(sinf(t * 9.0f + (float)k * 2.0f) * (1.0f + t * 4.0f)), y - (int)(t * height), 4.0f + t * 8.0f, 0.85f, 0.96f - t * 0.3f, &k_hot_steam,
                         (uint32_t)(i * 11 + k));
            }
            continue;
        }
        const float since = vent->phase;                                 /* the rest begins the cycle: what the burst left still hangs and thins */
        if (state == STEAM_REST && since < 0.9f) {
            const float left = 1.0f - since / 0.9f;
            static const int k_drift[4] = { -5, 6, -2, 4 };
            for (int k = 0; k < 4; k++) {
                hot_puff(renderer, x + k_drift[k], y - 20 - k * 8 - (int)(since * 14.0f), 7.0f + since * 7.0f, 0.75f, 0.6f * left, &k_hot_haze, (uint32_t)(i * 5 + k));
            }
        }
        const int count = state == STEAM_HISS ? 4 : 2;
        for (int k = 0; k < count; k++) {
            const float t = fmodf(time * (state == STEAM_HISS ? 2.2f : 0.55f) + (float)k / (float)count, 1.0f);
            hot_puff(renderer, x + (k % 2 == 0 ? -4 : 4) + (int)lroundf(sinf(t * 6.0f + (float)k) * 2.0f), y - 1 - (int)(t * (state == STEAM_HISS ? 14.0f : 18.0f)), 2.0f + t * 3.0f, 0.9f,
                     (state == STEAM_HISS ? 0.95f : 0.55f) * (1.0f - t), &k_hot_steam, (uint32_t)(i + k));
        }
    }
}
