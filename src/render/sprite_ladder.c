/*
 * sprite_ladder.[ch] - The ladder tiles.
 */
#include "render/sprite_ladder.h"

#include "core/config.h"
#include "render/paint.h"

/* ---- Ladders -------------------------------------------------------------- */
/*
 * A wooden ladder. Its tile is 16 px but the ladder is LADDER_SPRITE_W wide,
 * wider than the tile by LADDER_OVERHANG each side (it is drawn that far out;
 * the rails stand beside what is next to it, and Bernie's hands fit on them):
 * two rails with a light edge, a shaded side and a dark outline, and rungs every
 * LADDER_RUNG_GAP rows (two to a tile), so the rungs line up from one tile to the
 * next. The look
 * (0..LADDER_VARIANTS-1) puts snow on a different third of the rungs and rails;
 * the top tile (arg LADDER_VARIANTS) has the rails end three rows down, capped
 * with snow.
 */
static void paint_ladder(SDL_Surface *s, int tx, int ty, int arg)
{
    static const uint32_t k_out = 0x2e1c17, k_lit = 0xc08a45, k_mid = 0x8a5a2b,
                          k_dark = 0x5f3b21, k_rung_lit = 0xd9a45a,
                          k_rung = 0x9a6a37, k_rung_dark = 0x6b4426,
                          k_snow = 0xf4f9ff, k_snow_shade = 0xb4cdee;
    static const int k_rails[2] = { 0, LADDER_SPRITE_W - 4 };
    const bool top = arg == LADDER_VARIANTS;
    const int look = top ? 0 : arg;
    const int first = top ? 3 : 0;

    for (int r = 0; r < 2; r++) {
        const int x0 = k_rails[r];
        for (int y = first; y < TILE_SIZE; y++) {
            const bool grain = hash2(x0, y + 5 * look, 0x1add3u) % 6u == 0u;
            paint_put(s, tx + x0, ty + y, k_out, 255);
            paint_put(s, tx + x0 + 1, ty + y, grain ? k_mid : k_lit, 255);
            paint_put(s, tx + x0 + 2, ty + y, grain ? k_dark : k_mid, 255);
            paint_put(s, tx + x0 + 3, ty + y, k_out, 255);
        }
        if (top) {                              /* the rail tips, rounded, in snow */
            paint_put(s, tx + x0, ty + first, 0, 0);
            paint_put(s, tx + x0 + 3, ty + first, 0, 0);
            paint_put(s, tx + x0 + 1, ty + first - 1, k_out, 255);
            paint_put(s, tx + x0 + 2, ty + first - 1, k_out, 255);
            paint_put(s, tx + x0 + 1, ty + first, k_snow, 255);
            paint_put(s, tx + x0 + 2, ty + first, k_snow_shade, 255);
            paint_put(s, tx + x0 + 1, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0 + 2, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0, ty + first + 1, k_snow, 255);
            paint_put(s, tx + x0 + 3, ty + first + 1, k_snow_shade, 255);
        }
    }
    const int inner_first = k_rails[0] + 4;
    const int inner_last = k_rails[1] - 1;
    for (int y = first + (top ? 1 : 0); y < TILE_SIZE; y++) {
        /* A rung is three rows: lit, body, shaded underside. */
        const int in_rung = y % LADDER_RUNG_GAP - LADDER_RUNG_ROW;
        if (in_rung == 0 || in_rung == 1) {
            for (int x = inner_first; x <= inner_last; x++) {
                paint_put(s, tx + x, ty + y, in_rung == 0 ? k_rung_lit : k_rung, 255);
                if (in_rung == 1 && y + 1 < TILE_SIZE) {
                    paint_put(s, tx + x, ty + y + 1, k_rung_dark, 255);
                }
            }
        }
    }
    /* Snow settled on some of the rungs, and a little on the rails. */
    for (int rung = 0; rung < TILE_SIZE / LADDER_RUNG_GAP; rung++) {
        const int y = rung * LADDER_RUNG_GAP + LADDER_RUNG_ROW - 1;   /* above this rung */
        const uint32_t h = hash2(look, rung + (top ? 9 : 0), 0x5a0eu);
        if (y >= first + (top ? 2 : 0) && h % 3u == (uint32_t)look % 3u) {
            const int x = inner_first + 1 + (int)((h >> 4) % 6u);
            paint_put(s, tx + x, ty + y, k_snow, 255);
            paint_put(s, tx + x + 1, ty + y, k_snow, 255);
            paint_put(s, tx + x + 2, ty + y, k_snow_shade, 255);
        }
        if (y >= first + 2 && (h >> 9) % 4u == 0u) {
            paint_put(s, tx + k_rails[(h >> 12) & 1u] + 1, ty + y + 2, k_snow, 255);
        }
    }
}

void ladder_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i <= LADDER_VARIANTS; i++) {
        sprite_define(defs, SPRITE_TILE_LADDER_0 + i, LADDER_SPRITE_W, TILE_SIZE,
                      paint_ladder, i);
    }
}
