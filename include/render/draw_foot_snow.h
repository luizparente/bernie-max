/*
 * draw_foot_snow.[ch] - What stands on the ground in front of the creatures hides their feet (the user, 2026-12-23: a gumdrop's feet showed under a spring and under the spikes, "the same solution applies to the
 * pines"). A creature's feet sink a row or two into the floor; a front pine covers that with the ground's own top rows (draw_trees.h), and so does everything else that stands there: springs, spikes, captives,
 * planted canes and the wreck's flag and bell. Draw it after the creatures that go behind those things and BEFORE the things themselves, so they lose not a pixel.
 */
#ifndef BERNIE_DRAW_FOOT_SNOW_H
#define BERNIE_DRAW_FOOT_SNOW_H

#include <stdbool.h>

#include "render/sprites.h"
#include "world/game.h"

/* `shadow`: Bernie's shadow is on the floor this frame (what the ground painted over of it is put back). */
void draw_foot_snow(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, bool shadow);

#endif /* BERNIE_DRAW_FOOT_SNOW_H */
