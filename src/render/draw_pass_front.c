/*
 * draw_pass_front.[ch] - The nearest things of Blizzard Pass (see draw_pass_front.h).
 */
#include "render/draw_pass_front.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "world/level_builder.h"

#define SILVER     0xdce6ff
#define SILVER_DEEP 0x7a88b4
#define FOG_ROWS   5

void draw_pass_front(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int camera_px, int view_w, float time)
{
    (void)sheet;
    /* Ground fog: pale bands near the snow, dithered, drifting left faster than the ground and thicker in a gust. */
    const float thick = 0.55f + 0.45f * wind_warning(&game->pass.wind);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int band = 0; band < FOG_ROWS; band++) {
        const int y = BASE_SURFACE_ROW * TILE_SIZE - 3 - band * 3;
        for (int x = 0; x < view_w; x++) {
            const float wx = (float)(x + camera_px) * 1.15f + time * (18.0f + 9.0f * (float)band);
            const float density = 0.5f + 0.5f * sinf(wx * 0.037f + (float)band * 1.9f) * sinf(wx * 0.011f + (float)band);
            const int level = dither_level(density * thick * (1.0f - (float)band / (float)(FOG_ROWS + 1)) * 2.0f, x, y);
            if (level > 0) {
                SDL_SetRenderDrawColor(renderer, (Uint8)(18 * level), (Uint8)(26 * level), (Uint8)(44 * level), 255);
                SDL_RenderDrawPoint(renderer, x, y);
                SDL_RenderDrawPoint(renderer, x, y + 1);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_pass_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    if (game->clear_ticks <= 0 || !game->has_goal) {
        return;
    }
    const float open = clampf((float)game->clear_ticks * TICK_DT / 1.6f, 0.0f, 1.0f);          /* the clouds part over the first 1.6 s */
    const int gx = origin_x + to_pixel(game_goal_x(game));
    const int ground = game->goal_row * TILE_SIZE;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (int x = gx - 46; x <= gx + 46; x++) {                                    /* a column of moonlight, wider toward the ground */
        const float t = (float)(x - gx) / 46.0f;
        for (int y = 0; y < ground; y += 1) {
            const float reach = 0.25f + 0.75f * (float)y / (float)ground;
            if (fabsf(t) > reach) {
                continue;
            }
            const int level = dither_level(open * (1.0f - fabsf(t) / reach) * 1.6f * (0.6f + 0.4f * (float)y / (float)ground), x, y);
            if (level > 0) {
                SDL_SetRenderDrawColor(renderer, (Uint8)(12 * level), (Uint8)(18 * level), (Uint8)(30 * level), 255);
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    const int rx = gx + 24;                                                       /* the sleigh runner: a long curved silver blade lying in the snow */
    for (int k = 0; k < 22; k++) {
        const int lift = k > 15 ? (k - 15) * (k - 15) / 5 : 0;
        fill_square(renderer, 0x1b2146, rx + k - 1, ground - 3 - lift, 1);
        fill_square(renderer, k % 5 == 0 ? 0xffffff : SILVER, rx + k, ground - 4 - lift, 1);
        fill_square(renderer, SILVER_DEEP, rx + k, ground - 3 - lift, 1);
    }
    if (((int)floorf(time * 3.0f) & 1) == 0) {                                    /* a glint */
        fill_square(renderer, 0xffffff, rx + 8, ground - 6, 1);
        fill_square(renderer, 0xffffff, rx + 7, ground - 5, 1);
        fill_square(renderer, 0xffffff, rx + 9, ground - 5, 1);
        fill_square(renderer, 0xffffff, rx + 8, ground - 4, 1);
        lighting_glow(renderer, &sheet->lighting, GLOW_ICE, rx + 8, ground - 5, 120);
    }
    (void)view_w;
}
