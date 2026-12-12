/*
 * draw_yoyo.[ch] - The Clockwork Yo-Yo: the gift box it waits in (the yo-yo peeking out of the lid on its string), the yo-yo on his fist hanging from its string,
 *   and in flight on a taut string out and back or spinning round him: a red disc ringed in brass with a turning glint, a few pixels of trail behind it.
 */
#ifndef BERNIE_DRAW_YOYO_H
#define BERNIE_DRAW_YOYO_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The gift box on the floor, if the level's lantern pickup is the yo-yo (nothing otherwise). */
void draw_yoyo_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);

/* The yo-yo in his hand, thrown or spinning, if that is what he holds. */
void draw_yoyo(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_YOYO_H */
