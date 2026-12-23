/*
 * shot_break.[ch] - See shot_break.h.
 */
#include "items/shot_break.h"

#define MAX_BROKEN 16

static int burst(DebrisPool *debris, const TileCell *broken, int count)
{
    for (int i = 0; i < count && i < MAX_BROKEN; i++) {
        (void)debris_burst_tile(debris, broken[i].col, broken[i].row, broken[i].type);
    }
    return count;
}

int shot_break_cracked(TileMap *map, Rect area, DebrisPool *debris)
{
    TileCell broken[MAX_BROKEN];
    return burst(debris, broken, tilemap_smash_cracked_in_rect(map, area, broken, MAX_BROKEN));
}

int shot_break_walls(TileMap *map, Rect area, DebrisPool *debris)
{
    TileCell broken[MAX_BROKEN];
    const int cracked = shot_break_cracked(map, area, debris);
    return cracked + burst(debris, broken, tilemap_break_frost_in_rect(map, area, broken, MAX_BROKEN));
}
