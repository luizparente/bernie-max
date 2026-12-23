/*
 * draw_santa.[ch] - Santa Claus, a rig on the toon brush (draw_toon.h). He is drawn three-quarters on, turned the way he faces, his origin on the floor between his boots; the pose follows
 * from what he is doing and for how long, and his belly, beard and hat follow behind his body.
 */
#ifndef BERNIE_DRAW_SANTA_H
#define BERNIE_DRAW_SANTA_H

#include <SDL.h>

#include "render/draw_toon.h"
#include "world/santa_act.h"

typedef struct SantaRig {
    SantaAct act;
    float t;            /* seconds in the act */
    float clock;        /* a clock that never stops */
} SantaRig;

/* Paints him with his origin (the floor under him) at screen pixel (x, y). */
void draw_santa(SDL_Renderer *renderer, const SantaRig *santa, int x, int y, ToonStance stance);

#endif /* BERNIE_DRAW_SANTA_H */
