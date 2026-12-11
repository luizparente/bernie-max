/*
 * shape_tone.[ch] - The one light of the creatures painted from shapes (see shape_tone.h).
 */
#include "render/shape_tone.h"

#include "render/paint.h"

uint32_t rgb_lift(uint32_t rgb)
{
    return rgb_mix(rgb, 0xfff0c0, 64);
}

uint32_t rgb_dim(uint32_t rgb)
{
    return rgb_mix(rgb, 0x1a1238, 80);
}

uint32_t tone(uint32_t base, float u)
{
    if (u < -0.62f) {
        return rgb_mix(base, 0xfff0c0, 120);
    }
    if (u < -0.2f) {
        return rgb_lift(base);
    }
    if (u < 0.34f) {
        return base;
    }
    return u < 0.7f ? rgb_dim(base) : rgb_mix(base, 0x1a1238, 140);
}
