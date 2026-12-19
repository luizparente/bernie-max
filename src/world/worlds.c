#include "world/worlds.h"

#include <stdlib.h>

/*
 * World 1, the north pole: all twenty planned stages (stage.c), laid out as an
 * island to walk round. Stage numbers below are the 1-based ones the map shows.
 *
 *   - the south coast, west to east: 1 Frozen Forest, 2 Ember Caverns, 3 Glimmer
 *     Lake, 4 Aurora Ridge (the user, 2026-12-10: next after the lake, Blizzard
 *     Pass later), 5 Gingerbread Village, then a fork: straight on to 7 Blizzard
 *     Pass or up and over 6 Elf Workshop (two bends), the two meeting again at
 *     7; 8 Abandoned Mine is the south-east corner (the user, 2026-12-18: the Mine comes next after the Pass, then the Wreck);
 *   - the east coast, going up: 9 Icebound Wreck, 10 Glacier Slide, 11 Reindeer
 *     Stables, 12 Snow Fort in the corner;
 *   - the north coast, east to west: 13 Frozen Falls, 14 Clocktower, 15 Hot
 *     Springs, 16 Snow Queen's Halls, 17 Cloud Run, 18 Midnight Churchyard;
 *   - the west coast, down to 19 Krampus Keep, where a road with two bends runs
 *     inland to 20 Santa's Cell in the middle of the island.
 *
 * A node with no stage is a bend: Bernie walks through it without stopping
 * (worldmap.c). Columns sit 35 px apart from x 22, rows 29 px apart from y 56,
 * so every path leaves its nodes along one clear axis (world_valid).
 */
#define N(stage, x, y) { (stage), (x), (y) }
#define BEND MAP_NO_STAGE

static const MapNode k_nodes_north_pole[] = {
    N(0, 22, 172),      /*  0: 1 Frozen Forest */
    N(1, 57, 172),      /*  1: 2 Ember Caverns */
    N(2, 92, 172),      /*  2: 3 Glimmer Lake */
    N(3, 127, 172),     /*  3: 4 Aurora Ridge */
    N(4, 162, 172),     /*  4: 5 Gingerbread Village */
    N(BEND, 127, 143),  /*  5: the way over the top of 5, up from 4... */
    N(5, 162, 143),     /*  6: 6 Elf Workshop */
    N(BEND, 197, 143),  /*  7: ...and down to 7 */
    N(6, 197, 172),     /*  8: 7 Blizzard Pass */
    N(7, 232, 172),     /*  9: 8 Abandoned Mine (stage.c's eighth row since 2026-12-18) */
    N(8, 232, 143),     /* 10: 9 Icebound Wreck */
    N(9, 232, 114),     /* 11: 10 Glacier Slide */
    N(10, 232, 85),     /* 12: 11 Reindeer Stables */
    N(11, 232, 56),     /* 13: 12 Snow Fort */
    N(12, 197, 56),     /* 14: 13 Frozen Falls */
    N(13, 162, 56),     /* 15: 14 Clocktower */
    N(14, 127, 56),     /* 16: 15 Hot Springs */
    N(15, 92, 56),      /* 17: 16 Snow Queen's Halls */
    N(16, 57, 56),      /* 18: 17 Cloud Run */
    N(17, 22, 56),      /* 19: 18 Midnight Churchyard */
    N(18, 22, 108),     /* 20: 19 Krampus Keep */
    N(BEND, 64, 108),   /* 21: the road inland... */
    N(BEND, 64, 94),    /* 22: ...with a kink in it... */
    N(19, 127, 94),     /* 23: 20 Santa's Cell */
};

static const MapPath k_paths_north_pole[] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 3, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 },
    { 4, 8 }, { 8, 9 }, { 9, 10 }, { 10, 11 }, { 11, 12 }, { 12, 13 }, { 13, 14 },
    { 14, 15 }, { 15, 16 }, { 16, 17 }, { 17, 18 }, { 18, 19 }, { 19, 20 },
    { 20, 21 }, { 21, 22 }, { 22, 23 },
};

/* 7 Blizzard Pass lies on two roads, the village's and the workshop's, and opens only when BOTH stages are cleared (the user, 2026-12-14). */
static const MapGate k_gates_north_pole[] = {
    { 8, 4 },           /* the pass needs 5 Gingerbread Village... */
    { 8, 5 },           /* ...and 6 Elf Workshop */
};

static const WorldDef k_worlds[] = {
    { "north-pole", "NORTH POLE",
      k_nodes_north_pole, (int)(sizeof k_nodes_north_pole / sizeof k_nodes_north_pole[0]),
      k_paths_north_pole, (int)(sizeof k_paths_north_pole / sizeof k_paths_north_pole[0]), 0,
      k_gates_north_pole, (int)(sizeof k_gates_north_pole / sizeof k_gates_north_pole[0]) },
};

int worlds_count(void)
{
    return (int)(sizeof k_worlds / sizeof k_worlds[0]);
}

const WorldDef *world_get(int index)
{
    return index >= 0 && index < worlds_count() ? &k_worlds[index] : NULL;
}

MapDir map_dir_between(int ax, int ay, int bx, int by)
{
    const int dx = bx - ax;
    const int dy = by - ay;
    if (abs(dx) >= abs(dy)) {
        return dx < 0 ? MAP_DIR_LEFT : MAP_DIR_RIGHT;
    }
    return dy < 0 ? MAP_DIR_UP : MAP_DIR_DOWN;
}

MapDir map_dir_opposite(MapDir dir)
{
    switch (dir) {
    case MAP_DIR_UP:
        return MAP_DIR_DOWN;
    case MAP_DIR_DOWN:
        return MAP_DIR_UP;
    case MAP_DIR_LEFT:
        return MAP_DIR_RIGHT;
    case MAP_DIR_RIGHT:
    default:
        return MAP_DIR_LEFT;
    }
}

int world_neighbour(const WorldDef *world, int node, MapDir dir)
{
    if (node < 0 || node >= world->node_count) {
        return MAP_NO_NODE;
    }
    const MapNode *from = &world->nodes[node];
    for (int i = 0; i < world->path_count; i++) {
        const MapPath *path = &world->paths[i];
        const int other = path->a == node ? path->b : (path->b == node ? path->a : -1);
        if (other < 0 || other >= world->node_count || other == node) {
            continue;
        }
        const MapNode *to = &world->nodes[other];
        if (map_dir_between(from->x, from->y, to->x, to->y) == dir) {
            return other;
        }
    }
    return MAP_NO_NODE;
}

bool world_valid(const WorldDef *world, const StageList *stages)
{
    if (world->node_count < 1 || world->node_count > MAP_MAX_NODES ||
        world->start < 0 || world->start >= world->node_count) {
        return false;
    }
    for (int i = 0; i < world->node_count; i++) {
        const MapNode *node = &world->nodes[i];
        if (node->x < MAP_NODE_SIDE || node->x > MAP_BOARD_W - MAP_NODE_SIDE ||
            node->y < MAP_NODE_TOP || node->y > MAP_NODE_BOTTOM) {
            return false;
        }
        if (node->stage != MAP_NO_STAGE) {
            if (node->stage < 0 || (stages != NULL && node->stage >= stages->count)) {
                return false;
            }
            for (int j = i + 1; j < world->node_count; j++) {
                if (world->nodes[j].stage == node->stage) {
                    return false;               /* one stage, two places */
                }
            }
        }
    }
    for (int i = 0; i < world->gate_count; i++) {
        const MapGate *gate = &world->gates[i];
        if (gate->node < 0 || gate->node >= world->node_count || gate->stage < 0 || (stages != NULL && gate->stage >= stages->count)) {
            return false;
        }
    }
    for (int i = 0; i < world->path_count; i++) {
        const MapPath *path = &world->paths[i];
        if (path->a < 0 || path->a >= world->node_count ||
            path->b < 0 || path->b >= world->node_count || path->a == path->b) {
            return false;
        }
    }
    for (int node = 0; node < world->node_count; node++) {
        int leaving[MAP_DIR_COUNT] = { 0 };
        for (int i = 0; i < world->path_count; i++) {
            const MapPath *path = &world->paths[i];
            const int other = path->a == node ? path->b : (path->b == node ? path->a : -1);
            if (other < 0) {
                continue;
            }
            const MapDir dir = map_dir_between(world->nodes[node].x, world->nodes[node].y,
                                               world->nodes[other].x, world->nodes[other].y);
            if (++leaving[dir] > 1) {
                return false;                   /* two paths the same way: which one? */
            }
        }
    }
    return true;
}

bool world_node_done(const WorldDef *world, const Progress *progress, int node)
{
    if (node < 0 || node >= world->node_count) {
        return false;
    }
    const int stage = world->nodes[node].stage;
    return stage == MAP_NO_STAGE || progress_cleared(progress, stage);
}

/* Are all the gates on `node` met? */
static bool gates_met(const WorldDef *world, const Progress *progress, int node)
{
    for (int i = 0; i < world->gate_count; i++) {
        if (world->gates[i].node == node && !progress_cleared(progress, world->gates[i].stage)) {
            return false;
        }
    }
    return true;
}

int world_open_nodes(const WorldDef *world, const Progress *progress,
                     bool open[MAP_MAX_NODES])
{
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        open[i] = false;
    }
    if (world->start < 0 || world->start >= world->node_count ||
        world->node_count > MAP_MAX_NODES) {
        return 0;
    }
    int queue[MAP_MAX_NODES];
    int head = 0;
    int tail = 0;
    int count = 1;
    open[world->start] = true;
    queue[tail++] = world->start;
    while (head < tail) {
        const int node = queue[head++];
        if (!world_node_done(world, progress, node)) {
            continue;                           /* what lies beyond waits for it */
        }
        for (int dir = 0; dir < MAP_DIR_COUNT; dir++) {
            const int next = world_neighbour(world, node, (MapDir)dir);
            if (next != MAP_NO_NODE && !open[next] && gates_met(world, progress, next)) {
                open[next] = true;
                count++;
                queue[tail++] = next;
            }
        }
    }
    return count;
}

bool world_path_open(const WorldDef *world, const Progress *progress,
                     const bool open[MAP_MAX_NODES], int a, int b)
{
    return a >= 0 && b >= 0 && a < world->node_count && b < world->node_count &&
           open[a] && open[b] &&
           (world_node_done(world, progress, a) || world_node_done(world, progress, b));
}

int world_node_of_stage(const WorldDef *world, int stage)
{
    for (int i = 0; i < world->node_count; i++) {
        if (world->nodes[i].stage == stage && stage != MAP_NO_STAGE) {
            return i;
        }
    }
    return MAP_NO_NODE;
}

int world_bend_onward(const WorldDef *world, int node, int from)
{
    if (node < 0 || node >= world->node_count || world->nodes[node].stage != MAP_NO_STAGE) {
        return MAP_NO_NODE;
    }
    int count = 0;
    int onward = MAP_NO_NODE;
    for (int i = 0; i < world->path_count; i++) {
        const MapPath *path = &world->paths[i];
        const int other = path->a == node ? path->b : (path->b == node ? path->a : -1);
        if (other < 0) {
            continue;
        }
        count++;
        if (other != from) {
            onward = other;
        }
    }
    return count == 2 ? onward : MAP_NO_NODE;
}
