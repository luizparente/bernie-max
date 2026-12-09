/*
 * worm_colour.[ch] - What colour a worm is.
 */
#include "npc/worm_colour.h"

#include "core/rng.h"
#include "core/tuning.h"

WormColour worm_colour_roll(uint32_t seed)
{
    const uint32_t roll = rng_hash(seed ^ 0x5C0102A1u);
    if ((int)(roll % 100u) < WORM_GREEN_PERCENT) {
        return WORM_GREEN;
    }
    return (WormColour)(1 + (int)((roll >> 8) % (uint32_t)(WORM_COLOUR_COUNT - 1)));
}
