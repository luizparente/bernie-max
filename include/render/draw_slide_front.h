/*
 * draw_slide_front.[ch] - What passes in front of the run: speed lines, long streaks that fan back from the sledge's path, more and longer the faster he goes. Only reads the
 * camera and the speed, is drawn after everything else of the world, and leaves the sledge's own picture clear. (The branches that used to sweep through the top of the screen
 * are gone: they hung from nothing, and the user, 2026-12-19, saw them as one more of "the flying things".)
 */
#ifndef BERNIE_DRAW_SLIDE_FRONT_H
#define BERNIE_DRAW_SLIDE_FRONT_H

#include <SDL.h>

#include "render/slide_view.h"
#include "world/game.h"

void draw_slide_front(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time);

#endif /* BERNIE_DRAW_SLIDE_FRONT_H */
