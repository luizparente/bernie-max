/*
 * cannoneer_art.[ch] - The Frozen Cannoneer's hand-pixelled parts: the pirate gunner (28 x 36, feet on the bottom row, facing right; with the linstock raised, or reaching to the fuse) and the
 * deck cannon (28 x 22) on its carriage. Rows of characters with a key table (wreck_art.h); '.' is clear. Stamped into the shape canvas by draw_cannoneers (shape_art.h).
 */
#ifndef BERNIE_CANNONEER_ART_H
#define BERNIE_CANNONEER_ART_H

#include "render/shape_art.h"
#include "render/wreck_art.h"

extern const ShapeArt art_gunner_idle;
extern const ShapeArt art_gunner_fuse;
extern const ShapeArt art_cannon;
extern const WreckKey k_cannoneer_keys[];

#endif /* BERNIE_CANNONEER_ART_H */
