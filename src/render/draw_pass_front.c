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
#include "render/draw_layer.h"
#include "render/soft_glow.h"
#include "world/level_builder.h"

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

void draw_pass_exit(SDL_Renderer *renderer, const Game *game, int origin_x)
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
            const int alpha = soft_glow_alpha(1.0f - fabsf(t) / reach, 150.0f * open * (0.6f + 0.4f * (float)y / (float)ground), x, y);
            if (alpha > 0) {
                draw_layer_add(renderer, x, y, 0x5078d0u, alpha);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
