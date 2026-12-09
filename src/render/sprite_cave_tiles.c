/*
 * sprite_cave_tiles.[ch] - The cave's rock: the floor's top, the deep rock under and beside it, and the roof
 *   with its stalactites.
 */
#include "render/sprite_cave_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define ROCK_BASE   0x54453d
#define ROCK_LIGHT  0x6a5648
#define ROCK_MID    0x4b3d37
#define ROCK_DARK   0x3a2f2e
#define ROCK_GREY   0x5f5a58
#define ROCK_GREY_LIT 0x77716d
#define ROCK_DEEP   0x261e20
#define FLOOR_LIT   0x927a66
#define FLOOR_MID   0x735e4e
#define CRACK_DARK  0x1c1412
#define CRACK_GLOW  0xc4421a
#define CRACK_HOT   0xff9a2e
#define TIP_GLOW    0x8a3a1a

/* Where each crack's hot spot is, in the tile's pixels (the cracks are painted by paint_crack, from the row below down). */
static const int k_hot_x[CAVE_CRACK_LOOKS] = { 6, 10, 4 };
static const int k_hot_y[CAVE_CRACK_LOOKS] = { 9, 8, 10 };

void cave_crack_hot(int look, int *x, int *y)
{
    const int i = look < 0 ? 0 : (look >= CAVE_CRACK_LOOKS ? CAVE_CRACK_LOOKS - 1 : look);
    *x = k_hot_x[i];
    *y = k_hot_y[i];
}

static int hash_range(uint32_t hash, int low, int high)
{
    return low + (int)(hash % (uint32_t)(high - low + 1));
}

static void paint_rock_pixel(SDL_Surface *s, int tx, int ty, int px, int py, int variant)
{
    const uint32_t salt = (uint32_t)variant * 811u + 3u;
    /* Clumps of 2 x 2: chunky rock, not noise. */
    const uint32_t n = hash2(px / 2, py / 2, salt) >> 8;
    uint32_t rgb = ROCK_BASE;
    switch (n % 12u) {
    case 0: case 1: rgb = ROCK_DARK; break;
    case 2: case 3: rgb = ROCK_MID; break;
    case 4: rgb = ROCK_LIGHT; break;
    case 5: rgb = ROCK_GREY; break;
    case 6: rgb = (px & 1) ? ROCK_GREY_LIT : ROCK_GREY; break;
    default: break;
    }
    paint_put(s, tx + px, ty + py, rgb, 255);
}

/*
 * A crack that glows, to lay over the rock of any tile: a dark jagged line a few pixels long with lava-orange
 * in every other step and a hot spark at its heart. Three shapes, set apart so that two cracks never look alike.
 */
static void paint_crack(SDL_Surface *s, int tx, int ty, int look)
{
    static const int k_dx[CAVE_CRACK_LOOKS][7] = { { 0, 1, 1, 0, -1, -1, 0 }, { 0, -1, 0, -1, 0, 1, 1 },
                                                   { 1, 0, 1, 1, 0, -1, 0 } };
    int hot_x;
    int hot_y;
    cave_crack_hot(look, &hot_x, &hot_y);
    int cx = hot_x - 1;
    int cy = hot_y - 3;
    for (int i = 0; i < 7; i++) {
        cx += k_dx[look][i];
        cy += 1;
        paint_put(s, tx + cx, ty + cy, i % 2 == 0 ? CRACK_GLOW : CRACK_DARK, 255);
        paint_put(s, tx + cx + 1, ty + cy, CRACK_DARK, 255);
    }
    paint_put(s, tx + hot_x, ty + hot_y, CRACK_HOT, 255);
}

static void paint_walls(SDL_Surface *s, int tx, int ty, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, ROCK_DEEP, 255);
            paint_put(s, tx + 1, ty + py, ROCK_DARK, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, ROCK_GREY_LIT, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, ROCK_LIGHT, 255);
        }
    }
}

/* Deep rock: under the floor and in the walls of a pit. arg = look * 4 + edge flags. */
static void paint_rock(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_rock_pixel(s, tx, ty, px, py, variant);
        }
    }
    const uint32_t h = hash2(variant, 17, 0xca7eu);       /* a hairline fracture, dark only */
    const int x = hash_range(h, 3, 11);
    for (int i = 0; i < 5; i++) {
        paint_put(s, tx + x + (i % 2), ty + 4 + i * 2, ROCK_DEEP, 255);
        paint_put(s, tx + x + (i % 2), ty + 5 + i * 2, ROCK_DEEP, 255);
    }
    paint_walls(s, tx, ty, arg % 4);
}

/* The floor: a lit top edge over a shaded face, with pebbles; the corner is rounded where the floor ends. */
static void paint_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    const int edges = arg % 4;
    paint_rock(s, tx, ty, arg);
    for (int px = 0; px < TILE_SIZE; px++) {
        const int wobble = (int)(hash2(px, variant, 0xf100u) % 3u) == 0 ? 1 : 0;
        paint_put(s, tx + px, ty, FLOOR_LIT, 255);
        paint_put(s, tx + px, ty + 1, FLOOR_MID, 255);
        paint_put(s, tx + px, ty + 2, wobble ? FLOOR_MID : ROCK_MID, 255);
        paint_put(s, tx + px, ty + 3, ROCK_DARK, 255);
    }
    for (int i = 0; i < 2; i++) {                 /* pebbles on the floor */
        const uint32_t h = hash2(variant, i, 0x9eb1u);
        const int x = hash_range(h, 2, 12);
        paint_rect(s, tx + x, ty + 4 + i * 4, 3, 1, ROCK_GREY_LIT, 255);
        paint_rect(s, tx + x, ty + 5 + i * 4, 3, 1, ROCK_DARK, 255);
    }
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/*
 * The roof's lower row: rock whose underside is jagged, with stalactites hanging to the very bottom of the
 * tile. arg = look. Their tips catch the glow of the lava below.
 */
static void paint_ceiling(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const int ragged = 11 + (int)(hash2(px, arg, 0xce11u) % 3u);
        for (int py = 0; py < ragged; py++) {
            paint_rock_pixel(s, tx, ty, px, py, arg + 7);
        }
    }
    /* Three stalactites at places of its own, each a spike of 7 .. 4 px wide at the root. */
    for (int i = 0; i < 3; i++) {
        const uint32_t h = hash2(arg, i, 0x57a1u);
        const int centre = 2 + i * 5 + hash_range(h, 0, 2);
        const int length = hash_range(h >> 8, 14, 16);
        for (int py = 8; py < length; py++) {
            const int half = (length - py) * 3 / (length - 6);       /* 2 .. 0 on each side: a tapering spike */
            for (int px = centre - half; px <= centre + half; px++) {
                uint32_t rgb = px < centre ? ROCK_LIGHT : (px > centre ? ROCK_DARK : ROCK_BASE);
                if (py >= length - 3) {
                    rgb = rgb_mix(rgb, TIP_GLOW, 70);            /* the lava's glow on the tips */
                }
                paint_put(s, tx + px, ty + py, rgb, 255);
            }
        }
    }
    /* A dark shadow line where the roof is thickest. */
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty, ROCK_DEEP, 255);
    }
}

static void paint_crack_sprite(SDL_Surface *s, int tx, int ty, int look)
{
    paint_crack(s, tx, ty, look);
}

void cave_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < GROUND_VARIANTS * 4; i++) {
        sprite_define(defs, SPRITE_CAVE_TOP_0 + i, TILE_SIZE, TILE_SIZE, paint_top, i);
        sprite_define(defs, SPRITE_CAVE_ROCK_0 + i, TILE_SIZE, TILE_SIZE, paint_rock, i);
    }
    for (int i = 0; i < CAVE_CEILING_LOOKS; i++) {
        sprite_define(defs, SPRITE_CAVE_CEILING_0 + i, TILE_SIZE, TILE_SIZE, paint_ceiling, i);
    }
    for (int i = 0; i < CAVE_CRACK_LOOKS; i++) {
        sprite_define(defs, SPRITE_CAVE_CRACK_0 + i, TILE_SIZE, TILE_SIZE, paint_crack_sprite, i);
    }
}
