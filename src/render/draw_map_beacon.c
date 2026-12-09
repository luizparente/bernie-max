#include "render/draw_map_beacon.h"

#include <math.h>

#include "render/menu_style.h"

enum {
    BEAM_H = 54,                /* how high the pillar climbs, px */
    BAND = 6,                   /* the pillar fades in steps this tall: no smooth gradient */
    MOTES = 5
};

#define BEAM_CORE   0xfff2a8u
#define BEAM_HALO   0xffb52eu
#define BEAM_EDGE   0xe8741cu

void draw_map_beacon(SDL_Renderer *renderer, int x, int y, float time)
{
    const float breath = 0.75f + 0.25f * sinf(time * 2.6f + (float)(x % 13));
    for (int band = 0; band < BEAM_H / BAND; band++) {
        const float height = (float)band / (float)(BEAM_H / BAND);
        const int top = y - 3 - (band + 1) * BAND;
        const int alpha = (int)(235.0f * breath * (1.0f - height));
        menu_fill(renderer, x - 1, top, 3, BAND, BEAM_CORE, alpha);
        menu_fill(renderer, x - 2, top, 1, BAND, BEAM_EDGE, alpha * 3 / 4);          /* a warm edge shows against the snow */
        menu_fill(renderer, x + 2, top, 1, BAND, BEAM_EDGE, alpha * 3 / 4);
        /* the halo is a checkerboard, so it is dithered rather than blended */
        for (int row = 0; row < BAND; row++) {
            const int shade = (top + row + x) & 1;
            menu_fill(renderer, x - 3 - (band < 2 ? 1 : 0) + shade, top + row, 1, 1, BEAM_HALO, alpha / 2);
            menu_fill(renderer, x + 3 + (band < 2 ? 1 : 0) - shade, top + row, 1, 1, BEAM_HALO, alpha / 2);
        }
    }
    /* the foot of the pillar: a flat ellipse of light on the marker */
    menu_fill(renderer, x - 4, y - 1, 9, 1, BEAM_CORE, (int)(120.0f * breath));
    menu_fill(renderer, x - 2, y - 2, 5, 1, 0xffffff, (int)(150.0f * breath));
    /* motes rise inside it, each in its own time, drifting a little from side to side */
    for (int m = 0; m < MOTES; m++) {
        const float age = fmodf(time * 0.32f + (float)m / (float)MOTES, 1.0f);
        const int mx = x + (int)lroundf(sinf(time * 1.7f + (float)m * 2.1f) * 2.0f);
        const int my = y - 4 - (int)(age * (float)BEAM_H);
        menu_fill(renderer, mx, my, 1, 2, 0xffffff, (int)(255.0f * (1.0f - age)));
    }
}
