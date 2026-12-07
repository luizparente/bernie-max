/*
 * map_scenery.[ch] - What stands where on the world map: the landmark of each
 * stage, pines, hills with eyes, mountains. A placement is a prop and the
 * board position of the middle of its foot. Placements that would sit on a path
 * or on a node they do not belong to are dropped, so editing the graph can never
 * leave a mountain across a road. (A prop standing on a node, like Santa's tower
 * on his, owns it and the paths that end there.)
 */
#ifndef BERNIE_MAP_SCENERY_H
#define BERNIE_MAP_SCENERY_H

#include "render/map_props.h"
#include "world/worlds.h"

typedef struct MapPlacement {
    MapProp prop;
    int x;                      /* board coordinates of the middle of its foot */
    int y;
} MapPlacement;

enum { MAP_SCENERY_MAX = 128 };

/*
 * Writes the placements of `world` that are clear of its paths and nodes into
 * `out`, ordered by foot (back to front), and returns how many.
 */
int map_scenery_for(const WorldDef *world, const MapPropRect rects[MAP_PROP_COUNT],
                    MapPlacement out[MAP_SCENERY_MAX]);

#endif /* BERNIE_MAP_SCENERY_H */
