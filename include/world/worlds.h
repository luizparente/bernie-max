/*
 * worlds.h - The map of a world: a graph of nodes joined by paths.
 *
 * Each node is a place Bernie can stand on the map. Most carry a stage (the
 * level he plays by pressing the choose key there); a *crossing* carries none
 * and is only somewhere paths meet. Paths join two nodes; pressing a direction
 * walks the way that path leaves the node (the dominant axis of its line: a
 * path that leaves to the right is "right", one that climbs steeply is "up"),
 * so no node may have two paths leaving the same way (world_valid() checks).
 *
 * What can be walked to follows from what has been cleared: the start is always
 * open; a stage, once cleared, opens every node its paths lead to; a crossing
 * is passed through as if cleared. Cleared stages stay open, to be played again.
 *
 * A world is one screen. Its nodes sit on a board MAP_BOARD_W pixels wide, and
 * the screen shows that board centred (wider screens get more sea at the
 * sides), so a map is laid out once for every display. (x, y) is where Bernie's
 * feet stand, in the middle of the node's marker, so a node needs MAP_NODE_TOP
 * pixels above it for his head and the title.
 *
 * A *bend* is a crossing that exactly two paths meet at: it only makes a road
 * turn, and Bernie walks through it without stopping.
 *
 * A second world is one more WorldDef in worlds.c, and a way to choose it
 * (nothing selects between worlds yet: the game plays world 0).
 */
#ifndef BERNIE_WORLDS_H
#define BERNIE_WORLDS_H

#include <stdbool.h>

#include "core/config.h"
#include "world/progress.h"
#include "world/stage.h"

enum {
    MAP_BOARD_W = MIN_SCREEN_W,     /* the width every map is laid out in */
    MAP_NODE_TOP = 50,              /* no node's feet are higher than this... */
    MAP_NODE_BOTTOM = 176,          /* ...or lower, nor closer to the sides than: */
    MAP_NODE_SIDE = 20,
    MAP_MAX_NODES = 64,
    MAP_NO_STAGE = -1,              /* the stage of a crossing */
    MAP_NO_NODE = -1
};

typedef enum MapDir {
    MAP_DIR_UP,
    MAP_DIR_DOWN,
    MAP_DIR_LEFT,
    MAP_DIR_RIGHT,
    MAP_DIR_COUNT
} MapDir;

typedef struct MapNode {
    int stage;                      /* index into the stage list, or MAP_NO_STAGE */
    int x;                          /* where his feet stand, on the board */
    int y;
} MapNode;

typedef struct MapPath {
    int a;
    int b;
} MapPath;

/* A node that stays shut until one more stage is cleared, whatever roads lead to it (the user, 2026-12-14: Blizzard Pass opens only once Gingerbread Village AND the Elf Workshop are both cleared). A node may have several gates: all of them must be met. */
typedef struct MapGate {
    int node;
    int stage;                      /* index into the stage list */
} MapGate;

typedef struct WorldDef {
    const char *key;
    const char *name;               /* shown on the map, in the font's capitals */
    const MapNode *nodes;
    int node_count;
    const MapPath *paths;
    int path_count;
    int start;                      /* the node he begins on */
    const MapGate *gates;           /* may be NULL */
    int gate_count;
} WorldDef;

int worlds_count(void);
const WorldDef *world_get(int index);   /* NULL when there is none */

/* The node a path from `node` leaves towards `dir` reaches, or MAP_NO_NODE. */
int world_neighbour(const WorldDef *world, int node, MapDir dir);

/*
 * The direction a path from (ax, ay) to (bx, by) leaves in: left or right when
 * it runs more across than up or down (a tie goes across), else up or down.
 */
MapDir map_dir_between(int ax, int ay, int bx, int by);

MapDir map_dir_opposite(MapDir dir);

/*
 * Whether the world is well made: at most MAP_MAX_NODES nodes inside the board,
 * every path between two different nodes that exist, no two paths leaving a
 * node the same way, no stage on two nodes, and every gate on a node that exists
 * for a stage that does. When `stages` is not NULL every
 * node's stage must be one of its.
 */
bool world_valid(const WorldDef *world, const StageList *stages);

/*
 * Whether `node` counts as finished for opening what lies beyond it: a
 * crossing always does, a stage once it is cleared.
 */
bool world_node_done(const WorldDef *world, const Progress *progress, int node);

/*
 * Works out which nodes can be walked to, into `open` (a node with gates needs each of their stages cleared as well as a road to it from a finished node) (MAP_MAX_NODES entries,
 * those past the world's last are false). Returns how many are open.
 */
int world_open_nodes(const WorldDef *world, const Progress *progress,
                     bool open[MAP_MAX_NODES]);

/* A path can be walked when both its ends are open and one of them is done. */
bool world_path_open(const WorldDef *world, const Progress *progress,
                     const bool open[MAP_MAX_NODES], int a, int b);

/*
 * Where a walker who has just come to `node` from `from` goes on without
 * stopping: if `node` is a bend (no stage, exactly two paths) the node at its
 * other end, else MAP_NO_NODE.
 */
int world_bend_onward(const WorldDef *world, int node, int from);

/* The node that carries `stage`, or MAP_NO_NODE. */
int world_node_of_stage(const WorldDef *world, int stage);

#endif /* BERNIE_WORLDS_H */
