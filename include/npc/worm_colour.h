/*
 * worm_colour.[ch] - What colour a worm is (the cave's walking worms and the ones in the floor).
 *
 * Mostly the sickly green they have always been (WORM_GREEN_PERCENT), and now and then another: orange, purple, blue,
 * pink or yellow. Rolled once when the worm is made, from a seed of its own, and never changed: a worm keeps its colour
 * for its whole life, and the same cave has the same colours (so a new roll never reshuffles anything else).
 */
#ifndef BERNIE_WORM_COLOUR_H
#define BERNIE_WORM_COLOUR_H

#include <stdint.h>

typedef enum WormColour {
    WORM_GREEN,
    WORM_ORANGE,
    WORM_PURPLE,
    WORM_BLUE,
    WORM_PINK,
    WORM_YELLOW,
    WORM_COLOUR_COUNT
} WormColour;

/* The colour a worm made from `seed` is: green with WORM_GREEN_PERCENT, else one of the others, evenly. */
WormColour worm_colour_roll(uint32_t seed);

#endif /* BERNIE_WORM_COLOUR_H */
