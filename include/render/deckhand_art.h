/*
 * deckhand_art.[ch] - The trapped deckhands' hand-pixelled frames: a sailor (16 x 28, a striped shirt, a bandana, a worried face, tied up with rope; or free, cheering with both arms up, or waving with one),
 * the cargo net he hangs in (24 x 36: whole, or with strands snapped) and the heap of cord left on the deck. Four colourings (hair, skin, bandana, trousers) share the rows: only the key tables differ.
 */
#ifndef BERNIE_DECKHAND_ART_H
#define BERNIE_DECKHAND_ART_H

#include "render/shape_art.h"
#include "render/wreck_art.h"

#define DECKHAND_COLOURINGS 4

extern const ShapeArt art_sailor_trapped;
extern const ShapeArt art_sailor_free_a;
extern const ShapeArt art_sailor_free_b;
extern const ShapeArt art_net_whole;
extern const ShapeArt art_net_torn;
extern const ShapeArt art_remnants;
extern const WreckKey *const k_deckhand_keys[DECKHAND_COLOURINGS];

#endif /* BERNIE_DECKHAND_ART_H */
