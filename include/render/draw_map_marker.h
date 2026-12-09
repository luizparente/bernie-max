/*
 * draw_map_marker.[ch] - What lives on a stage's marker of the world map besides the marker itself (the flat
 * round dot is a sprite): a flag that waves on a cleared stage; on a stage still to play a ring of light that
 * swells and fades, a bigger one under the stage Bernie stands on; and, drawn last, over everything, a golden arrow
 * that bobs above him, so the eye goes straight to where Enter will take him.
 */
#ifndef BERNIE_DRAW_MAP_MARKER_H
#define BERNIE_DRAW_MAP_MARKER_H

#include <SDL.h>
#include <stdbool.h>

typedef struct MapMarkerState {
    bool open;                  /* the road to it is open */
    bool cleared;
    bool soon;                  /* its level is not built yet */
    bool here;                  /* Bernie stands on it */
} MapMarkerState;

/* (x, y) is the middle of the marker's dot (the point Bernie's feet stand on). */
void draw_map_marker(SDL_Renderer *renderer, int x, int y, MapMarkerState state, float time);

/* The arrow over the stage he stands on, at the same (x, y). */
void draw_map_pointer(SDL_Renderer *renderer, int x, int y, float time);

#endif /* BERNIE_DRAW_MAP_MARKER_H */
