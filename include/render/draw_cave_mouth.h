/*
 * draw_cave_mouth.[ch] - The entrance of the Ember Caverns, past the finish pole of a forest level.
 */
#ifndef BERNIE_DRAW_CAVE_MOUTH_H
#define BERNIE_DRAW_CAVE_MOUTH_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/*
 * ---- The cave mouth ---------------------------------------------------------------------------------
 * Scenery only (nothing about the level or the way he leaves it changes): a dome of brown rock four tiles wide and
 * a little over four tall, standing on the ground just past the pole, with a black mouth in it. Fangs of stalactite
 * hang from the top of the mouth, stumps of stalagmite rise from its floor, two ember eyes watch from the dark and
 * blink now and then, and a dull red glow breathes slowly out of it over the snow. Drawn behind Bernie and the tiles,
 * with the other scenery, and only in a forest level.
 */
void draw_cave_mouth(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w,
                     float time);

#endif /* BERNIE_DRAW_CAVE_MOUTH_H */
