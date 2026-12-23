/*
 * halls_supports.[ch] - What holds up the ledges of the Snow Queen's Halls, so that nothing hangs in the air: under every shelf, balcony, marble block or crumbling slab that rests on nothing, a slim
 * column down to what is under it, or over a drop a chain up to the ceiling (a tall mirror across a gap is hung the same way). Worked out from the tiles as they are (a broken block takes its column with it). Only drawn: nothing here is solid.
 * The floating crystal platforms are movers, not tiles, and stay floating.
 */
#ifndef BERNIE_WORLD_HALLS_SUPPORTS_H
#define BERNIE_WORLD_HALLS_SUPPORTS_H

#include <stdbool.h>

#include "world/halls_layout.h"
#include "world/halls_props.h"
#include "world/tilemap.h"

typedef struct HallsSupport {
    int x;                  /* world px: its middle */
    int top;                /* a column: the underside of the ledge it holds. A chain: the ceiling it hangs from */
    int foot;               /* a column: the surface it stands on. A chain: the top of the ledge it holds */
    bool chain;
} HallsSupport;

/* The supports of the ledges standing in columns first_col .. last_col (a ledge that runs on past them is worked out whole), then two chains for each tall mirror there that stands over a drop,
 * into `out`; how many (at most `max`). */
int halls_supports(const TileMap *map, const HallsLayout *layout, const HallsPropField *props, int first_col, int last_col, HallsSupport *out, int max);

#endif /* BERNIE_WORLD_HALLS_SUPPORTS_H */
