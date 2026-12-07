/*
 * draw_debug.[ch] - The F1 overlay: hitboxes and the tile grid.
 */
#include "render/draw_debug.h"

#include "core/config.h"
#include "render/draw_util.h"

static void outline_rect(SDL_Renderer *renderer, Rect rect, int origin_x,
                         Uint8 r, Uint8 g, Uint8 b)
{
    const SDL_Rect box = { origin_x + to_pixel(rect.x), to_pixel(rect.y),
                           to_pixel(rect.w), to_pixel(rect.h) };
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawRect(renderer, &box);
}

void draw_debug(SDL_Renderer *renderer, const Game *game,
                int origin_x, int view_w)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 28);
    for (int col = 1; col < game->map.cols; col++) {
        const int x = origin_x + col * TILE_SIZE;
        if (x >= 0 && x < view_w) {
            SDL_RenderDrawLine(renderer, x, 0, x, SCREEN_H);
        }
    }
    for (int row = 1; row < game->map.rows; row++) {
        SDL_RenderDrawLine(renderer, 0, row * TILE_SIZE, view_w,
                           row * TILE_SIZE);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    outline_rect(renderer, body_rect(&game->player.body), origin_x, 0, 255, 0);

    Rect fist;
    if (player_fist_rect(&game->player, &fist)) {
        outline_rect(renderer, fist, origin_x, 255, 40, 40);
    }

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &game->projectiles.items[i];
        if (p->state == PROJECTILE_FLYING) {
            outline_rect(renderer, body_rect(&p->body), origin_x, 255, 230, 0);
        }
    }
    for (int i = 0; i < MAX_CANES; i++) {
        if (game->canes.items[i].active) {
            outline_rect(renderer, cane_rect(&game->canes.items[i]), origin_x,
                         255, 80, 255);
        }
    }
    if (game->boomerang_item.active) {
        outline_rect(renderer, boomerang_pickup_rect(&game->boomerang_item),
                     origin_x, 255, 200, 40);
    }
    if (game->player.boomerang.flying) {
        outline_rect(renderer, boomerang_rect(&game->player.boomerang), origin_x,
                     255, 230, 0);
    }
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        if (penguin->active) {
            /* Red while it can shove him, orange when it is harmless. */
            const bool harmless = penguin->state != PENGUIN_WALKING;
            outline_rect(renderer, penguin_rect(penguin), origin_x, 255,
                         harmless ? 160 : 40, 40);
        }
    }
}
