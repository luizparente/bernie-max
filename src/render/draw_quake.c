/*
 * draw_quake.c - The picture thrown by the mine's earthquake (see draw_quake.h).
 */
#include "render/draw_quake.h"

#include "core/config.h"

bool draw_quake_begin(SDL_Renderer *renderer, const Game *game, int view_w)
{
    int dx;
    int dy;
    quake_shake(&game->quake, &dx, &dy);
    if (dx == 0 && dy == 0) {
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);                                  /* (clears the whole target, whatever the viewport) */
    const SDL_Rect thrown = { dx, dy, view_w, SCREEN_H };
    SDL_RenderSetViewport(renderer, &thrown);
    return true;
}

void draw_quake_end(SDL_Renderer *renderer, bool shifted)
{
    if (shifted) {
        SDL_RenderSetViewport(renderer, NULL);
    }
}
