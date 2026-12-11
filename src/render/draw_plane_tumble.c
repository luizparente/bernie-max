/*
 * draw_plane_tumble.[ch] - The biplane thrown out of the sky (see draw_plane_tumble.h).
 */
#include "render/draw_plane_tumble.h"

#include <math.h>

#include "render/shape_canvas.h"
#include "render/sprite_biplane.h"

#define TUMBLE_OUTLINE 0x1b1018

void draw_plane_tumble(SDL_Renderer *renderer, int cx, int cy, float degrees)
{
    const float angle = degrees * 3.14159265f / 180.0f;
    const float c = cosf(angle);
    const float s = sinf(angle);
    shape_begin(PLANE_TUMBLE_RADIUS);
    for (int y = -PLANE_TUMBLE_RADIUS; y <= PLANE_TUMBLE_RADIUS; y++) {
        for (int x = -PLANE_TUMBLE_RADIUS; x <= PLANE_TUMBLE_RADIUS; x++) {
            /* The picture's point for this pixel: turned back by the plane's angle (the same turn the nine tilts' cells use). */
            const float px = (float)x + 0.5f;
            const float py = (float)y + 0.5f;
            int depth;
            int group;
            const int colour = biplane_colour(px * c - py * s, px * s + py * c, &depth, &group);
            if (colour >= 0) {
                shape_set(x, y, colour, depth, group);
            }
        }
    }
    shape_end(renderer, cx, cy, TUMBLE_OUTLINE, 0);
}
