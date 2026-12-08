#include "render/draw_transition.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/paint.h"

/* The dots of one frame: at most 15/16 of the widest screen (full black is one rectangle). */
static SDL_Rect g_dots[MAX_SCREEN_W * SCREEN_H];

void draw_transition(SDL_Renderer *renderer, int view_w, float darkness)
{
    const int step = (int)lroundf(clampf(darkness, 0.0f, 1.0f) * (float)TRANSITION_STEPS);
    if (step <= 0) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    if (step >= TRANSITION_STEPS) {
        const SDL_Rect all = { 0, 0, view_w, SCREEN_H };
        SDL_RenderFillRect(renderer, &all);
        return;
    }
    /* A pixel is black where its Bayer threshold is below the step's share of the 16 levels. */
    const int level = step * 16 / TRANSITION_STEPS;
    int count = 0;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < view_w; x++) {
            if (bayer4(x, y) < level) {
                g_dots[count++] = (SDL_Rect){ x, y, 1, 1 };       /* a rectangle, so it is as big as a pixel of the picture however it is scaled up */
            }
        }
    }
    SDL_RenderFillRects(renderer, g_dots, count);
}
