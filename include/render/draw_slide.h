/*
 * draw_slide.[ch] - A whole frame of Glacier Slide: the sunrise, the hillside and its pines, the things in the way, the run, the ramps, banners and
 * coins, the sledge with its shadow and the snowballs, the particles, the avalanche behind and the haze over, and the foreground that rushes past. The
 * camera moves down the mountain as well as along it (SlideView), and shakes a little more the faster he goes and while the wall roars behind him.
 */
#ifndef BERNIE_DRAW_SLIDE_H
#define BERNIE_DRAW_SLIDE_H

#include <SDL.h>

#include "presentation/fx.h"
#include "render/slide_view.h"
#include "render/sprites.h"
#include "world/game.h"

/* Where the world lies on the screen this frame (the camera and its shake). */
SlideView slide_view_for(const Game *game, const Fx *fx, int view_w);

void draw_slide(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx);

#endif /* BERNIE_DRAW_SLIDE_H */
