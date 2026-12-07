/*
 * sprite_shadow.[ch] - The flat dark blob shadows, in three sizes.
 */
#include "render/sprite_shadow.h"

/* ---- Shadows: a flat dark blob, in three sizes (alpha set when drawn) --- */
BITMAP(k_shadow_0,
       "..zzzzzzzzzzzz..",
       ".zzzzzzzzzzzzzz.",
       "..zzzzzzzzzzzz..");

BITMAP(k_shadow_1,
       "..zzzzzzzz..",
       ".zzzzzzzzzz.",
       "..zzzzzzzz..");

BITMAP(k_shadow_2,
       ".zzzzzz.",
       "..zzzz..");

void shadow_sprites_define(SpriteDef *defs)
{
    defs[SPRITE_SHADOW_0] = (SpriteDef)SINGLE(k_shadow_0, 16, 3);
    defs[SPRITE_SHADOW_0 + 1] = (SpriteDef)SINGLE(k_shadow_1, 12, 3);
    defs[SPRITE_SHADOW_0 + 2] = (SpriteDef)SINGLE(k_shadow_2, 8, 2);
}
