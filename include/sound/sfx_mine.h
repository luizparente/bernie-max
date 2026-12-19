/*
 * sfx_mine.[ch] - What is heard in Abandoned Mine (the brief: "sound carries information: dripping, creaking timber, bat squeaks, gremlin scratching"): the Coal Gremlins' scrabble, hiss and squeal, the Swoopers'
 * squeak, dive, flap, perch and squeal, the Stone Golems' plod, hum, slam, clink, crack and crumble, the rock that creaks, patters, drops, lands and rolls, the water that drips somewhere in the dark (at
 * random, near him), the rails the cart crosses, the Miner's Torch's flame (thrown, landing, streaming, burning a foe). Listens only (sfx.h); the creatures' freezes sound in sfx_ice.c with every other's.
 */
#ifndef BERNIE_SFX_MINE_H
#define BERNIE_SFX_MINE_H

#include "sound/sfx.h"

/* The ticks between one drip and the next are drawn between these (a drip is heard within SFX_DRIP_REACH_PX of him). */
#define SFX_DRIP_GAP_MIN_TICKS 80
#define SFX_DRIP_GAP_MAX_TICKS 300
#define SFX_DRIP_REACH_PX      140.0f

void sfx_observe_mine(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_MINE_H */
