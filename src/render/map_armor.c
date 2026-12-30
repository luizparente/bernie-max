/*
 * map_armor.[ch] - The knight armor at the size of the map's little Bernie (see map_armor.h).
 */
#include "render/map_armor.h"

#include "render/paint.h"

enum { NECK = 6 };              /* the first row under his head */

/* What each colour of his turns into, by its glyph in the palette (sprite_art.c). */
static const struct { char own, steel; } k_steel[] = { { 'N', 'a' }, { 'n', 'C' }, { 'T', 'X' }, { 'B', 'C' }, { 'S', 'A' } };

void mini_armor_paint(SDL_Surface *surface, int x, int y, MiniFrame frame)
{
    for (int i = 0; i < MINI_W * MINI_H; i++) {
        const int col = i % MINI_W, row = i / MINI_W;
        const bool face = row < NECK && !(frame == MINI_CHEER && (col < 2 || col >= MINI_W - 2));     /* (cheering, his hands are up beside it) */
        uint32_t rgb = 0;
        int alpha = 0;
        if (face || !paint_get(surface, x + col, y + row, &rgb, &alpha) || alpha == 0) {
            continue;
        }
        for (size_t k = 0; k < sizeof k_steel / sizeof k_steel[0]; k++) {
            uint32_t own = 0, steel = 0;
            if (palette_lookup(k_steel[k].own, &own) && palette_lookup(k_steel[k].steel, &steel) && own == rgb) {
                paint_put(surface, x + col, y + row, steel, 255);
            }
        }
    }
}
