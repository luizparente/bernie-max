/*
 * draw_tiles.[ch] - The ground, bricks, presents, ladders and their glints,
 *   shaded by depth under the snow. Only reads the map; the floating presents'
 *   hover comes from Fx.
 */
#include "render/draw_tiles.h"

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"

/* Ground this many tiles under the snow is as dark as it gets. */
#define GROUND_DEPTH_STEPS 3

static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

/* How many ground tiles lie directly above: the deeper, the darker. */
static int ground_depth(const TileMap *map, int col, int row)
{
    int depth = 0;
    while (depth < GROUND_DEPTH_STEPS &&
           tilemap_get(map, col, row - depth - 1) == TILE_GROUND) {
        depth++;
    }
    return depth;
}

SpriteId tile_sprite(const TileMap *map, int col, int row)
{
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND: {
        const int look = tile_variant(col, row, GROUND_VARIANTS) * 4 +
                         (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) +
                         (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
        /* Snow settles on open-topped ground, not under more ground. */
        return (tilemap_is_snowy(map, col, row) ? SPRITE_TILE_SNOW_0
                                                : SPRITE_TILE_EARTH_0) + look;
    }
    case TILE_BRICK: {
        const bool hangs = row + 1 < map->rows && is_open(map, col, row + 1);
        return SPRITE_TILE_BRICK_0 + tile_variant(col, row, BRICK_VARIANTS) +
               (is_open(map, col, row - 1) ? BRICK_SNOWY : 0) +
               (hangs ? BRICK_ICICLES : 0);
    }
    case TILE_PRESENT:
        return SPRITE_TILE_PRESENT_0 + tile_variant(col, row, PRESENT_VARIANTS);
    case TILE_LADDER:
        /* The highest tile of a ladder has the rails end, capped with snow. */
        return tilemap_get(map, col, row - 1) != TILE_LADDER
            ? SPRITE_TILE_LADDER_TOP
            : SPRITE_TILE_LADDER_0 + tile_variant(col, row, LADDER_VARIANTS);
    default:
        return SPRITE_COUNT;    /* nothing to draw */
    }
}

/* Soil darkens, and cools toward blue, the deeper it lies under the snow. */
static void set_depth_tint(const SpriteSheet *sheet, int depth)
{
    static const Uint8 k_tint[GROUND_DEPTH_STEPS + 1][3] = {
        { 255, 255, 255 }, { 226, 222, 238 }, { 194, 192, 220 },
        { 164, 164, 202 } };
    SDL_SetTextureColorMod(sheet->atlas, k_tint[depth][0], k_tint[depth][1],
                           k_tint[depth][2]);
}

/*
 * Tiny glints that wink on snow, ice and ribbons: a few tiles at a time, each
 * on its own slow beat, as a flash of one pixel and then four.
 */
static void draw_glint(SDL_Renderer *renderer, int col, int row, int x, int y,
                       float time)
{
    const uint32_t h = hash2(col, row, 0x611u);
    if (h % 5u != 0) {
        return;
    }
    const float beat = fmodf(time * 0.45f + (float)((h >> 8) & 255u) / 255.0f,
                             1.0f);
    if (beat > 0.10f) {
        return;
    }
    const int gx = x + 2 + (int)((h >> 16) % 12u);
    const int gy = y + 2;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawPoint(renderer, gx, gy);
    if (beat < 0.055f) {
        SDL_SetRenderDrawColor(renderer, 150, 180, 255, 255);
        SDL_RenderDrawPoint(renderer, gx - 1, gy);
        SDL_RenderDrawPoint(renderer, gx + 1, gy);
        SDL_RenderDrawPoint(renderer, gx, gy - 1);
        SDL_RenderDrawPoint(renderer, gx, gy + 1);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static bool is_ladder_sprite(SpriteId id)
{
    return id >= SPRITE_TILE_LADDER_0 && id <= SPRITE_TILE_LADDER_TOP;
}

void draw_tiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Fx *fx, const TileMap *map, int origin_x,
                int view_w, float time)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            const SpriteId id = tile_sprite(map, col, row);
            if (id == SPRITE_COUNT || is_ladder_sprite(id)) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            /* A floating present hovers, and sinks under a weight. */
            const int y = row * TILE_SIZE +
                          (fx_present_floats(map, col, row)
                               ? to_pixel(fx_present_lift(fx, col, row)) : 0);
            const bool earth = id >= SPRITE_TILE_EARTH_0 &&
                               id < SPRITE_TILE_BRICK_0;
            if (earth) {
                set_depth_tint(sheet, ground_depth(map, col, row));
            }
            draw_sprite(renderer, sheet, id, x, y, false);
            if (earth) {
                set_depth_tint(sheet, 0);
            }
            if (id < SPRITE_TILE_EARTH_0 || id >= SPRITE_TILE_BRICK_0) {
                draw_glint(renderer, col, row, x, y, time);
            }
        }
    }

    /* Ladders last: they are wider than their tiles and stand against the
     * stones beside them, so a neighbouring tile must not paint over them. */
    for (int row = 0; row < map->rows; row++) {
        for (int col = first - 1; col <= last + 1; col++) {
            const SpriteId id = tile_sprite(map, col, row);
            if (is_ladder_sprite(id)) {
                draw_sprite(renderer, sheet, id,
                            origin_x + col * TILE_SIZE - LADDER_OVERHANG,
                            row * TILE_SIZE, false);
            }
        }
    }
}
