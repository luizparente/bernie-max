/*
 * zombie_art.[ch] - The Grave Crawler, pixel by pixel: the parts draw_zombie.c puts together (the stitched head, its jaws, mismatched eyes, torn jacket and clawed hands).
 * Each part knows where it sits: the trunk and tatters from the ground under its shoulders, the face from its neck, the hands from the wrist. All face right.
 */
#ifndef BERNIE_ZOMBIE_ART_H
#define BERNIE_ZOMBIE_ART_H

#include "render/draw_toon.h"

typedef enum ZombiePart {
    ZOMBIE_TATTERS,
    ZOMBIE_TRUNK,
    ZOMBIE_SKULL,
    ZOMBIE_JAW_SHUT,
    ZOMBIE_JAW_OPEN,
    ZOMBIE_JAW_GAPE,
    ZOMBIE_EYES,
    ZOMBIE_EYES_BLINK,
    ZOMBIE_BROW,
    ZOMBIE_NOSE,
    ZOMBIE_EAR,
    ZOMBIE_HAIR,
    ZOMBIE_HAND,
    ZOMBIE_HAND_FAR,
    ZOMBIE_HAND_UP,
    ZOMBIE_PART_COUNT
} ZombiePart;

/* The part to stamp; NULL for a part that does not exist. */
const ToonStamp *zombie_art(ZombiePart part);

#endif /* BERNIE_ZOMBIE_ART_H */
