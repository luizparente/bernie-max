/*
 * shape_art.[ch] - Hand-pixelled art in the shape canvas (see shape_art.h).
 */
#include "render/shape_art.h"

#include <math.h>

#include "render/shape_canvas.h"

#define LEAN_REF_UP 20.0f       /* a lean is given as the sideways shift at this height above the feet */

void shape_art_dot(int mid_up, int dir, int x, int up, int colour, int depth, int group)
{
    shape_set(dir > 0 ? x : -x - 1, mid_up - up, colour, depth, group);
}

void shape_art_stamp_above(const ShapeArt *art, const WreckKey *keys, int mid_up, int dir, int x0, int up_top, float lean, int depth, int group, int clip_up)
{
    for (int row = 0; row < art->height; row++) {
        const int up = up_top - row;                                           /* the pixel's upper edge */
        if (up < clip_up) {
            continue;                                                           /* under the floor: not drawn */
        }
        const int shift = (int)lroundf(lean * (float)(up - 1) / LEAN_REF_UP);
        for (int col = 0; col < art->width; col++) {
            const char c = art->rows[row][col];
            if (c == '.') {
                continue;
            }
            for (const WreckKey *k = keys; k->key != 0; k++) {
                if (k->key == c) {
                    shape_art_dot(mid_up, dir, x0 + col + shift, up, (int)k->rgb, depth, group);
                    break;
                }
            }
        }
    }
}

void shape_art_stamp(const ShapeArt *art, const WreckKey *keys, int mid_up, int dir, int x0, int up_top, float lean, int depth, int group)
{
    shape_art_stamp_above(art, keys, mid_up, dir, x0, up_top, lean, depth, group, -SHAPE_ART_NO_CLIP);
}
