/*
 * trooper_art.[ch] - The Frost Penguin Trooper's hand-pixelled frames (the forest penguin's navy coat, red eyes and orange beak under an olive tin helmet capped with snow). Every pose is its own drawing
 * (nothing is stretched, sheared or squashed at run time): two steps, the crouch before the slide, the belly-slide, and the dizzy stand. Facing right; each frame is TROOPER_ART_W x TROOPER_ART_H px with
 * the figure's middle at column TROOPER_ART_MID and its feet on the bottom row. Generated once from a preview tool and kept as data.
 */
#ifndef BERNIE_TROOPER_ART_H
#define BERNIE_TROOPER_ART_H

#include "render/shape_art.h"

#define TROOPER_ART_W   36
#define TROOPER_ART_H   27
#define TROOPER_ART_MID 14

extern const ShapeArt art_trooper_stand_a;
extern const ShapeArt art_trooper_stand_b;
extern const ShapeArt art_trooper_brace;
extern const ShapeArt art_trooper_slide;
extern const ShapeArt art_trooper_dizzy;
extern const WreckKey k_trooper_keys[];

#endif /* BERNIE_TROOPER_ART_H */
