/*
 * draw_map_banner.[ch] - The world's name across the top of the map: gold arcade lettering on a ribbon with a
 * gold edge, a red stripe and two stars that twinkle in turn, and every few seconds a glint that sweeps across the
 * letters, as on the title screen of an arcade cabinet.
 */
#ifndef BERNIE_DRAW_MAP_BANNER_H
#define BERNIE_DRAW_MAP_BANNER_H

#include <SDL.h>

/* `view_w` is the screen's width, `time` the map's clock in seconds. */
void draw_map_banner(SDL_Renderer *renderer, const char *name, int view_w, float time);

#endif /* BERNIE_DRAW_MAP_BANNER_H */
