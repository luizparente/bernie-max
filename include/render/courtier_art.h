/*
 * courtier_art.[ch] - The Frost Courtier's drawings: six of the gliding stride, three of the bow, three of the raised arm, five of the pirouette, two struck. Facing right, feet on the bottom row, its middle at column COURTIER_ART_MID; three coats (lilac, silver, pale blue).
 */
#ifndef BERNIE_COURTIER_ART_H
#define BERNIE_COURTIER_ART_H

#include "render/shape_art.h"

#define COURTIER_ART_W   58
#define COURTIER_ART_H   66
#define COURTIER_ART_MID 29
#define COURTIER_ART_FRAMES 19
#define COURTIER_ART_VARIANTS 3

extern const ShapeArt art_courtier[COURTIER_ART_FRAMES];
extern const WreckKey k_courtier_keys[COURTIER_ART_VARIANTS][42];

#endif /* BERNIE_COURTIER_ART_H */
