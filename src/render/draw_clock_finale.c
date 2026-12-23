/*
 * draw_clock_finale.c - See draw_clock_finale.h.
 */
#include "render/draw_clock_finale.h"

#include "core/config.h"
#include "core/tuning.h"

#define SHUDDER_RATE 24.0f

bool draw_clock_shudder_begin(SDL_Renderer *renderer, const Game *game, int view_w)
{
    const float since = game->clocktower.finale;
    if (since <= 0.0f || since >= CLOCK_SHUDDER_SECONDS) {
        return false;
    }
    const int beat = (int)(since * SHUDDER_RATE);
    const int reach = since < CLOCK_SHUDDER_SECONDS / 2.0f ? CLOCK_SHUDDER_PX : 1;       /* it settles */
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const SDL_Rect thrown = { (beat % 2 == 0) ? reach : -reach, (beat % 4 < 2) ? 1 : -1, view_w, SCREEN_H };
    SDL_RenderSetViewport(renderer, &thrown);
    return true;
}
