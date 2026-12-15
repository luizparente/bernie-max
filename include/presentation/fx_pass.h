/*
 * fx_pass.[ch] - Blizzard Pass's effects: the spray a giant snowball throws as it comes in, bursts and lands; icicle shards; the silver sparks of the bell's ring and where it strikes;
 * the chips of a ledge that gives way; the bones that fly when a skeleton is struck; and a plume of snow dust whenever a gust blows a snowdrift loose at his feet. Read-only
 * (fx.h); the snow itself, slanted into his face, is fx_flakes.
 */
#ifndef BERNIE_FX_PASS_H
#define BERNIE_FX_PASS_H

#include "presentation/fx.h"

void fx_observe_pass(Fx *fx, const Game *game);

#endif /* BERNIE_FX_PASS_H */
