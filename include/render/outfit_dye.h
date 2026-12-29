/*
 * outfit_dye.[ch] - Puts an outfit on a picture of Bernie: a palette swap.
 *
 * All his pictures are drawn in the clothes he has always worn. The colours of those clothes are
 * used for nothing else on him, so in a picture just painted every pixel that has one of them is
 * cloth, and takes the colour of the same tone of what he wears now (player/outfit.h). It has to come
 * before any finish that blends the colours (the moonlit edges of sprites.c), which then fits the
 * new cloth as it did the old. One rule for every pose, on foot, tumbling, on the sledge or on the map.
 */
#ifndef BERNIE_OUTFIT_DYE_H
#define BERNIE_OUTFIT_DYE_H

#include <SDL.h>

#include "player/outfit.h"

void outfit_dye(SDL_Surface *surface, SDL_Rect rect, const Outfit *outfit);

#endif /* BERNIE_OUTFIT_DYE_H */
