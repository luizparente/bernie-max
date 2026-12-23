/*
 * reindeer_art.[ch] - A reindeer's hand-pixelled parts: its head, big eyes, ears, branched antlers, tail, chest ruff, harness bells and hooves, facing right; `far` is the same
 * pixels in the back row's shadow.
 */
#ifndef BERNIE_REINDEER_ART_H
#define BERNIE_REINDEER_ART_H

#include <stdbool.h>

#include "render/draw_toon.h"

typedef enum ReindeerPart {
    REINDEER_HEAD,
    REINDEER_EYE_OPEN,
    REINDEER_EYE_BLINK,
    REINDEER_EYE_MERRY,
    REINDEER_EAR_UP,
    REINDEER_EAR_BACK,
    REINDEER_ANTLER,
    REINDEER_ANTLER_FAR,
    REINDEER_TAIL,
    REINDEER_BIB,
    REINDEER_BELL,
    REINDEER_HOOF,
    REINDEER_RED_NOSE,      /* Rudolph's, over the head's own */
    REINDEER_PART_COUNT
} ReindeerPart;

/* The part to stamp; NULL for a part that does not exist. */
const ToonStamp *reindeer_art(ReindeerPart part, bool far);

#endif /* BERNIE_REINDEER_ART_H */
