/*
 * tilestyle.h - Which of several looks a tile takes.
 *
 * Purely cosmetic and free of SDL, so the effects (which colour a shattered
 * present's pieces are) and the renderer (which colour it was drawn in) can
 * agree without either knowing about the other.
 */
#ifndef BERNIE_TILESTYLE_H
#define BERNIE_TILESTYLE_H

#include <stdint.h>

#include "core/rng.h"

enum {
    GROUND_VARIANTS = 4,
    BRICK_VARIANTS = 2,
    PRESENT_VARIANTS = 3,       /* red, green and blue wrapping */
    LADDER_VARIANTS = 3,        /* snow on the rungs, in three patterns */
    LADDER_SPRITE_W = 20,       /* a ladder is drawn wider than its 16 px tile... */
    LADDER_OVERHANG = 2,        /* ...by this much on each side */
    LADDER_RUNG_GAP = 8,        /* rows from one rung to the next (two to a tile) */
    LADDER_RUNG_ROW = 5         /* ...the row of a tile where the first rung starts */
};

/* The colour of present variant `variant`'s box: what its glow and smoke take. */
static inline uint32_t present_box_rgb(int variant)
{
    static const uint32_t k_box[PRESENT_VARIANTS] = { 0xe0352b, 0x2f9a4a,
                                                      0x4a7de0 };
    return k_box[variant];
}

/* One of `count` looks for the tile at (col, row): fixed for that cell. */
static inline int tile_variant(int col, int row, int count)
{
    const uint32_t mixed = (uint32_t)col * 7919u + (uint32_t)row * 104729u +
                           0x5eedu;
    return (int)(rng_hash(mixed) % (uint32_t)count);
}

#endif /* BERNIE_TILESTYLE_H */
