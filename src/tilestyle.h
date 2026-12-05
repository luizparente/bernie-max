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

#include "rng.h"

enum {
    GROUND_VARIANTS = 4,
    BRICK_VARIANTS = 2,
    PRESENT_VARIANTS = 3        /* red, green and blue wrapping */
};

/* One of `count` looks for the tile at (col, row): fixed for that cell. */
static inline int tile_variant(int col, int row, int count)
{
    const uint32_t mixed = (uint32_t)col * 7919u + (uint32_t)row * 104729u +
                           0x5eedu;
    return (int)(rng_hash(mixed) % (uint32_t)count);
}

#endif /* BERNIE_TILESTYLE_H */
