#include "world/worlds.h"

#include <stdlib.h>

/*
 * World 1, the north pole. Today it has the one stage; the next stages are new
 * nodes here (and rows in stage.c), joined to this one by paths:
 *
 *     { 2, 176, 132 },             node 1: the cave
 *     ...  and in k_paths: { 0, 1 }
 */
static const MapNode k_nodes_north_pole[] = {
    { 0, 128, 132 },
};

static const WorldDef k_worlds[] = {
    { "north-pole", "NORTH POLE",
      k_nodes_north_pole, (int)(sizeof k_nodes_north_pole / sizeof k_nodes_north_pole[0]),
      NULL, 0, 0 },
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
            if (next != MAP_NO_NODE && !open[next]) {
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
