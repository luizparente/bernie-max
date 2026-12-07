/*
 * draw_present_glows.[ch] - The faint coloured glow under floating presents (a
 *   hint, not a lamp).
 */
#include "render/draw_present_glows.h"

#include "core/config.h"
#include "render/draw_util.h"

/* How strong (of 255) a floating present's glow is: a hint, not a lamp. */
#define PRESENT_GLOW_STRENGTH 135.0f

void draw_present_glows(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const Fx *fx, const TileMap *map, int origin_x,
                        int view_w)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 2;
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE) + 2;
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int row = 0; row < map->rows; row++) {
        for (int col = first; col <= last; col++) {
            if (!fx_present_floats(map, col, row)) {
                continue;
            }
            /* It breathes a little, each on its own beat. */
            const float beat = sinf(fx->time * 1.7f + (float)(col * 5 + row * 3));
            const int lift = to_pixel(fx_present_lift(fx, col, row));
            lighting_glow(renderer, &sheet->lighting,
                          (GlowKind)(GLOW_PRESENT_0 +
                                     tile_variant(col, row, PRESENT_VARIANTS)),
                          origin_x + col * TILE_SIZE + TILE_SIZE / 2,
                          row * TILE_SIZE + TILE_SIZE / 2 + lift,
                          (int)(PRESENT_GLOW_STRENGTH + 14.0f * beat));
        }
    }
}
