/*
 * bow_art.[ch] - The Ghost Bow, hand-pixelled (the user, 2026-12-18, instead of the grappling hook): the pickup (24 x 26: the bow upright, string on the left, an arrow laid across it), the bow in
 * his hand (10 x 18) and the arrow in flight (18 x 5, nock at the left, head at the right). Wood with a ghostly green glow in the nocks, the grip, the fletching and the head. Rows of characters with
 * one key table (wreck_art.h); '.' is clear.
 */
#ifndef BERNIE_BOW_ART_H
#define BERNIE_BOW_ART_H

#include "render/shape_art.h"

extern const ShapeArt art_bow_pickup;
extern const ShapeArt art_bow_held;
extern const ShapeArt art_bow_arrow;
extern const WreckKey k_bow_keys[];

#endif /* BERNIE_BOW_ART_H */
