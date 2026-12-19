/*
 * parrot_art.[ch] - The Spectral Parrot's hand-pixelled frames, facing right: perched (two head-bob frames), flying (wings up, level, down) and diving with its wings swept back; each with the beak shut
 * ([0]) and gaping for the squawk ([1]). Mint-white feathers with teal wings, a hooked yellow beak, a glowing green eye.
 */
#ifndef BERNIE_PARROT_ART_H
#define BERNIE_PARROT_ART_H

#include "render/shape_art.h"
#include "render/wreck_art.h"

typedef enum ParrotFrame {
    PARROT_FRAME_PERCH_A,
    PARROT_FRAME_PERCH_B,
    PARROT_FRAME_FLY_UP,
    PARROT_FRAME_FLY_MID,
    PARROT_FRAME_FLY_DOWN,
    PARROT_FRAME_DIVE,
    PARROT_FRAMES
} ParrotFrame;

extern const ShapeArt art_parrot[PARROT_FRAMES][2];
extern const WreckKey k_parrot_keys[];

#endif /* BERNIE_PARROT_ART_H */
