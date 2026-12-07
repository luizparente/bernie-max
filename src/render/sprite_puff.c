/*
 * sprite_puff.[ch] - The round puffs of snow dust.
 */
#include "render/sprite_puff.h"

#include "render/paint.h"

/* A ball of snow dust: lit from the upper right, with a feathered edge. */
static void paint_puff(SDL_Surface *s, int tx, int ty, int arg)
{
    const int radius = arg + 1;
    const float centre = (float)radius;
    const float limit = (float)radius + 0.5f;

    for (int y = 0; y <= radius * 2; y++) {
        for (int x = 0; x <= radius * 2; x++) {
            const float dx = (float)x - centre;
            const float dy = (float)y - centre;
            const float dist = sqrtf(dx * dx + dy * dy);
            if (dist > limit) {
                continue;
            }
            if (dist > limit - 1.0f && ((x + y) & 1) != 0 && radius > 1) {
                continue;                       /* feathered rim */
            }
            const bool shaded = (dy - dx) > (float)radius * 0.6f;
            paint_put(s, tx + x, ty + y, shaded ? 0xb4c8ec : 0xf2f8ff, 255);
        }
    }
}

void puff_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < PUFF_SIZES; i++) {
        sprite_define(defs, SPRITE_PUFF_0 + i, 2 * (i + 1) + 1, 2 * (i + 1) + 1,
                      paint_puff, i);
    }
}
