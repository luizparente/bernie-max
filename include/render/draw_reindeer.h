/*
 * draw_reindeer.[ch] - One of Santa's magic reindeer: a big-eyed head with branched antlers, a red harness hung with gold bells; in the air a bounding gallop with the magic coming off its
 * hooves, on the ground an idle (breathing, blinking, an ear flicking, a hoof pawing the snow). Redrawn 2026-12-22 ("they look terrible"; "the animation ... must be improved 100 times").
 */
#ifndef BERNIE_DRAW_REINDEER_H
#define BERNIE_DRAW_REINDEER_H

#include <SDL.h>
#include <stdbool.h>

typedef struct ReindeerRig {
    bool standing;          /* on the ground; else galloping in the air */
    float phase;            /* the gallop, in strides: it grows as it runs */
    float time;             /* the idle's clock (give each its own start, so they are not in step) */
    bool far;               /* in the back row: in shadow */
    bool red_nose;          /* Rudolph: the nose shines */
} ReindeerRig;

/* Its middle at x, facing right; y is the ground under its hooves. */
void draw_reindeer(SDL_Renderer *renderer, const ReindeerRig *rig, int x, int y);

#endif /* BERNIE_DRAW_REINDEER_H */
