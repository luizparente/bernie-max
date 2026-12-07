/*
 * fx_emit.[ch] - Spawning particles: one, a dust puff, a burst. Shared by
 *   every observer.
 */
#ifndef BERNIE_FX_EMIT_H
#define BERNIE_FX_EMIT_H

#include "presentation/fx.h"

void fx_emit(Fx *fx, ParticleKind kind, Tint tint, Vec2 pos, Vec2 vel,
             float life);

Vec2 fx_vec2(float x, float y);

/* A fan of snow dust rolling away from `feet` along the ground. */
void fx_emit_dust(Fx *fx, Vec2 feet, int count, float spread, float lift);

/* A radial burst of `count` pieces at `at`. */
void fx_emit_burst(Fx *fx, ParticleKind kind, const Tint *tints,
                   int tint_count, Vec2 at, int count, float speed,
                   float life);

Vec2 fx_player_feet(const Player *player);

#endif /* BERNIE_FX_EMIT_H */
