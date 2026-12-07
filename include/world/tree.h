/*
 * tree.h - Snowy pine trees standing on the ground.
 *
 * Pure scenery: they never block anyone. Each one is random: whether there is
 * one at all (a level has its own density), where, how tall (TREE_SIZES steps
 * from TREE_MIN_HEIGHT to TREE_MAX_HEIGHT, so some are much taller than
 * Bernie and some only a little), which of TREE_LOOKS patterns of snow and
 * boughs it wears, which way it is mirrored, and whether Bernie walks in front
 * of it or behind it. All of that depends only on the level's seed, from a
 * random stream of its own, so trees never change a level's tiles and a level
 * always has the same ones. No SDL in here: the renderer and the sprite
 * painter ask for the sizes.
 */
#ifndef BERNIE_TREE_H
#define BERNIE_TREE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/tilemap.h"
#include "core/tuning.h"

typedef struct Tree {
    bool active;
    Vec2 base;          /* where the trunk meets the snow: x is its middle */
    int size;           /* 0 (shortest) .. TREE_SIZES - 1 (tallest) */
    int look;           /* 0 .. TREE_LOOKS - 1: which snow and bough pattern */
    bool mirrored;      /* drawn flipped, for more variety */
    bool in_front;      /* drawn in front of Bernie: he walks behind it (else it
                         * is drawn behind him: he walks in front of it) */
} Tree;

typedef struct TreeField {
    Tree items[MAX_TREES];
} TreeField;

void trees_clear(TreeField *trees);

/* How tall and how wide (at the lowest boughs) a tree of size step `size` is,
 * in whole pixels; `size` is clamped to 0 .. TREE_SIZES - 1. */
int tree_height(int size);
int tree_width(int size);

/*
 * Plants trees in `map` between columns `first_col` and `last_col`, from
 * `seed`. A tree needs flat snowy ground three tiles wide with open air above
 * it as high as the tree is (so none stands under a floating platform), and
 * trees are spaced irregularly: the gap is random, scaled by a density drawn
 * once for the level, and now and then the next one stands close by. Returns
 * how many were planted.
 */
int trees_place(TreeField *trees, const TileMap *map, uint32_t seed,
                int first_col, int last_col);

/* Plants one tree by hand (tests, shots). False when the field is full. */
bool trees_add(TreeField *trees, Vec2 base, int size, int look, bool mirrored,
               bool in_front);

int trees_count(const TreeField *trees);

#endif /* BERNIE_TREE_H */
