/*
 * draw_slide_util.[ch] - The little drawing helpers every Glacier Slide painter shares (see draw_slide_util.h).
 */
#include "render/draw_slide_util.h"

#include <stdlib.h>

#include "render/paint.h"

static void colour(SDL_Renderer *renderer, uint32_t rgb, int alpha, SDL_BlendMode mode)
{
    SDL_SetRenderDrawBlendMode(renderer, mode);
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), (Uint8)alpha);
}

void slide_rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    colour(renderer, rgb, 255, SDL_BLENDMODE_NONE);
    const SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect(renderer, &r);
}

void slide_rect_alpha(SDL_Renderer *renderer, uint32_t rgb, int alpha, int x, int y, int w, int h)
{
    colour(renderer, rgb, alpha, SDL_BLENDMODE_BLEND);
    const SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void slide_rect_add(SDL_Renderer *renderer, uint32_t rgb, int alpha, int x, int y, int w, int h)
{
    colour(renderer, rgb, alpha, SDL_BLENDMODE_ADD);
    const SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void slide_line(SDL_Renderer *renderer, uint32_t rgb, int x0, int y0, int x1, int y1, int thick)
{
    colour(renderer, rgb, 255, SDL_BLENDMODE_NONE);
    const int dx = abs(x1 - x0);
    const int dy = abs(y1 - y0);
    const int steps = dx > dy ? dx : dy;
    for (int i = 0; i <= steps; i++) {
        const int x = steps == 0 ? x0 : x0 + (x1 - x0) * i / steps;
        const int y = steps == 0 ? y0 : y0 + (y1 - y0) * i / steps;
        const SDL_Rect r = { x, y, thick, thick };
        SDL_RenderFillRect(renderer, &r);
    }
}
