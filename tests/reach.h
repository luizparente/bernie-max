/*
 * reach.[ch] - What can Bernie get to on a generated level? Every jump, steer, ledge, ladder, pipe and moving platform is tried with the game's own collision, and every ledge, pickup and
 * captive that nothing reaches is reported (the user, 2026-12-21: "places that are too high should have some blocks, or ladders, or something that let them go up there"). The bar is a
 * plain one: a single jump, and no puzzle solved (no bridge of light); only gates, curtains, cracked walls and levers count as open.
 */
#ifndef BERNIE_REACH_H
#define BERNIE_REACH_H

#include <stdio.h>

#include "world/levelgen.h"

typedef struct ReachReport {
    int ledges;             /* runs of ledge (planks, ice, ledges of light) nothing gets him on to */
    int platforms;          /* moving platforms nothing gets him on to */
    int pickups;            /* coins, charms, presents, captives and weapons he cannot touch */
    char first[160];        /* the first of them, in words */
} ReachReport;

/* Explores `level`. With `list` every one that fails is printed to it. */
ReachReport reach_level(const Level *level, FILE *list);

#endif /* BERNIE_REACH_H */
