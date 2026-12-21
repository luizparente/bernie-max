/*
 * stage.h - The stages of the game: the levels a player can choose to play.
 *
 * A stage is a *kind of level*: a name, a difficulty and (later) a theme. It is
 * NOT one fixed level: the game's promise is a map that feels familiar but is new
 * with every play, so each time a stage is entered the caller rolls a fresh seed
 * and the generator (levelgen.h, a pure function of seed and parameters) builds a
 * different level from the same construction elements. The seed is therefore an
 * argument of game_init_stage, never a field here.
 *
 * The table lives in stage.c. A new stage is one more row there, and one more
 * node on the map of its world (worlds.h). The `key` is what the save file
 * stores (savefile.h), so it must never change once a stage has shipped; the
 * stage's position in the table may.
 *
 * The map shows every planned stage from the start; those whose level has not
 * been made yet are `coming_soon`: Bernie can walk to them, the caption says so,
 * and choosing one does nothing. Building a stage is giving its row a difficulty
 * (and later a theme) and dropping the flag.
 *
 * A stage carries its theme (levelgen.h): the generator builds a forest or a cave
 * from it, and the renderer dresses what was built (the cave's rock, lava and
 * backdrop).
 */
#ifndef BERNIE_STAGE_H
#define BERNIE_STAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "world/levelgen.h"

typedef struct Stage {
    const char *key;        /* stable id for the save file: "frozen-forest" */
    const char *name;       /* what the map calls it, in the font's capitals */
    float difficulty;       /* 0 gentle .. 1 demanding: the level parameters of every play */
    bool coming_soon;       /* on the map, but its level is not built yet: it cannot be entered */
    LevelTheme theme;       /* what its levels are made of: the forest, or the cave (zero: the forest) */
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

/*
 * The stage that is played right after `stage` is cleared (the user, 2026-12-11: "upon finishing one stage, the player should immediately start the next one"):
 * the next row of the list when its level is built and chained (not `unlinked`), NULL when `stage` is the last one that is (the map shows then) or is NULL / not in the list.
 */
const Stage *stage_next(const StageList *list, const Stage *stage);

/*
 * Is `stage` built and playable (`--stage KEY`, the map) but not yet placed in the chain of stages (the user, 2026-12-20, about Arctic Falls: "do not hook this stage at the end of any
 * existing ones yet. I'll tell you later where it goes")? Clearing the stage before it then does not start it (stage_next skips it); a list that has none answers false.
 */
bool stage_unlinked(const Stage *stage);

/* The generator parameters of a stage. */
LevelParams stage_params(const Stage *stage);

#endif /* BERNIE_STAGE_H */
