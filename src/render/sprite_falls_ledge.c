/*
 * sprite_falls_ledge.c - Arctic Falls' ice ledge (see sprite_falls_ledge.h).
 */
#include "render/sprite_falls_ledge.h"

#include "core/config.h"
#include "render/paint.h"

#define SNOW       0xf2fdff     /* the cap: the light is from the upper right */
#define SNOW_SHADE 0xc4e8f2
#define ICE_RIM    0xa4f0f4
#define ICE_LIT    0x62d4dc
#define ICE        0x39aac4
#define ICE_DEEP   0x2282a6
#define ICE_DARK   0x17587c
#define INK        0x0f3350
#define GLINT      0xffffff

/* A deterministic length (2..5) for the icicle under column `px` of piece `piece`. */
static int icicle_length(int px, int piece)
{
    static const int k_lengths[TILE_SIZE] = { 3, 0, 2, 5, 0, 3, 0, 4, 2, 0, 5, 0, 3, 2, 0, 4 };
    return k_lengths[(px + piece * 7) % TILE_SIZE];
}

static void paint_ledge(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const bool left_end = piece == 0 && px == 0;
        const bool right_end = piece == 2 && px == TILE_SIZE - 1;
        const int cap = (left_end || right_end) ? 1 : 2;                 /* the cap rounds off at the ends */
        for (int k = 0; k < 8; k++) {
            if ((left_end || right_end) && (k == 0 || k == 7)) {
                continue;                                               /* rounded corners */
            }
            uint32_t rgb;
            if (k < cap) {
                rgb = k == 0 ? SNOW : SNOW_SHADE;
            } else if (k == cap) {
                rgb = ICE_RIM;
            } else if (k < 5) {
                rgb = ICE_LIT;
            } else if (k < 7) {
                rgb = ICE;
            } else {
                rgb = ICE_DEEP;
            }
            if (k >= cap && ((px * 3 + piece * 5 + k * 2) % 11 == 0)) {
                rgb = ICE_RIM;                                          /* a scratch in the glaze */
            }
            paint_put(s, tx + px, ty + k, rgb, 255);
        }
        if (!left_end && !right_end) {
            const int len = icicle_length(px, piece);
            for (int k = 0; k < len; k++) {
                paint_put(s, tx + px, ty + 8 + k, k == len - 1 ? ICE_DARK : (k == 0 ? ICE_DEEP : ICE), 255);
            }
        }
    }
    paint_put(s, tx + 5 + piece, ty + 3, GLINT, 255);                    /* a glint in the slab */
    for (int k = 0; k < 6; k++) {                                       /* the ink under it, a hard line against the water behind */
        paint_put(s, tx + 1 + 2 * k + (piece & 1), ty + 7, INK, 255);
    }
}

void falls_ledge_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < FALLS_LEDGE_PIECES; i++) {
        sprite_define(defs, SPRITE_FALLS_LEDGE_0 + i, TILE_SIZE, TILE_SIZE, paint_ledge, i);
    }
}
