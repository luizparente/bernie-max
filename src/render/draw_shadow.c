/*
 * draw_shadow.[ch] - Blob shadows on the ground under Bernie and the penguins.
 */
#include "render/draw_shadow.h"

#include "core/config.h"
#include "render/draw_util.h"

/* Strongest the blob shadow gets, with Bernie's feet on the ground. */
#define SHADOW_MAX_ALPHA 120

#define SHADOW_REACH_PX 88

void draw_shadow_under(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const TileMap *map, float feet_x, float feet_y,
                       int origin_x)
{
    const int col = (int)floorf(feet_x / (float)TILE_SIZE);

    int row = (int)floorf(feet_y / (float)TILE_SIZE);
    while (row < map->rows && !tilemap_is_solid(map, col, row)) {
        row++;
    }
    const float distance = (float)(row * TILE_SIZE) - feet_y;
    if (row >= map->rows || distance < -1.0f ||
        distance > (float)SHADOW_REACH_PX) {
        return;
    }

    const int size = distance < 10.0f ? 0 : (distance < 34.0f ? 1 : 2);
    const SDL_Rect *src = &sheet->rects[SPRITE_SHADOW_0 + size];
    const int alpha = SHADOW_MAX_ALPHA - (int)(distance * 0.9f);

    /* The solid run of floor under him, at most one tile either side. */
    int lo_col = col;
    int hi_col = col;
    while (lo_col > col - 1 && tilemap_is_solid(map, lo_col - 1, row)) {
        lo_col--;
    }
    while (hi_col < col + 1 && tilemap_is_solid(map, hi_col + 1, row)) {
        hi_col++;
    }
    const int lo = origin_x + lo_col * TILE_SIZE;
    const int hi = origin_x + (hi_col + 1) * TILE_SIZE;

    int x = origin_x + to_pixel(feet_x) - src->w / 2;
    int left = 0;
    int width = src->w;
    if (x < lo) {
        left = lo - x;
        width -= left;
        x = lo;
    }
    if (x + width > hi) {
        width = hi - x;
    }
    if (width <= 0) {
        return;
    }

    const SDL_Rect part = { src->x + left, src->y, width, src->h };
    const SDL_Rect dst = { x, row * TILE_SIZE, width, src->h };
    SDL_SetTextureAlphaMod(sheet->atlas, (Uint8)(alpha < 24 ? 24 : alpha));
    SDL_RenderCopy(renderer, sheet->atlas, &part, &dst);
    SDL_SetTextureAlphaMod(sheet->atlas, 255);
}

void draw_player_shadow(SDL_Renderer *renderer,
                        const SpriteSheet *sheet, const Game *game,
                        int origin_x)
{
    const Body *body = &game->player.body;
    draw_shadow_under(renderer, sheet, &game->map,
                      body->pos.x + body->size.x / 2.0f,
                      body->pos.y + body->size.y, origin_x);
}
