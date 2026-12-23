/*
 * draw_night_aurora.[ch] - The northern lights of the last ride: three curtains of light folding and drifting across the sky, striped with fine rays that travel along them, bright at the hem
 * (green), fading up through teal and blue into violet. Added light, in dithered steps (the user, 2026-12-22: "the northern lights in the final santa ride is also terrible").
 */
#ifndef BERNIE_DRAW_NIGHT_AURORA_H
#define BERNIE_DRAW_NIGHT_AURORA_H

#include <SDL.h>

void draw_night_aurora(SDL_Renderer *renderer, int view_w, int scroll, float time);

#endif /* BERNIE_DRAW_NIGHT_AURORA_H */
