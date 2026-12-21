/*
 * walrus_art.[ch] - The Walrus Bruiser's hand-pixelled frames: a heavy brown walrus with a whiskered muzzle pad and two long ivory tusks. Every pose is its own drawing (nothing is stretched, sheared or
 * squashed at run time): two plodding steps, up on its flippers to bellow, the slam, and reeling from a blow. Facing right; each frame is WALRUS_ART_W x WALRUS_ART_H px with the figure's middle at column
 * WALRUS_ART_MID and its belly on the bottom row. Two hides (variant 0, 1). Generated once from a preview tool and kept as data.
 */
#ifndef BERNIE_WALRUS_ART_H
#define BERNIE_WALRUS_ART_H

#include "render/shape_art.h"

#define WALRUS_ART_W   56
#define WALRUS_ART_H   40
#define WALRUS_ART_MID 26

extern const ShapeArt art_walrus_plod_a;
extern const ShapeArt art_walrus_plod_b;
extern const ShapeArt art_walrus_rear;
extern const ShapeArt art_walrus_slam;
extern const ShapeArt art_walrus_stun;
extern const WreckKey k_walrus_keys_0[];
extern const WreckKey k_walrus_keys_1[];

#endif /* BERNIE_WALRUS_ART_H */
