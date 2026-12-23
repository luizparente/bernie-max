/*
 * draw_dedication.[ch] - The last words of the game, a father's, white on black in a lettering of their own with small letters and capitals, so they stand exactly as he wrote them; and his name
 * for it at the bottom right.
 */
#ifndef BERNIE_DRAW_DEDICATION_H
#define BERNIE_DRAW_DEDICATION_H

#include <SDL.h>

/* Over a black screen; `alpha` 0..1 fades the words in. */
void draw_dedication(SDL_Renderer *renderer, int view_w, float alpha);

#endif /* BERNIE_DRAW_DEDICATION_H */
