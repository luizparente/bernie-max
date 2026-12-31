/*
 * sprite_art.[ch] - What every painter and hand-drawn sprite builds on: the
 *   palette (one colour per art glyph), the ASCII bitmaps, and the definition of
 *   a sprite as a stack of bitmaps or a paint function.
 */
#include "render/sprite_art.h"

typedef struct PaletteEntry {
    char key;
    uint32_t rgb;
} PaletteEntry;

static const PaletteEntry k_palette[] = {
    { 'K', 0x1b1018 },  /* outline */
    { 'H', 0x8a5a2b },  /* hair, brown */
    { 'h', 0x58341a },  /* hair shadow */
    { 'S', 0xffe9dc },  /* skin, white */
    { 's', 0xe9b8a2 },  /* skin shade */
    { 'E', 0x3e210d },  /* eyes, dark brown */
    { 'W', 0xffffff },  /* white */
    { 'M', 0xc65f58 },  /* mouth */
    { 'R', 0xe0352b },  /* red (presents, flag) */
    { 'r', 0x9c1f27 },  /* red shade */
    { 'N', 0x2e8b40 },  /* Bernie's shirt, green */
    { 'n', 0x1d5e2f },  /* shirt shade */
    { 'L', 0x45434d },  /* Bernie's belt, dark grey */
    { 'T', 0xc8b27c },  /* Bernie's pants, khaki */
    { 't', 0x9c8856 },  /* pants shade */
    { 'Y', 0xffd23f },  /* yellow (ribbons, goal star) */
    { 'y', 0xc8922a },  /* yellow shade */
    { 'B', 0x38343f },  /* shoes, black (lifted a little off the outline) */
    { 'b', 0x1f1b25 },  /* shoe soles */

    { 'w', 0xf1f6ff },  /* snow */
    { 'c', 0xb4cdee },  /* snow shade */
    { 'd', 0x7b5036 },  /* dirt */
    { 'D', 0x57361f },  /* dirt dark */
    { 'e', 0x97683f },  /* dirt light */
    { 'i', 0xa9c4e6 },  /* ice brick light */
    { 'I', 0x7fa0cc },  /* ice brick */
    { 'J', 0x4a6592 },  /* ice brick mortar */
    { 'G', 0x2f9a4a },  /* ribbon / holly green */
    { 'z', 0x0c1233 },  /* cast shadows */

    { 'j', 0xc48a4a },  /* hair highlight */
    { 'p', 0xf4a79c },  /* blush */
    { 'o', 0x7a2a3a },  /* inside of an open mouth */
    { 'm', 0x4db562 },  /* shirt highlight */
    { 'q', 0x389a4c },  /* a stitch in the knit: a touch lighter than the shirt */
    { 'U', 0xb39f6c },  /* the far leg's khaki, a touch darker */
    { 'F', 0x2f2b38 },  /* the far boot */
    { 'f', 0x1a1720 },  /* the far sole */
    { 'u', 0x5d5870 },  /* a glint on a boot */

    { 'P', 0xf06ea0 },  /* Claire's dress, pink */
    { 'Q', 0xffa6c8 },  /* ...its light (collar, a highlight) */
    { 'O', 0xc2487c },  /* ...its shade (the hem, a sash) */
    { 'g', 0x8a1822 },  /* Claire's shoe soles: a deep red (her shoes are red everywhere, never black) */
    { 'A', 0xf2f6ff },
    { 'a', 0xbcc8de },
    { 'C', 0x7986a8 },
    { 'X', 0x48527a },
    { 'x', 0x3a4260 },
    { 'v', 0xff7a68 },  /* ...a glint on a shoe */

    { '1', 0x97491f },  /* Barney's ears, brown */
    { '2', 0x6c2f16 },  /* ...their shade */
    { '3', 0xcf7f33 },  /* his mask, saddle and tail, tan */
    { '4', 0xeaa554 },  /* ...their light */
    { '5', 0xcfcfe2 },  /* the shade of his white coat */
    { '7', 0xf4748c },  /* his tongue */
    { '8', 0xf6f7ff },  /* the near legs (their own glyphs, so a step can swap them with the far ones) */
    { '9', 0xcfcfe3 },  /* ...their shade */
    { '0', 0xaeacc8 },  /* the far legs */
    { '6', 0x8d8aac },  /* ...their shade */
};

bool palette_lookup(char key, uint32_t *rgb)
{
    for (size_t i = 0; i < sizeof k_palette / sizeof k_palette[0]; i++) {
        if (k_palette[i].key == key) {
            *rgb = k_palette[i].rgb;
            return true;
        }
    }
    return false;
}

void sprite_define(SpriteDef *defs, SpriteId id, int w, int h, PaintFn paint,
                   int arg)
{
    defs[id] = (SpriteDef){ w, h, 0, { { NULL, 0, 0, false } }, paint, arg };
}
