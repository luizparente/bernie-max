/*
 * draw_witch_rig.[ch] - The Evil Witch, one drawing for everywhere she appears (the user, 2026-12-22: redesign her, "you should use the same sprite on both stages"): the flight past the
 * biplane, the secret chamber and the cemetery. She is a rig on the toon brush (draw_toon.h): the pose follows from what she is doing and how long she has been doing it, so she eases into
 * every attitude with her hair, cape and hat following behind.
 *
 * Her picture faces right. In the air the origin is where she sits on her broom; fallen, it is on the ground under her.
 */
#ifndef BERNIE_DRAW_WITCH_RIG_H
#define BERNIE_DRAW_WITCH_RIG_H

#include <SDL.h>
#include <stdbool.h>

#include "render/draw_toon.h"

typedef enum WitchAct {
    WITCH_ACT_FLY,          /* hovering on the broom, a sly half smile */
    WITCH_ACT_CACKLE,       /* head thrown back, eyes shut, shoulders heaving */
    WITCH_ACT_CAST,         /* the wand up, its orb swelling: the warning before a hex */
    WITCH_ACT_HURL,         /* the arm whips forward and the hex is gone */
    WITCH_ACT_SWOOP,        /* flat along the broom, teeth bared, everything streaming */
    WITCH_ACT_HURT,         /* knocked: eyes crossed, hat jumping off her head */
    WITCH_ACT_GLARE,        /* furious: brows down, teeth gritted, wand shaking */
    WITCH_ACT_FLEE,         /* off she goes, eyes shut in glee, tongue out */
    WITCH_ACT_FALLEN,       /* sprawled on the ground, the broom beside her: she gives up */
    WITCH_ACT_COUNT
} WitchAct;

typedef struct WitchRig {
    WitchAct act;
    float t;            /* seconds in the act */
    float clock;        /* a clock that never stops: the hair, the cape, the hover */
    bool beat;          /* someone else keeps her laugh's time (the flight's, whose sound it matches)... */
    float ha;           /* ...and this is its "ha", 0..1 */
} WitchRig;

/* Paints her with her origin at screen pixel (x, y); `stance` gives the way she faces, her size and any lean. */
void draw_witch_rig(SDL_Renderer *renderer, const WitchRig *witch, int x, int y, ToonStance stance);

#endif /* BERNIE_DRAW_WITCH_RIG_H */
