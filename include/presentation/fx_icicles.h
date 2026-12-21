/*
 * fx_icicles.[ch] - An icicle cluster that falls from the rock and hits the floor BLOWS UP IN PIECES (the user, 2026-12-18: "make the ice stakes blow up in pieces when they
 * fall from the ceiling"): a fan of ice splinters (PARTICLE_SHARD) thrown up and out from where its tip struck, which tumble and fall, a puff of snow dust at the impact, and
 * a glint. The same for Blizzard Pass's clusters, the Icebound Wreck's yardarm clusters and Arctic Falls' overhangs (all an IcicleField). Read-only (fx.h).
 */
#ifndef BERNIE_FX_ICICLES_H
#define BERNIE_FX_ICICLES_H

#include "presentation/fx.h"

/* How many splinters one cluster breaks into, and how fast the fastest leaves the floor (px/s). */
#define FX_ICICLE_SHARDS      22
#define FX_ICICLE_SHARD_SPEED 190.0f

void fx_observe_icicles(Fx *fx, const Game *game);

#endif /* BERNIE_FX_ICICLES_H */
