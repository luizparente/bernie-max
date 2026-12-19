/*
 * draw_mine_darkness.c - The dark of Abandoned Mine (see draw_mine_darkness.h).
 */
#include "render/draw_mine_darkness.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/paint.h"
#include "world/mine_light.h"

/* The alpha of the dark at each of its steps (0 = clear): the last leaves a faint ghost of the scenery, not a hole. */
static const Uint8 k_alpha[MINE_DARK_LEVELS + 1] = { 0, 58, 118, 176, 234 };
#define DARK_R 4
#define DARK_G 6
#define DARK_B 12
#define BATCH 8192

static float falloff(float distance, float radius, float core)
{
    const float u = distance / radius;
    if (u <= core) {
        return 1.0f;
    }
    if (u >= 1.0f) {
        return 0.0f;
    }
    const float t = (1.0f - u) / (1.0f - core);
    return t * t * (3.0f - 2.0f * t);
}

float mine_lit_at(const MineLight *lights, int count, int x, int y)
{
    float best = 0.0f;
    for (int i = 0; i < count; i++) {
        const float dx = (float)x + 0.5f - lights[i].x;
        const float dy = (float)y + 0.5f - lights[i].y;
        if (fabsf(dx) >= lights[i].radius || fabsf(dy) >= lights[i].radius) {
            continue;
        }
        best = maxf(best, falloff(sqrtf(dx * dx + dy * dy), lights[i].radius, lights[i].core) * lights[i].strength);
    }
    return best;
}

int mine_screen_lights(const Game *game, int camera_px, float time, MineLight *out, int max)
{
    const int count = mine_lights(game, time, out, max);
    for (int i = 0; i < count; i++) {
        out[i].x -= (float)camera_px;
    }
    return count;
}

/* Draws the points of one step of the dark, then forgets them. */
static void flush(SDL_Renderer *renderer, SDL_Point *points, int *count, int level)
{
    if (*count > 0) {
        SDL_SetRenderDrawColor(renderer, DARK_R, DARK_G, DARK_B, k_alpha[level]);
        SDL_RenderDrawPoints(renderer, points, *count);
        *count = 0;
    }
}

void draw_mine_darkness(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    MineLight lights[MAX_MINE_LIGHTS];
    const int count = mine_screen_lights(game, camera_px, time, lights, MAX_MINE_LIGHTS);
    static SDL_Point points[MINE_DARK_LEVELS][BATCH];
    int used[MINE_DARK_LEVELS] = { 0 };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int y = 0; y < SCREEN_H; y++) {
        int run_start = 0;                                      /* the row's runs of the full dark are one rectangle each, the rest are points */
        for (int x = 0; x <= view_w; x++) {
            const int level = x < view_w ? dither_level((1.0f - mine_lit_at(lights, count, x, y)) * (float)MINE_DARK_LEVELS, x, y) : -1;
            if (level == MINE_DARK_LEVELS) {
                continue;
            }
            if (x > run_start) {
                SDL_SetRenderDrawColor(renderer, DARK_R, DARK_G, DARK_B, k_alpha[MINE_DARK_LEVELS]);
                const SDL_Rect run = { run_start, y, x - run_start, 1 };
                SDL_RenderFillRect(renderer, &run);
            }
            run_start = x + 1;
            if (level > 0) {
                points[level - 1][used[level - 1]++] = (SDL_Point){ x, y };
                if (used[level - 1] == BATCH) {
                    flush(renderer, points[level - 1], &used[level - 1], level);
                }
            }
        }
    }
    for (int level = 1; level < MINE_DARK_LEVELS; level++) {
        flush(renderer, points[level - 1], &used[level - 1], level);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
