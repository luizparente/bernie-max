/*
 * fx_pass.[ch] - Blizzard Pass's effects (see fx_pass.h).
 */
#include "presentation/fx_pass.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

/* The blow that breaks a skeleton (render/skeleton_break.h paints the pieces): a burst of bone chips from its chest, the snow thrown up where it stood, and a white spark at the hit. */
static void skeleton_blow(Fx *fx, Vec2 feet, const Tint *bone, const Tint *snow, const Tint *silver)
{
    fx_emit_burst(fx, PARTICLE_FLECK, bone, 3, fx_vec2(feet.x, feet.y - 18.0f), 26, 190.0f, 0.9f);
    fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, feet, 8, 70.0f, 0.8f);
    fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, feet, 14, 110.0f, 0.7f);
    fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, fx_vec2(feet.x, feet.y - 20.0f), 8, 120.0f, 0.5f);
}

/* The pieces begin to leap back together: a cold shimmer where it lies. */
static void skeleton_knit(Fx *fx, Vec2 feet, const Tint *silver)
{
    fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, fx_vec2(feet.x, feet.y - 6.0f), 12, 60.0f, 0.8f);
}

void fx_wanderer_field(Fx *fx, const WandererField *field)
{
    static const Tint snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    static const Tint bone[3] = { TINT_FEATHER, TINT_SNOW, TINT_FEATHER };
    static const Tint silver[3] = { TINT_SNOW, TINT_ICE, TINT_MAGIC_GREEN };
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *w = &field->items[i];
        if (w->events & WANDERER_EVENT_STRUCK) {
            skeleton_blow(fx, fx_vec2(w->body.pos.x + w->body.size.x / 2.0f, w->body.pos.y + w->body.size.y), bone, snow, silver);
        }
        if (w->events & WANDERER_EVENT_RISE) {
            skeleton_knit(fx, fx_vec2(w->body.pos.x + w->body.size.x / 2.0f, w->body.pos.y + w->body.size.y), silver);
        }
    }
}

/* The staff's ring and its sparks, in any stage he carries it to. */
static void bell(Fx *fx, const Game *game)
{
    static const Tint silver[3] = { TINT_SNOW, TINT_ICE, TINT_MAGIC_GREEN };
    const BellRing *ring = &game->bell_ring;
    if (bell_ring_striking(ring)) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, fx_vec2(ring->origin.x + (float)ring->dir * ring->radius, ring->origin.y), 1, 30.0f, 0.5f);
    }
    if (ring->events & BELL_EVENT_RING) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, ring->origin, ring->events & BELL_EVENT_CHARGED ? 16 : 8, 60.0f, 0.7f);
    }
    if (ring->events & BELL_EVENT_HIT) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, fx_vec2(ring->origin.x + (float)ring->dir * ring->radius, ring->origin.y), 6, 70.0f, 0.5f);
    }
}

void fx_observe_pass(Fx *fx, const Game *game)
{
    bell(fx, game);
    if (!game->pass.present) {
        return;
    }
    static const Tint snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    static const Tint bone[3] = { TINT_FEATHER, TINT_SNOW, TINT_FEATHER };
    static const Tint silver[3] = { TINT_SNOW, TINT_ICE, TINT_MAGIC_GREEN };
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        const Snowball *ball = &game->pass.avalanche.items[i];
        if (!ball->active) {
            continue;
        }
        if (ball->events & SNOWBALL_EVENT_ENTER) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, ball->pos, 8, 70.0f, 0.7f);
        }
        if (ball->events & SNOWBALL_EVENT_BURST) {
            fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, ball->pos, 36, 190.0f, 1.0f);
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, ball->pos, 10, 90.0f, 1.1f);
            if (ball->bones) {
                fx_emit_burst(fx, PARTICLE_FLECK, bone, 3, ball->pos, 8, 150.0f, 1.0f);
            }
        }
        if (ball->events & (SNOWBALL_EVENT_LAND | SNOWBALL_EVENT_SLED)) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, fx_vec2(ball->pos.x, ball->pos.y + SNOWBALL_RADIUS_PX), 6, 60.0f, 0.6f);
        }
        if (ball->state == SNOWBALL_ROLLING && ((int)(game->pass.wind.time * 60.0f) % 6) == 0) {
            fx_emit_dust(fx, fx_vec2(ball->pos.x + SNOWBALL_RADIUS_PX, ball->pos.y + SNOWBALL_RADIUS_PX), 1, 18.0f, 8.0f);        /* the snow it throws up behind */
        }
    }
    for (int i = 0; i < MAX_ARROWS; i++) {
        const Arrow *arrow = &game->pass.archers.arrows[i];
        if (arrow->events & ARROW_EVENT_BLOCKED) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, silver, 3, arrow->pos, 10, 80.0f, 0.5f);               /* the arrow turned to sparks on the bubble */
        }
    }
    static const Tint wood[3] = { TINT_COCOA, TINT_DIRT, TINT_SNOW };
    for (int i = 0; i < MAX_STUCK_ARROWS; i++) {
        const StuckArrow *stuck = &game->pass.archers.stuck[i];
        const bool gone = !stuck->active || stuck->pos.x != fx->arrow_at[i].x || stuck->pos.y != fx->arrow_at[i].y;     /* (spent, or its place taken) */
        if (fx->arrow_stuck[i] && gone) {
            fx_emit_burst(fx, PARTICLE_FLECK, wood, 3, fx->arrow_at[i], 8, 60.0f, 0.5f);
        }
        fx->arrow_stuck[i] = stuck->active;
        fx->arrow_at[i] = stuck->pos;
    }
    for (int i = 0; i < game->thin_ice.count; i++) {
        const ThinPatch *patch = &game->thin_ice.items[i];
        if (patch->events & THIN_ICE_EVENT_BREAK) {
            fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, fx_vec2((float)(patch->col * TILE_SIZE + patch->cols * TILE_SIZE / 2), fx_player_feet(&game->player).y), 18, 100.0f, 0.8f);
        }
    }
    fx_wanderer_field(fx, &game->pass.wanderers);
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        const Swordsman *s = &game->pass.swordsmen.items[i];
        if (s->events & SWORDSMAN_EVENT_STRUCK) {
            skeleton_blow(fx, fx_vec2(s->body.pos.x + s->body.size.x / 2.0f, s->body.pos.y + s->body.size.y), bone, snow, silver);
        }
        if (s->events & SWORDSMAN_EVENT_REASSEMBLE) {
            skeleton_knit(fx, fx_vec2(s->body.pos.x + s->body.size.x / 2.0f, s->body.pos.y + s->body.size.y), silver);
        }
    }
    for (int i = 0; i < MAX_ARCHERS; i++) {
        const Archer *a = &game->pass.archers.items[i];
        if (a->events & ARCHER_EVENT_STRUCK) {
            skeleton_blow(fx, a->feet, bone, snow, silver);
        }
        if (a->events & ARCHER_EVENT_REASSEMBLE) {
            skeleton_knit(fx, a->feet, silver);
        }
    }
}
