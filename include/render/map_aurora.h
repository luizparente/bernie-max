/*
 * map_aurora.[ch] - The northern lights of the world map, painted once: three curtains of light (green, ice blue,
 * violet) with a bright hem and vertical rays, quantised and Bayer-dithered (paint.h) into a few faint steps of
 * alpha, so they read as pixel-art light and not as a blur. The picture is periodic: two periods side by side, so
 * that sliding along it never shows a seam (draw_map_aurora.h does the sliding).
 */
#ifndef BERNIE_MAP_AURORA_H
#define BERNIE_MAP_AURORA_H

#include <SDL.h>

enum {
    MAP_AURORA_H = 112,         /* rows of sky it takes up, from the top of the screen */
    MAP_AURORA_PERIOD_STEP = 16 /* its period is a multiple of this, the width of a strip that is drawn */
};

/* The width of one period of the picture for a screen `view_w` wide (a multiple of MAP_AURORA_PERIOD_STEP). */
int map_aurora_period(int view_w);

/* Paints two periods into `surface` (2 * map_aurora_period(view_w) wide, MAP_AURORA_H tall). */
void map_aurora_paint(SDL_Surface *surface, int view_w);

#endif /* BERNIE_MAP_AURORA_H */
