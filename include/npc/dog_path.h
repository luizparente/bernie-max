/*
 * dog_path.[ch] - The way Barney takes: the quickest way through the tiles from where he stands to the first of the things he wants (npc/barney.h).
 *
 * "He goes after them wherever they are, and goes as far as he needs to catch them" (the user, 2026-12-31): so he does not run at a coin and hope, he knows the way. The world is
 * cells, one tile each, which is all the room he needs (BARNEY_WIDTH); one he can stand in is open and has a floor or a ladder. Between two such cells he walks, climbs a ladder, or
 * leaps: an arc under the world's gravity, up to BARNEY_LEAP_COLS across and BARNEY_LEAP_ROWS up, that is only taken when his whole box is clear of every solid tile all along it.
 * The search (Dijkstra's, by the seconds each step takes) looks DOG_PATH_COLS / 2 columns either way, farther than he can run while a coin lies there.
 *
 * Pure functions of the map: nothing is kept between two searches. No SDL.
 */
#ifndef BERNIE_DOG_PATH_H
#define BERNIE_DOG_PATH_H

#include <stdbool.h>

#include "core/config.h"
#include "core/geometry.h"
#include "world/tilemap.h"

#define DOG_PATH_COLS   320                         /* columns a search looks at, half on either side of him */
#define DOG_PATH_ROWS   (SCREEN_H / TILE_SIZE)      /* every map is one screen tall */
#define DOG_PATH_STEPS  24                          /* the first steps of the way that are kept: he looks again long before they run out */

typedef enum DogMove {
    DOG_WALK,
    DOG_CLIMB,
    DOG_LEAP
} DogMove;

typedef struct DogCell {
    int col;
    int row;
} DogCell;

typedef struct DogStep {
    DogCell to;
    DogMove move;
    float rise;             /* a leap: px its top is over the higher of its two ends */
} DogStep;

typedef struct DogPath {
    DogStep steps[DOG_PATH_STEPS];
    int count;              /* steps kept (0: he is there already) */
    int length;             /* steps in the whole way */
    bool arrives;           /* it leads to what he wants; else only as near to `toward` as he can get */
} DogPath;

/* Something he wants: the cell to get to, and the seconds he has (a coin does not lie there for ever). */
typedef struct DogGoal {
    DogCell cell;
    float seconds;
} DogGoal;

/* Can he stand (or hang on a ladder) in this cell? */
bool dog_can_stand(const TileMap *map, DogCell cell);

/* The first cell he can stand in at or below `cell`; false when there is only a pit under it. */
bool dog_floor_below(const TileMap *map, DogCell *cell);

/* The middle of his feet when he stands in the middle of `cell`. */
Vec2 dog_cell_feet(DogCell cell);

/* A leap between two standing points: how long it takes, and where his feet are `t` seconds into it. */
float dog_leap_time(Vec2 from, Vec2 to, float rise);
Vec2 dog_leap_at(Vec2 from, Vec2 to, float rise, float t);

/*
 * The quickest way from `from` to whichever of the `count` goals he can be at first, in time: its index, and the way in `path`. When there is none, -1, and the way to `toward`
 * (path->arrives), or to the cell nearest it that he can get to.
 */
int dog_path_find(const TileMap *map, DogCell from, const DogGoal *goals, int count, DogCell toward, DogPath *path);

#endif /* BERNIE_DOG_PATH_H */
