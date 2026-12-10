/*
 * map_scenery.[ch] - What stands where on the world map.
 */
#include "render/map_scenery.h"

#include <stdlib.h>
#include <string.h>

/* The north pole's scenery. Each stage's landmark first, then what fills the gaps. */
static const MapPlacement k_north_pole[] = {
    /* 1 Frozen Forest: pines round the start */
    { MAP_PROP_PINE_LARGE, 9, 162 }, { MAP_PROP_PINE_SMALL, 19, 150 },
    { MAP_PROP_PINE_LARGE, 34, 160 }, { MAP_PROP_PINE_SMALL, 41, 150 },
    { MAP_PROP_PINE_SMALL, 10, 142 },
    /* 2 Ember Caverns */
    { MAP_PROP_CAVE, 57, 160 }, { MAP_PROP_CRYSTAL, 42, 164 }, { MAP_PROP_CRYSTAL, 71, 160 },
    /* 3 Glimmer Lake: rocks on its shore */
    { MAP_PROP_ROCKS, 70, 150 }, { MAP_PROP_ROCKS, 121, 150 },
    /* 4 Aurora Ridge: a pair of high peaks with a cloud drifting between them (it is flown over, not walked) */
    { MAP_PROP_MOUNTAIN_SMALL, 112, 160 }, { MAP_PROP_MOUNTAIN_SMALL, 143, 161 }, { MAP_PROP_CLOUD, 127, 150 },
    /* 5 Gingerbread Village */
    { MAP_PROP_HOUSE, 143, 164 }, { MAP_PROP_HOUSE, 181, 164 }, { MAP_PROP_CANDY_POLE, 131, 164 },
    { MAP_PROP_CANDY_POLE, 187, 154 }, { MAP_PROP_PRESENT, 175, 158 }, { MAP_PROP_PRESENT, 123, 162 },
    /* 7 Blizzard Pass: a peak between the roads */
    { MAP_PROP_MOUNTAIN_SMALL, 180, 162 }, { MAP_PROP_MOUNTAIN_SMALL, 214, 161 },
    /* 6 Elf Workshop */
    { MAP_PROP_WORKSHOP, 162, 131 },
    /* 8 Icebound Wreck, frozen in the sea off the south-east coast */
    { MAP_PROP_WRECK, 206, 196 },
    /* 9 Abandoned Mine, 10 Glacier Slide, 11 Reindeer Stables, 12 Snow Fort */
    { MAP_PROP_MINE, 214, 131 }, { MAP_PROP_GLACIER, 213, 112 }, { MAP_PROP_BARN, 211, 93 },
    { MAP_PROP_FORT, 226, 47 },
    /* 13 Frozen Falls, 14 Clocktower, 15 Hot Springs, 16 Snow Queen's Halls, 17 Cloud Run */
    { MAP_PROP_FALLS, 197, 45 }, { MAP_PROP_CLOCKTOWER, 162, 48 }, { MAP_PROP_SPRING, 127, 48 },
    { MAP_PROP_PALACE, 92, 48 }, { MAP_PROP_CLOUD, 57, 44 }, { MAP_PROP_CLOUD, 30, 20 },
    { MAP_PROP_CLOUD, 212, 18 },
    /* 18 Midnight Churchyard */
    { MAP_PROP_DEAD_TREE, 22, 47 }, { MAP_PROP_DEAD_TREE, 10, 68 }, { MAP_PROP_DEAD_TREE, 48, 64 },
    { MAP_PROP_GRAVE, 38, 70 }, { MAP_PROP_GRAVE, 46, 78 }, { MAP_PROP_GRAVE, 37, 85 },
    { MAP_PROP_GRAVE, 10, 80 },
    /* 19 Krampus Keep */
    { MAP_PROP_KEEP, 30, 140 },
    /* 20 Santa's Cell, on the mountains in the middle */
    { MAP_PROP_TOWER, 127, 97 }, { MAP_PROP_MOUNTAIN_LARGE, 158, 104 },
    { MAP_PROP_MOUNTAIN_SMALL, 186, 100 },
    /* filling the gaps */
    { MAP_PROP_MOUND, 75, 70 }, { MAP_PROP_MOUND, 104, 74 }, { MAP_PROP_MOUND, 80, 84 },
    { MAP_PROP_MOUND, 140, 122 }, { MAP_PROP_MOUND, 186, 124 },
    { MAP_PROP_PINE_LARGE, 70, 66 }, { MAP_PROP_PINE_SMALL, 112, 66 },
    { MAP_PROP_PINE_SMALL, 140, 72 }, { MAP_PROP_PINE_LARGE, 176, 70 },
    { MAP_PROP_PINE_SMALL, 198, 72 }, { MAP_PROP_PINE_SMALL, 168, 74 },
    { MAP_PROP_CRYSTAL, 112, 86 }, { MAP_PROP_PINE_SMALL, 50, 126 },
    { MAP_PROP_PINE_LARGE, 84, 112 }, { MAP_PROP_PINE_SMALL, 94, 106 }, { MAP_PROP_PINE_LARGE, 102, 114 },
    { MAP_PROP_PINE_SMALL, 74, 120 }, { MAP_PROP_PINE_SMALL, 150, 116 }, { MAP_PROP_PINE_LARGE, 198, 118 },
    { MAP_PROP_MOUND, 118, 126 }, { MAP_PROP_PINE_SMALL, 128, 120 }, { MAP_PROP_ROCKS, 172, 126 },
    { MAP_PROP_PINE_SMALL, 238, 100 }, { MAP_PROP_PINE_SMALL, 241, 132 }, { MAP_PROP_MOUND, 244, 70 },
};

#define NODE_HALF_W 8           /* a node's marker, and Bernie on it */
#define NODE_UP 4
#define NODE_DOWN 5
#define OWN_REACH 8             /* a node this far below a prop's foot is its own */
#define CLEARANCE 3             /* px a prop keeps from a road or a marker */

typedef struct Box {
    int x0;
    int y0;
    int x1;
    int y1;
} Box;

static bool boxes_meet(Box a, Box b)
{
    return a.x0 <= b.x1 && b.x0 <= a.x1 && a.y0 <= b.y1 && b.y0 <= a.y1;
}

static bool segment_meets(Box box, int ax, int ay, int bx, int by)
{
    const int steps = abs(bx - ax) > abs(by - ay) ? abs(bx - ax) : abs(by - ay);
    for (int s = 0; s <= steps; s++) {
        const int x = steps == 0 ? ax : ax + (bx - ax) * s / steps;
        const int y = steps == 0 ? ay : ay + (by - ay) * s / steps;
        if (x >= box.x0 && x <= box.x1 && y >= box.y0 && y <= box.y1) {
            return true;
        }
    }
    return false;
}

static int by_foot(const void *a, const void *b)
{
    const MapPlacement *pa = a;
    const MapPlacement *pb = b;
    return pa->y != pb->y ? pa->y - pb->y : pa->x - pb->x;
}

int map_scenery_for(const WorldDef *world, const MapPropRect rects[MAP_PROP_COUNT],
                    MapPlacement out[MAP_SCENERY_MAX])
{
    if (strcmp(world->key, "north-pole") != 0) {
        return 0;
    }
    int count = 0;
    for (size_t i = 0; i < sizeof k_north_pole / sizeof k_north_pole[0] && count < MAP_SCENERY_MAX; i++) {
        const MapPlacement *place = &k_north_pole[i];
        const int w = rects[place->prop].w - 2;
        const int h = rects[place->prop].h - 2;
        /* The prop's body, grown by the clearance it keeps. */
        const Box body = { place->x - w / 2 - CLEARANCE, place->y - h - CLEARANCE,
                           place->x - w / 2 + w - 1 + CLEARANCE, place->y + CLEARANCE };
        int owned = MAP_NO_NODE;
        bool clear = true;
        for (int n = 0; n < world->node_count; n++) {
            const MapNode *node = &world->nodes[n];
            const Box marker = { node->x - NODE_HALF_W, node->y - NODE_UP,
                                 node->x + NODE_HALF_W, node->y + NODE_DOWN };
            /* Standing at the foot of the prop (or a little in front of it) is owning the node. */
            if (node->x >= body.x0 + CLEARANCE && node->x <= body.x1 - CLEARANCE &&
                node->y >= body.y0 + CLEARANCE && node->y <= place->y + OWN_REACH) {
                owned = n;                          /* it stands on this node: it belongs to it */
            } else if (node->stage != MAP_NO_STAGE && boxes_meet(body, marker)) {
                clear = false;
            }
        }
        for (int p = 0; p < world->path_count && clear; p++) {
            const MapPath *path = &world->paths[p];
            if (path->a == owned || path->b == owned) {
                continue;
            }
            const MapNode *a = &world->nodes[path->a];
            const MapNode *b = &world->nodes[path->b];
            if (segment_meets(body, a->x, a->y, b->x, b->y)) {
                clear = false;
            }
        }
        if (clear) {
            out[count++] = *place;
        }
    }
    qsort(out, (size_t)count, sizeof out[0], by_foot);
    return count;
}
