/*
 * draw_present_glows.[ch] - The faint coloured glow under floating presents (a
 *   hint, not a lamp).
 */
#ifndef BERNIE_DRAW_PRESENT_GLOWS_H
#define BERNIE_DRAW_PRESENT_GLOWS_H

#include "presentation/fx.h"
#include "render/sprites.h"

/*
 * The faint halo a floating present gives off, in the colour of its box. It is
 * drawn under the tiles, so it lights the air around the box and not the box.
 */
void draw_present_glows(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const Fx *fx, const TileMap *map, int origin_x,
                        int view_w);

#endif /* BERNIE_DRAW_PRESENT_GLOWS_H */
