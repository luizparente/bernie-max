/*
 * scarf.h - A scarf: a short chain of links hung from a tie point and dragged
 * through the air.
 *
 * Presentation only, with no SDL. Bernie's scarf and every snowman's are this
 * same chain, so they all hang, trail and ripple in the same way; the caller
 * decides where the tie point is, how hard it flutters and what pushes it.
 */
#ifndef BERNIE_SCARF_H
#define BERNIE_SCARF_H

#include "core/geometry.h"

typedef struct ScarfNode {
    Vec2 pos;           /* world pixels */
    Vec2 prev;          /* last tick's position (Verlet integration) */
} ScarfNode;

#define SCARF_SPACING   1.9f    /* px between links */

/* Hangs the chain straight down from `anchor`, at rest. */
void scarf_hang(ScarfNode *nodes, int count, Vec2 anchor);

/*
 * One tick: node 0 is pinned to `anchor`, the rest drag behind it, sag under
 * their own weight, ripple (`flutter` px/tick^2, at a beat of `time` seconds)
 * and are pushed sideways by `push_x` px/tick^2 (more toward the tip). The
 * links keep their spacing.
 */
void scarf_step(ScarfNode *nodes, int count, Vec2 anchor, float flutter,
                float time, float push_x);

#endif /* BERNIE_SCARF_H */
