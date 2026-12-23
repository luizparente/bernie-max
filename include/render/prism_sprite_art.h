/*
 * prism_sprite_art.[ch] - The Prism Sprite's drawings: six of the orbit, three of the rising chime, four of the beam, two struck. Facing right, its core at the middle of the box.
 */
#ifndef BERNIE_PRISM_SPRITE_ART_H
#define BERNIE_PRISM_SPRITE_ART_H

#include "render/shape_art.h"

#define PRISM_SPRITE_ART_W   48
#define PRISM_SPRITE_ART_H   48
#define PRISM_SPRITE_ART_MID 24
#define PRISM_SPRITE_ART_FRAMES 15

extern const ShapeArt art_prism_sprite[PRISM_SPRITE_ART_FRAMES];
extern const WreckKey k_prism_sprite_keys[];

#endif /* BERNIE_PRISM_SPRITE_ART_H */
