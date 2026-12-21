/*
 * draw_tiles.[ch] - The ground, bricks, presents, ladders and their glints,
 *   shaded by depth under the snow. Only reads the map; the floating presents'
 *   hover comes from Fx.
 */
#include "render/stables_tiles.h"
#include "render/draw_tiles.h"
#include "render/fort_tiles.h"

#include "core/config.h"
#include "render/draw_util.h"
#include "render/mine_tiles.h"
#include "render/pass_tiles.h"
#include "render/wreck_tiles.h"
#include "render/sprite_cave_tiles.h"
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

/*
 * The cave's version of a tile: brown and grey rock (the floor's top where it is open above, deep rock under it
 * and in the walls of a pit), the roof's rows (its lower one hung with stalactites), and the bricks and presents
 * as they are, but with no snow or icicles on them: there is no snow in the cave.
 */
static SpriteId cave_tile_sprite(const TileMap *map, int col, int row)
{
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND: {
        const int look = tile_variant(col, row, GROUND_VARIANTS) * 4 +
                         (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) +
                         (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
        return (tilemap_is_snowy(map, col, row) ? SPRITE_CAVE_TOP_0 : SPRITE_CAVE_ROCK_0) + look;      /* (its top shows under a block or a present too: only more ground above hides it) */
    }
    case TILE_ROCK:
        return row == CAVE_ROOF_ROWS - 1
            ? SPRITE_CAVE_CEILING_0 + tile_variant(col, row, CAVE_CEILING_LOOKS)
            : SPRITE_CAVE_ROCK_0 + tile_variant(col, row, GROUND_VARIANTS) * 4;
    case TILE_BRICK:
        return SPRITE_TILE_BRICK_0 + tile_variant(col, row, BRICK_VARIANTS);
    default:
        return tile_sprite(map, col, row);
    }
}

/*
 * The lake's version of a tile: glassy ice for the floor, deep ice under it (where it is ice that is above), thin ice the same, and frozen rock (snow-capped where open above) for the bricks. Banks are the snow and earth they are in the forest.
 */
static SpriteId lake_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_ICE:
        return SPRITE_LAKE_ICE_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_GROUND:                   /* what is under the ice of a lake is deep ice (the whole floor is ice) */
        return SPRITE_LAKE_DEEP_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_THIN_ICE:                 /* the very same ice (what shows it is thin is its cracks: draw_thin_cracks.c) */
        return (tilemap_get(map, col, row - 1) == TILE_THIN_ICE ? SPRITE_LAKE_DEEP_0 : SPRITE_LAKE_ICE_0) +
               tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_BRICK: {
        const int look = tile_variant(col, row, LAKE_ROCK_LOOKS);
        return (is_open(map, col, row - 1) ? SPRITE_LAKE_ROCK_TOP_0 : SPRITE_LAKE_ROCK_0) + look;
    }
    default:
        return tile_sprite(map, col, row);
    }
}

/*
 * Arctic Falls' version of a tile: the lake's glassy ice (tinted turquoise when drawn) for the ice, deep ice under ice or ground, the same glassy ice for the ground the camp and the ledges stand on, the lake's thin
 * ice and frozen rock, and deep ice for the cave's cracked wall (draw_frost_walls.c puts the cracks and the glimmer on it).
 */
static SpriteId falls_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_ICE:
    {
        const TileType above = tilemap_get(map, col, row - 1);       /* deep under more terrain; a block or a present standing on it changes nothing (the ground is drawn the same whatever stands on it) */
        return (above == TILE_ICE || above == TILE_GROUND || above == TILE_FROST_WALL ? SPRITE_LAKE_DEEP_0 : SPRITE_LAKE_ICE_0) + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    }
    case TILE_SHELF:                                        /* the ice ledge a one-way plank is: a platform he can stand on is always drawn */
        return SPRITE_FALLS_LEDGE_0 + (tilemap_get(map, col - 1, row) != TILE_SHELF ? 0 : (tilemap_get(map, col + 1, row) != TILE_SHELF ? 2 : 1));
    case TILE_HARPOON_STEP:
        return SPRITE_COUNT;                                /* the step is the harpoon: draw_harpoon_steps.c */
    case TILE_FROST_WALL:
        return SPRITE_LAKE_DEEP_0 + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    case TILE_GROUND:                                       /* the camp's floor and the ledges are the river's ice too (a brown earth cap looked pasted on the frozen wall) */
    {
        const TileType above = tilemap_get(map, col, row - 1);
        return (above == TILE_ICE || above == TILE_GROUND || above == TILE_FROST_WALL ? SPRITE_LAKE_DEEP_0 : SPRITE_LAKE_ICE_0) + tile_variant(col, row, LAKE_ICE_LOOKS) * 4 + edges;
    }
    default:
        return lake_tile_sprite(map, col, row);             /* thin ice and rocks are the lake's */
    }
}

/*
 * The village's version of a tile: gingerbread ground under a coat of icing (dough where ground lies above it), the blocks that are its houses (a roof of icing
 * where they are open above), sugar glass for the presents, a waffle for the one-way ledge (an end, or a middle, by its neighbours), a licorice rope for the
 * ladder and the foundry's iron for the rock (its lowest row lit by the embers).
 */
static SpriteId village_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        return (tilemap_is_snowy(map, col, row) ? SPRITE_VILLAGE_GROUND_0 : SPRITE_VILLAGE_DEEP_0) +        /* icing under a block or a present too */

               tile_variant(col, row, VILLAGE_GROUND_LOOKS) * 4 + edges;
    case TILE_BRICK:
        return SPRITE_VILLAGE_BLOCK_0 + tile_variant(col, row, VILLAGE_BLOCK_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0);
    case TILE_PRESENT:
        return SPRITE_VILLAGE_GLASS_0 + tile_variant(col, row, VILLAGE_GLASS_LOOKS);
    case TILE_SHELF: {
        const bool before = tilemap_get(map, col - 1, row) == TILE_SHELF;
        const bool after = tilemap_get(map, col + 1, row) == TILE_SHELF;
        return SPRITE_VILLAGE_WAFFLE_0 + (before && !after ? 2 : (after && !before ? 0 : 1));
    }
    case TILE_LADDER:
        return SPRITE_VILLAGE_ROPE_0 + (tilemap_get(map, col, row - 1) != TILE_LADDER ? 2 : row % 2);
    case TILE_ROCK:
        return SPRITE_VILLAGE_IRON_0 + tile_variant(col, row, VILLAGE_IRON_LOOKS) +
               (tilemap_get(map, col, row + 1) == TILE_ROCK ? 0 : VILLAGE_IRON_LOOKS);
    default:
        return SPRITE_COUNT;
    }
}

/*
 * The workshop's version of a tile: planks under an iron strip (planks where ground lies above), toy-block crates (a lit lid where they are open above), gift
 * boxes for the presents, an iron grating for the one-way catwalk, a brass pipe ladder. The belts are drawn by draw_belts.c.
 */
static SpriteId workshop_tile_sprite(const TileMap *map, int col, int row)
{
    const int edges = (is_open(map, col - 1, row) ? TILE_EDGE_LEFT : 0) + (is_open(map, col + 1, row) ? TILE_EDGE_RIGHT : 0);
    switch (tilemap_get(map, col, row)) {
    case TILE_GROUND:
        return (tilemap_is_snowy(map, col, row) ? SPRITE_WORKSHOP_FLOOR_0 : SPRITE_WORKSHOP_DEEP_0) +        /* its strip under a crate or a gift too */

               tile_variant(col, row, WORKSHOP_FLOOR_LOOKS) * 4 + edges;
    case TILE_BRICK:
        return SPRITE_WORKSHOP_BLOCK_0 + tile_variant(col, row, WORKSHOP_BLOCK_LOOKS) * 2 + (is_open(map, col, row - 1) ? 1 : 0);
    case TILE_PRESENT:
        return SPRITE_WORKSHOP_GIFT_0 + tile_variant(col, row, WORKSHOP_GIFT_LOOKS);
    case TILE_SHELF: {
        const bool before = tilemap_get(map, col - 1, row) == TILE_SHELF;
        const bool after = tilemap_get(map, col + 1, row) == TILE_SHELF;
        return SPRITE_WORKSHOP_GRATE_0 + (before && !after ? 2 : (after && !before ? 0 : 1));
    }
    case TILE_LADDER:
        return SPRITE_WORKSHOP_PIPE_0 + (tilemap_get(map, col, row - 1) != TILE_LADDER ? 2 : row % 2);
    default:
        return SPRITE_COUNT;                /* a belt is drawn by draw_belts.c */
    }
}

/* One tile in CAVE_CRACK_ONE_IN has a crack in it, glowing; each breathes a faint orange light on a beat of its own. */
static void draw_crack(SDL_Renderer *renderer, const SpriteSheet *sheet, SpriteId id, int col, int row, int x, int y,
                       float time)
{
    const bool rock = id >= SPRITE_CAVE_TOP_0 && id < SPRITE_CAVE_CEILING_0;
    const uint32_t h = hash2(col, row, 0xe3b5u);
    if (!rock || h % CAVE_CRACK_ONE_IN != 0) {
        return;
    }
    const int look = (int)(h >> 8) % CAVE_CRACK_LOOKS;
    int hot_x;
    int hot_y;
    cave_crack_hot(look, &hot_x, &hot_y);
    draw_sprite(renderer, sheet, SPRITE_CAVE_CRACK_0 + look, x, y, false);
    lighting_glow(renderer, &sheet->lighting, GLOW_EMBER, x + hot_x, y + hot_y,
                  (int)(95.0f + 55.0f * sinf(time * 1.7f + (float)(h >> 16 & 63u) / 10.0f)));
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
    return (id >= SPRITE_TILE_LADDER_0 && id <= SPRITE_TILE_LADDER_TOP) ||
           (id >= SPRITE_WORKSHOP_PIPE_0 && id < SPRITE_WORKSHOP_PIPE_0 + WORKSHOP_PIPE_PIECES);      /* the workshop's pipe ladder is as wide as the forest's */
}

static bool is_rope_sprite(SpriteId id)
{
    return (id >= SPRITE_VILLAGE_ROPE_0 && id < SPRITE_VILLAGE_ROPE_0 + VILLAGE_ROPE_PIECES) ||      /* a rope is as wide as its tile: no overhang... */
           (id >= SPRITE_PASS_ICEWALL_0 && id < SPRITE_PASS_ICEWALL_0 + PASS_ICEWALL_PIECES) ||        /* ...and so is an ice wall... */
           (id >= SPRITE_WRECK_NET_0 && id < SPRITE_WRECK_NET_0 + WRECK_NET_PIECES);                    /* ...and a frozen rope net */
}

/* The pass is lit by the moon: a cool blue cast over everything but the presents (they keep their wrapping). */
static void set_moonlight(const SpriteSheet *sheet, bool on, bool earth)
{
    if (earth) {
        SDL_SetTextureColorMod(sheet->atlas, on ? 96 : 255, on ? 120 : 255, on ? 214 : 255);      /* frozen earth: the brown goes to a cold slate */
        return;
    }
    SDL_SetTextureColorMod(sheet->atlas, on ? 150 : 255, on ? 172 : 255, on ? 236 : 255);
}

SpriteId themed_tile_sprite(const TileMap *map, int col, int row, LevelTheme theme)
{
    switch (theme) {
    case LEVEL_THEME_WORKSHOP:
        return workshop_tile_sprite(map, col, row);
    case LEVEL_THEME_VILLAGE:
        return village_tile_sprite(map, col, row);
    case LEVEL_THEME_CAVE:
        return cave_tile_sprite(map, col, row);
    case LEVEL_THEME_LAKE:
        return lake_tile_sprite(map, col, row);
    case LEVEL_THEME_FALLS:
        return falls_tile_sprite(map, col, row);
    case LEVEL_THEME_PASS:
        return pass_tile_sprite(map, col, row);
    case LEVEL_THEME_WRECK:
        return wreck_tile_sprite(map, col, row);
    case LEVEL_THEME_MINE:
        return mine_tile_sprite(map, col, row);
    case LEVEL_THEME_FORT:
        return fort_tile_sprite(map, col, row);
    case LEVEL_THEME_STABLES:
        return stables_tile_sprite(map, col, row);
    default:
        return tile_sprite(map, col, row);
    }
}

void draw_tiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Fx *fx, const TileMap *map, int origin_x,
                int view_w, float time, LevelTheme theme)
{
    const bool cave = theme == LEVEL_THEME_CAVE;
    const bool lake = theme == LEVEL_THEME_LAKE;
    const bool workshop = theme == LEVEL_THEME_WORKSHOP || theme == LEVEL_THEME_WRECK || theme == LEVEL_THEME_FORT;       /* (no snow-glints on wood and iron) */
    const bool pass = theme == LEVEL_THEME_PASS;
    const bool falls = theme == LEVEL_THEME_FALLS;
    const bool mine = theme == LEVEL_THEME_MINE;
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            const SpriteId id = themed_tile_sprite(map, col, row, theme);
            if (id == SPRITE_COUNT || is_ladder_sprite(id) || is_rope_sprite(id)) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            /* A floating present hovers, and sinks under a weight. */
            const int y = row * TILE_SIZE +
                          (fx_present_floats(map, col, row)
                               ? to_pixel(fx_present_lift(fx, col, row)) : 0);
            const bool earth = id >= SPRITE_TILE_EARTH_0 &&
                               id < SPRITE_TILE_BRICK_0;
            const bool moonlit = pass && !(id >= SPRITE_TILE_PRESENT_0 && id < SPRITE_TILE_PRESENT_0 + PRESENT_VARIANTS);
            if (earth) {
                set_depth_tint(sheet, ground_depth(map, col, row));
            }
            if (moonlit) {
                set_moonlight(sheet, true, earth);
            }
            const bool teal = falls && id >= SPRITE_LAKE_ICE_0 && id < SPRITE_LAKE_ROCK_0 + LAKE_ROCK_LOOKS;       /* the lake's blue ice, gone glacial turquoise */
            if (teal) {
                SDL_SetTextureColorMod(sheet->atlas, 176, 255, 226);
            }
            const bool brick = cave && id >= SPRITE_TILE_BRICK_0 && id < SPRITE_TILE_PRESENT_0;
            if (brick) {
                SDL_SetTextureColorMod(sheet->atlas, 238, 176, 124);      /* the ice-blue bricks are stone here: brown */
            }
            const bool rock = mine && id >= SPRITE_CAVE_TOP_0 && id < SPRITE_CAVE_CRACK_0;      /* the mine's rock is the cave's, gone cool and grey in the dark */
            const bool block = mine && id >= SPRITE_TILE_BRICK_0 && id < SPRITE_TILE_PRESENT_0;
            if (rock) {
                SDL_SetTextureColorMod(sheet->atlas, 150, 162, 184);
            } else if (block) {
                SDL_SetTextureColorMod(sheet->atlas, 176, 184, 204);
            }
            draw_sprite(renderer, sheet, id, x, y, false);
            if (earth || moonlit) {
                set_depth_tint(sheet, 0);
            }
            if (brick || rock || block || teal) {
                SDL_SetTextureColorMod(sheet->atlas, 255, 255, 255);
            }
            if (mine) {
                continue;                                   /* (no cracks of lava, no glints of snow: the gold of the mine is drawn over the dark, draw_mine_glints.c) */
            }
            if (cave) {
                draw_crack(renderer, sheet, id, col, row, x, y, time);
            } else if (!workshop &&                     /* (no snow-glints on wood and iron) */
                       ((lake || falls) ? id >= SPRITE_LAKE_ICE_0 && id < SPRITE_LAKE_DEEP_0
                             : id < SPRITE_TILE_EARTH_0 || id >= SPRITE_TILE_BRICK_0)) {
                draw_glint(renderer, col, row, x, y, time);
            }
        }
    }

    /* Ladders last: they are wider than their tiles and stand against the
     * stones beside them, so a neighbouring tile must not paint over them. */
    for (int row = 0; row < map->rows; row++) {
        for (int col = first - 1; col <= last + 1; col++) {
            const SpriteId id = themed_tile_sprite(map, col, row, theme == LEVEL_THEME_CAVE || theme == LEVEL_THEME_LAKE || theme == LEVEL_THEME_FALLS ? LEVEL_THEME_FOREST : theme);
            if (is_ladder_sprite(id) || is_rope_sprite(id)) {
                if (pass) {
                    set_moonlight(sheet, true, false);
                }
                draw_sprite(renderer, sheet, id,
                            origin_x + col * TILE_SIZE - (is_rope_sprite(id) ? 0 : LADDER_OVERHANG),
                            row * TILE_SIZE, false);
                if (pass) {
                    set_moonlight(sheet, false, false);
                }
            }
        }
    }
}
