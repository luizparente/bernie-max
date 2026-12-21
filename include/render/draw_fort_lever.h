/*
 * draw_fort_lever.[ch] - The Snow Fort's lever box: an iron-bound crate of frozen timber with a handle that throws over (shared by the drawbridges and the portcullises).
 */
#ifndef BERNIE_DRAW_FORT_LEVER_H
#define BERNIE_DRAW_FORT_LEVER_H

#include <SDL.h>

/* The box with its feet (bottom middle) at screen pixel (sx, sy); `thrown` 0 (handle up, a red knob) .. 1 (over). It is FORT_LEVER_W x FORT_LEVER_H, handle and knob inside that box. */
void draw_fort_lever(SDL_Renderer *renderer, int sx, int sy, float thrown, float time);

#endif /* BERNIE_DRAW_FORT_LEVER_H */
