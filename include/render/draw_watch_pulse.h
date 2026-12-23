/*
 * draw_watch_pulse.[ch] - The Chrono Pocket Watch's time pulse: a gold ring bursting from the watch with twelve ticks, the four numerals and two ghost hands, a thinning blue weave inside it where
 * time stands still. Five frames; the charged pulse is half as wide again. Its dither is fixed to the screen, so it is drawn under Bernie and the creatures.
 */
#ifndef BERNIE_DRAW_WATCH_PULSE_H
#define BERNIE_DRAW_WATCH_PULSE_H

#include <SDL.h>
#include <stdbool.h>

#include "world/game.h"

#define WATCH_PULSE_FRAMES     5
#define WATCH_PULSE_FRAME_TIME 0.09f

/* Frame 0..WATCH_PULSE_FRAMES-1 about screen (cx, cy). */
void draw_watch_pulse_at(SDL_Renderer *renderer, int cx, int cy, int frame, bool wide);

void draw_watch_pulse(SDL_Renderer *renderer, const Game *game, int origin_x);

#endif /* BERNIE_DRAW_WATCH_PULSE_H */
