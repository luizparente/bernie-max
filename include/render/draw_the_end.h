/*
 * draw_the_end.[ch] - "The End": written letter by letter in golden candy strokes by a comet of stardust, then crowned with snow, hung with Christmas lights and set off with fireworks.
 */
#ifndef BERNIE_DRAW_THE_END_H
#define BERNIE_DRAW_THE_END_H

#include <SDL.h>

#define THE_END_WRITING 4.0f        /* seconds to write it */

/* `t` seconds since it began; it is drawn over whatever is on the screen. */
void draw_the_end(SDL_Renderer *renderer, int view_w, float t);

#endif /* BERNIE_DRAW_THE_END_H */
