/*
 * draw_snowfall.[ch] - The falling snow in three depths, behind the action and
 *   in front of it.
 */
#include "render/draw_snowfall.h"

#include "render/draw_util.h"
#include "render/paint.h"

void draw_snowfall(SDL_Renderer *renderer, const Fx *fx, int camera_px,
                   SnowPass pass)
{
    static const uint32_t k_flake_rgb[FX_FLAKE_LAYERS] = { 0xa9bde6, 0xdde9fb,
                                                           0xffffff };
    static const int k_flake_alpha[FX_FLAKE_LAYERS] = { 140, 205, 235 };
    const int width = fx->view_w;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < fx->flake_count; i++) {
        const Flake *f = &fx->flakes[i];
        const bool near_layer = f->layer == FX_FLAKE_LAYERS - 1;
        if (near_layer != (pass == SNOW_IN_FRONT)) {
            continue;
        }
        /* The nearer a flake, the more the camera's movement streams it by. */
        const int shifted = (int)floorf(f->x) -
                            (int)(fx_flake_parallax(f->layer) *
                                  (float)camera_px);
        const int x = ((shifted % width) + width) % width;
        const uint32_t rgb = k_flake_rgb[f->layer];
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                               (Uint8)rgb_b(rgb),
                               (Uint8)k_flake_alpha[f->layer]);
        /* In a storm the flakes are bigger, so they read against the pale mountains and the snow banks too. */
        const int big = fx->headwind > 0.5f && near_layer && i % 5 == 0 ? 1 : 0;                /* the blizzard's big wet flakes right in front of the lens */
        const int size = (near_layer ? 2 : 1) + (fx->storm > 0.5f && f->layer > 0 ? 1 : 0) + big;
        put_dot(renderer, x, (int)f->y, size);
        if (fx->storm > 0.5f && f->layer > 0) {                  /* blown along: a streak trails behind it */
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)(k_flake_alpha[f->layer] / 2));
            const int back = fx->headwind > 0.5f ? -1 : 1;           /* the streak trails away from the way it flies */
            put_dot(renderer, x - back * (2 + f->layer), (int)f->y - 1, 1);
            put_dot(renderer, x - back * (4 + 2 * f->layer), (int)f->y - 1, 1);
            if (fx->headwind > 0.5f) {                                                    /* in the blizzard the streaks are long */
                put_dot(renderer, x - back * (6 + 3 * f->layer), (int)f->y - 2, 1);
            }
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb),
                                   (Uint8)k_flake_alpha[f->layer]);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
