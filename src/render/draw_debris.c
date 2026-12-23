/*
 * draw_debris.[ch] - The pieces of a broken present or cane, cut from their
 *   sprite and spun in quarter turns.
 */
#include "render/draw_debris.h"

#include "core/config.h"
#include "render/draw_util.h"

/* The art a block's pieces are cut from: plain, as it was before it broke. */
static SpriteId debris_sprite(TileType type, int present_look, LevelTheme theme)
{
    switch (type) {
    case TILE_PRESENT:
        return theme == LEVEL_THEME_HALLS ? SPRITE_HALLS_CASKET_0 + present_look % HALLS_CASKET_LOOKS : SPRITE_TILE_PRESENT_0 + present_look;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK_0;
    case TILE_CRACKED:
        return SPRITE_FORT_CRACKED_0;
    case TILE_GATE:
        return SPRITE_FORT_GATE;
    case TILE_FROST_WALL:
        return SPRITE_LAKE_ICE_0;
    default:
        return SPRITE_TILE_EARTH_0;
    }
}

void draw_debris(SDL_Renderer *renderer, const SpriteSheet *sheet,
                 const DebrisPool *pool, const Fx *fx, int origin_x, LevelTheme theme)
{
    const int size = TILE_SIZE / DEBRIS_GRID;

    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &pool->items[i];
        if (!d->active) {
            continue;
        }

        const SDL_Rect *tile = &sheet->rects[
            d->source == DEBRIS_FROM_CANE
                ? SPRITE_CANE_BITS
                : debris_sprite(d->tile, fx_debris_look(fx, i), theme)];
        const SDL_Rect src = { tile->x + d->piece_col * size,
                               tile->y + d->piece_row * size, size, size };
        const SDL_Rect dst = { origin_x + to_pixel(d->pos.x) - size / 2,
                               to_pixel(d->pos.y) - size / 2, size, size };
        SDL_RenderCopyEx(renderer, sheet->atlas, &src, &dst,
                         90.0 * (double)debris_quarter_turns(d), NULL,
                         SDL_FLIP_NONE);
    }
}
