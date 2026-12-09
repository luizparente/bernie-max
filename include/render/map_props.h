/*
 * map_props.[ch] - The landmarks and scenery of the world map, painted in code
 * into one small atlas of their own (the way the sprites are): pines, snow
 * mounds with eyes, mountains, and a landmark for every stage of the north
 * pole (the cave, the gingerbread house, the workshop, the wreck, the mine ...
 * Santa's tower). Each is outlined in a dark shade of its own colours, lit from
 * the upper right like the rest of the game. Only the map uses them.
 */
#ifndef BERNIE_MAP_PROPS_H
#define BERNIE_MAP_PROPS_H

#include <SDL.h>

typedef enum MapProp {
    MAP_PROP_PINE_SMALL,
    MAP_PROP_PINE_LARGE,
    MAP_PROP_MOUND,             /* a snow hill with eyes */
    MAP_PROP_MOUNTAIN_SMALL,
    MAP_PROP_MOUNTAIN_LARGE,
    MAP_PROP_ROCKS,
    MAP_PROP_CRYSTAL,
    MAP_PROP_PRESENT,
    MAP_PROP_CANDY_POLE,
    MAP_PROP_CAVE,              /* stage 2 */
    MAP_PROP_HOUSE,             /* stage 4: a gingerbread house */
    MAP_PROP_WORKSHOP,          /* stage 6 */
    MAP_PROP_WRECK,             /* stage 8 */
    MAP_PROP_MINE,              /* stage 9 */
    MAP_PROP_GLACIER,           /* stage 10 */
    MAP_PROP_BARN,              /* stage 11 */
    MAP_PROP_FORT,              /* stage 12 */
    MAP_PROP_FALLS,             /* stage 13 */
    MAP_PROP_CLOCKTOWER,        /* stage 14 */
    MAP_PROP_SPRING,            /* stage 15 */
    MAP_PROP_PALACE,            /* stage 16 */
    MAP_PROP_CLOUD,             /* stage 17 */
    MAP_PROP_DEAD_TREE,         /* stage 18 */
    MAP_PROP_GRAVE,
    MAP_PROP_KEEP,              /* stage 19 */
    MAP_PROP_TOWER,             /* stage 20: Santa's cell */
    /* The marks on the paths: a stage's flat round marker in each state (its flag is drawn: draw_map_marker.h). */
    MAP_PROP_DOT_GOLD,          /* open, to be played */
    MAP_PROP_DOT_GREEN,         /* cleared */
    MAP_PROP_DOT_GREY,          /* open, but its level is not built yet */
    MAP_PROP_DOT_LOCKED,        /* not open yet */
    MAP_PROP_COUNT
} MapProp;

/*
 * Where a marker's middle (the point Bernie's feet stand on) is inside its
 * rect, counting its one pixel of outline: draw it at (x - MAP_DOT_CX, y - MAP_DOT_CY).
 */
enum {
    MAP_DOT_CX = 8,
    MAP_DOT_CY = 4
};

/* A prop's size in pixels (its outline included), and where it sits in the atlas. */
typedef struct MapPropRect {
    int x;
    int y;
    int w;
    int h;
} MapPropRect;

/*
 * Paints every prop into `surface` (which must be at least MAP_PROPS_ATLAS_W wide
 * and the height map_props_layout() returns) and fills `rects`. False if the
 * surface is too small.
 */
enum { MAP_PROPS_ATLAS_W = 256 };

int map_props_layout(MapPropRect rects[MAP_PROP_COUNT]);
void map_props_paint(SDL_Surface *surface, const MapPropRect rects[MAP_PROP_COUNT]);

#endif /* BERNIE_MAP_PROPS_H */
