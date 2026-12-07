/*
 * stage.h - The stages of the game: the levels a player can choose to play.
 *
 * A stage is a *name for one level*: a fixed seed and a difficulty, so that it
 * is the same level every time it is played (levelgen.h makes a level a pure
 * function of both). The generated "endless" mode, where every level is a new
 * random one, does not use stages at all.
 *
 * The table lives in stage.c. A new stage is one more row there, and one more
 * node on the map of its world (worlds.h). The `key` is what the save file
 * stores (savefile.h), so it must never change once a stage has shipped; the
 * stage's position in the table may.
 *
 * Later a stage will also carry its theme (the cave's tiles, backdrop and
 * music); the generator and the renderer will read it from here.
 */
#ifndef BERNIE_STAGE_H
#define BERNIE_STAGE_H

#include <stdint.h>

#include "world/levelgen.h"

typedef struct Stage {
    const char *key;        /* stable id for the save file: "frozen-forest" */
    const char *name;       /* what the map calls it, in the font's capitals */
    uint32_t seed;          /* the level is built from this... */
    float difficulty;       /* ...and this (0 gentle .. 1 demanding) */
} Stage;

/* A table of stages: the real one, or any other (tests make their own). */
typedef struct StageList {
    const Stage *stages;
    int count;
} StageList;

/* The game's stages, in the order they are numbered on the map. */
StageList stage_list(void);

/* The stage at `index` of `list`, or NULL when there is none. */
const Stage *stage_at(const StageList *list, int index);

/* Its index in `list` for a save-file key, or -1. */
int stage_find(const StageList *list, const char *key);

/* The generator parameters of a stage. */
LevelParams stage_params(const Stage *stage);

#endif /* BERNIE_STAGE_H */
