/*
 * sprite_pass_tiles.[ch] - Blizzard Pass's ice wall and dead-tree branch (see sprite_pass_tiles.h).
 */
#include "render/sprite_pass_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define ICE_RIM    0xf4fbff     /* the lit edge: the light is from the upper right */
#define ICE_HI     0xcfe6fb
#define ICE_LIGHT  0x9dc4ec
#define ICE_MID    0x6e9ad6
#define ICE_DEEP   0x4a6fb4
#define ICE_DARK   0x34508f
#define ICE_INK    0x1b2b5a
#define SNOW       0xf6faff
#define SNOW_SHADE 0xb9cdee
#define BARK_LIT   0x8a7a96
#define BARK       0x5d4f6b
#define BARK_DARK  0x3a2f4a
#define BARK_INK   0x1c1630
#define BONE       0xe9e4d2

/* The ice wall: a slab filling the tile, banded light to deep from its lit right edge across, with a long crack or two and a hold dented in every eight rows. piece 0, 1: a stretch; 2: its top, under a cap of snow. */
static void paint_icewall(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int level = dither_banded((float)(TILE_SIZE - 1 - px) / 15.0f * 3.4f + 0.3f, px, py + piece * 5, 0.5f);
            static const uint32_t k_band[] = { ICE_HI, ICE_LIGHT, ICE_MID, ICE_DEEP, ICE_DARK };
            paint_put(s, tx + px, ty + py, k_band[level < 0 ? 0 : (level > 4 ? 4 : level)], 255);
        }
    }
    const int crack = 3 + piece * 3;                              /* a crack that runs down the face, breaking sideways now and then */
    for (int py = 0; py < TILE_SIZE; py++) {
        const int px = crack + (py / 5) % 2 + (py > 9 ? 1 : 0);
        paint_put(s, tx + px, ty + py, ICE_DARK, 255);
        paint_put(s, tx + px + 1, ty + py, ICE_HI, 255);
    }
    for (int hold = 0; hold < 2; hold++) {                        /* the holds: a dent with a lit lip */
        const int py = 4 + hold * 8;
        for (int px = 5; px < 11; px++) {
            paint_put(s, tx + px, ty + py, ICE_INK, 255);
            paint_put(s, tx + px, ty + py + 1, ICE_DEEP, 255);
            paint_put(s, tx + px, ty + py - 1, px > 7 ? ICE_RIM : ICE_HI, 255);
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        paint_put(s, tx, ty + py, ICE_INK, 255);                  /* the outline: dark on the shaded side, a rim of light on the lit one */
        paint_put(s, tx + TILE_SIZE - 1, ty + py, ICE_RIM, 255);
    }
    paint_put(s, tx + 11, ty + 2 + piece * 4, 0xffffff, 255);     /* a glint */
    if (piece == 2) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int depth = 3 + (int)(hash2(px, 5, 0x1ce1u) % 3u);
            for (int py = 0; py < depth; py++) {
                paint_put(s, tx + px, ty + py, py == depth - 1 ? SNOW_SHADE : (py == 0 ? 0xffffff : SNOW), 255);
            }
        }
    }
}

/* The branch: its top is the platform. piece 0: the left end tapers to a twig; 1: a stretch; 2: the right end, where it breaks off. A cap of snow rides on top; pale twigs and a bone or two hang below. */
static void paint_branch(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const int taper_l = piece == 0 ? (px < 5 ? 5 - px : 0) : 0;                  /* the thin ends */
        const int taper_r = piece == 2 ? (px > 10 ? px - 10 : 0) : 0;
        const int thick = 5 - taper_l / 2 - taper_r / 2 + (hash2(px, piece, 0xb4a0u) % 5u == 0 ? 1 : 0);
        for (int k = 0; k < thick; k++) {
            const int py = 3 + k + (taper_l + taper_r) / 3;
            paint_put(s, tx + px, ty + py, k == 0 ? BARK_LIT : (k >= thick - 1 ? BARK_DARK : BARK), 255);
            if (k == thick - 1 || k == 0) {
                paint_put(s, tx + px, ty + py + (k == 0 ? -1 : 1), BARK_INK, 255);
            }
        }
        const int cap = 3 - (taper_l + taper_r) / 3 - (hash2(px, piece, 0x5a0eu) % 4u == 0 ? 1 : 0);
        for (int k = 0; k < cap; k++) {
            paint_put(s, tx + px, ty + 2 - k + (taper_l + taper_r) / 3, k == cap - 1 ? SNOW : (k == 0 ? SNOW_SHADE : SNOW), 255);
        }
    }
    const int twig = 3 + piece * 4;                                                  /* a twig hanging under it, with its own bit of snow */
    for (int k = 0; k < 4; k++) {
        paint_put(s, tx + twig + k / 2, ty + 8 + k, BARK, 255);
    }
    paint_put(s, tx + twig + 2, ty + 12, SNOW, 255);
    if (piece == 1) {
        paint_put(s, tx + 11, ty + 9, BONE, 255);                                    /* a bone caught in the bough */
        paint_put(s, tx + 12, ty + 10, BONE, 255);
        paint_put(s, tx + 11, ty + 10, 0xb6b09c, 255);
    }
}

void pass_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < PASS_ICEWALL_PIECES; i++) {
        sprite_define(defs, SPRITE_PASS_ICEWALL_0 + i, TILE_SIZE, TILE_SIZE, paint_icewall, i);
    }
    for (int i = 0; i < PASS_BRANCH_PIECES; i++) {
        sprite_define(defs, SPRITE_PASS_BRANCH_0 + i, TILE_SIZE, TILE_SIZE, paint_branch, i);
    }
}
