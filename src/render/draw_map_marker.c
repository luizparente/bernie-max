#include "render/draw_map_marker.h"

#include <math.h>

#include "render/menu_style.h"

#define FLAG_POLE   0xfff6e9u
#define FLAG_LIGHT  0xff5a4cu
#define FLAG_BODY   0xd62a3cu
#define FLAG_DARK   0x8c1430u
#define ARROW_FACE  0xffd23fu
#define ARROW_EDGE  0x5a2a08u
#define RING_GOLD   0xffe27au

enum {
    RING_POINTS = 28
};

/* A ring of one-pixel dots round (x, y), `rx` wide and `ry` tall: the marker is a flat disc seen from above. */
static void draw_ring(SDL_Renderer *renderer, int x, int y, float rx, float ry, int alpha)
{
    for (int i = 0; i < RING_POINTS; i++) {
        const float angle = 6.2831853f * (float)i / (float)RING_POINTS;
        const int px = x + (int)lroundf(cosf(angle) * rx);
        const int py = y + (int)lroundf(sinf(angle) * ry);
        menu_fill(renderer, px, py, 1, 1, RING_GOLD, alpha);
    }
}

static void draw_flag(SDL_Renderer *renderer, int x, int y, float time)
{
    const int pole_x = x + 4;
    const int top = y - 9;
    menu_fill(renderer, pole_x, top, 1, 10, FLAG_POLE, 255);
    menu_fill(renderer, pole_x, top - 1, 1, 1, ARROW_FACE, 255);              /* the gold knob */
    for (int column = 0; column < 6; column++) {
        /* The cloth ripples from the pole outwards, more the further out. */
        const int wave = (int)lroundf(sinf(time * 6.0f + (float)column * 0.9f) * 0.2f * (float)column);
        menu_fill(renderer, pole_x + 1 + column, top + wave, 1, 1, FLAG_LIGHT, 255);
        menu_fill(renderer, pole_x + 1 + column, top + wave + 1, 1, 2, FLAG_BODY, 255);
        menu_fill(renderer, pole_x + 1 + column, top + wave + 3, 1, 1, FLAG_DARK, 255);
    }
    /* Now and then a star of light crosses the knob. */
    const float twinkle = fmodf(time * 0.5f + (float)(x % 7) * 0.31f, 1.0f);
    if (twinkle < 0.12f) {
        menu_fill(renderer, pole_x - 1, top - 1, 3, 1, 0xffffff, 230);
        menu_fill(renderer, pole_x, top - 2, 1, 3, 0xffffff, 230);
    }
}

/* A golden arrow pointing down, with a dark outline: rows 9 .. 1 pixels wide. */
static void draw_arrow(SDL_Renderer *renderer, int x, int top)
{
    for (int row = 0; row < 5; row++) {
        const int half = 4 - row;
        menu_fill(renderer, x - half - 1, top + row, 2 * half + 3, 1, ARROW_EDGE, 255);
    }
    menu_fill(renderer, x - 1, top - 3, 3, 3, ARROW_EDGE, 255);                 /* the shaft's outline */
    for (int row = 0; row < 4; row++) {
        const int half = 3 - row;
        menu_fill(renderer, x - half, top + row, 2 * half + 1, 1, ARROW_FACE, 255);
    }
    menu_fill(renderer, x, top - 2, 1, 2, ARROW_FACE, 255);
}

void draw_map_marker(SDL_Renderer *renderer, int x, int y, MapMarkerState state, float time)
{
    const bool to_play = state.open && !state.cleared && !state.soon;
    if (to_play) {
        /* A ring of light spreads out from every stage still to play; the one he stands on has a bigger, brighter one. */
        const float pulse = fmodf(time * 0.9f + (float)((x * 7 + y * 3) % 10) * 0.1f, 1.0f);
        const float reach = state.here ? 10.0f : 8.0f;
        draw_ring(renderer, x, y, reach * (0.55f + 0.45f * pulse), 0.5f * reach * (0.55f + 0.45f * pulse),
                  (int)((state.here ? 230.0f : 140.0f) * (1.0f - pulse)));
    }
    if (state.cleared) {
        draw_flag(renderer, x, y, time);
    }
}

void draw_map_pointer(SDL_Renderer *renderer, int x, int y, float time)
{
    /* The arrow bobs: quick up, slow down; it hangs over his head. */
    const float bob = fabsf(sinf(time * 3.4f));
    draw_arrow(renderer, x, y - 27 - (int)lroundf(bob * 3.0f));
}
