/*
 * backdrop_mine.[ch] - The scenery behind Abandoned Mine (the user's brief, 2026-12-18): cool grey and charcoal rock in the near-black, weathered timber, and faint gold veins as the one accent.
 * Far to near: a vast cavern ceiling lost in blackness with distant gold-vein glimmers and one thin pale shaft of light from a hole far above; dim timber supports, old rail lines and shaft arches
 * receding into the dark; and dark rock pillars with dangling stalactites, gold-cracked walls and rusted tools leaning on the cave sides. Each layer is lower in contrast the farther it is, and the
 * layers share the floor line. The darkness over all of it is drawn by draw_mine_darkness.c: this is what the dark hides, and what the lamps and his light bring out.
 */
#ifndef BERNIE_BACKDROP_MINE_H
#define BERNIE_BACKDROP_MINE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/backdrop.h"
#include "render/lighting.h"

enum { MINE_BACKDROP_LAYERS = 3 };

typedef struct MineBackdrop {
    SDL_Texture *sky;                           /* the whole screen: the black of the cavern, a faint cold haze low down */
    ParallaxLayer layers[MINE_BACKDROP_LAYERS]; /* the ceiling and its light shaft, the timber and rails, the near rock */
    int shaft_x;                                /* where the light shaft falls on the far strip (the motes in it follow its scroll) */
    int view_w;
} MineBackdrop;

bool backdrop_mine_create(MineBackdrop *backdrop, SDL_Renderer *renderer, int view_w);
void backdrop_mine_destroy(MineBackdrop *backdrop);

void backdrop_mine_draw(SDL_Renderer *renderer, const MineBackdrop *backdrop, int camera_px, float time);

#endif /* BERNIE_BACKDROP_MINE_H */
