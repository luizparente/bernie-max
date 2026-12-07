/*
 * progress.h - What the player has achieved: which stages are cleared, and
 * where on the map he last played.
 *
 * Plain data, indexed by a stage's position in its StageList. It is what the
 * save file keeps (savefile.h) and what decides which nodes of a world map can
 * be walked to (worlds.h).
 */
#ifndef BERNIE_PROGRESS_H
#define BERNIE_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

enum {
    PROGRESS_MAX_STAGES = 64    /* one bit each in `cleared` */
};

typedef struct Progress {
    uint64_t cleared;           /* bit i: stage i has been finished */
    int last_stage;             /* the stage played last, or -1: where Bernie waits */
} Progress;

void progress_init(Progress *progress);

/* False for a stage outside 0..PROGRESS_MAX_STAGES-1. */
bool progress_cleared(const Progress *progress, int stage);

/* Marks `stage` cleared and remembers it as the last one played. */
void progress_clear_stage(Progress *progress, int stage);

int progress_cleared_count(const Progress *progress);

#endif /* BERNIE_PROGRESS_H */
