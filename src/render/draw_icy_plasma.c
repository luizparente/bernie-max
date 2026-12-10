/*
 * draw_icy_plasma.[ch] - The faint blue plasma round the Icy Sword (see draw_icy_plasma.h).
 */
#include "render/draw_icy_plasma.h"

#include <math.h>

#include "render/draw_util.h"
#include "render/paint.h"

#define SPARKS 5
#define PLASMA_CORE 0xd8fbff
#define PLASMA_MID  0x7fe4ff

void draw_icy_plasma(SDL_Renderer *renderer, int x0, int y0, int x1, int y1, uint32_t seed, float time)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < SPARKS; i++) {
        const uint32_t h = hash2((int)seed, i, 0x91a5u);
        const float life = fmodf(time * (0.9f + (float)(h & 7u) * 0.08f) + (float)(h >> 8 & 255u) / 255.0f, 1.0f);
        const float along = (float)(h >> 16 & 255u) / 255.0f;
        const float drift = (life - 0.5f) * 6.0f;
        const int x = x0 + (int)floorf((float)(x1 - x0) * along + 0.5f) + (int)floorf(2.0f * sinf(life * 9.0f + (float)i) + 0.5f);
        const int y = y0 + (int)floorf((float)(y1 - y0) * along + 0.5f) - (int)floorf(drift + 3.0f);
        const int alpha = (int)(255.0f * sinf(life * 3.14159265f));
        SDL_SetRenderDrawColor(renderer, 0x7f, 0xe4, 0xff, (Uint8)(alpha / 2));
        const SDL_Rect halo = { x - 1, y, 3, 1 };
        SDL_RenderFillRect(renderer, &halo);
        const SDL_Rect halo2 = { x, y - 1, 1, 3 };
        SDL_RenderFillRect(renderer, &halo2);
        SDL_SetRenderDrawColor(renderer, 0xd8, 0xfb, 0xff, (Uint8)alpha);
        const SDL_Rect core = { x, y, 1, 1 };
        SDL_RenderFillRect(renderer, &core);
    }
    /* A crackle: for a moment in each second, a zigzag a few pixels long jumps along the blade. */
    const int beat = (int)(time * 7.0f);
    if (hash2((int)seed, beat, 0xc4ac1eu) % 4u == 0) {
        const uint32_t h = hash2((int)seed, beat, 0x2a2au);
        const float from = (float)(h & 127u) / 255.0f;
        SDL_SetRenderDrawColor(renderer, 0xd8, 0xfb, 0xff, 200);
        for (int k = 0; k < 5; k++) {
            const float along = from + (float)k * 0.1f;
            const int x = x0 + (int)floorf((float)(x1 - x0) * along + 0.5f);
            const int y = y0 + (int)floorf((float)(y1 - y0) * along + 0.5f) + ((k & 1) ? -1 : 1) * (int)(1 + (h >> 8 & 1u));
            const SDL_Rect dot = { x, y, 1, 1 };
            SDL_RenderFillRect(renderer, &dot);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
