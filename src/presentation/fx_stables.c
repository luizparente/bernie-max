/*
 * fx_stables.[ch] - Reindeer Stables' effects (see fx_stables.h).
 */
#include "presentation/fx_stables.h"

#include <math.h>

#include "core/config.h"
#include "player/player_lantern.h"
#include "presentation/fx_emit.h"
#include "world/game_lanterns.h"

static Vec2 middle_of(const Body *body)
{
    return fx_vec2(body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y / 2.0f);
}

/* One golden sparkle, if the clock has just crossed a beat (`phase` keeps several off the same beat). */
static void glint(Fx *fx, Vec2 at, float phase)
{
    const float then = (fx->time - TICK_DT) / 0.45f + phase;
    const float now = fx->time / 0.45f + phase;
    if ((int)floorf(then) == (int)floorf(now)) {
        return;
    }
    fx_emit(fx, PARTICLE_SPARKLE, TINT_GOLD, fx_vec2(at.x + rng_float(&fx->rng, -5.0f, 5.0f), at.y + rng_float(&fx->rng, -5.0f, 5.0f)), fx_vec2(rng_float(&fx->rng, -3.0f, 3.0f), -8.0f), rng_float(&fx->rng, 0.5f, 0.8f));
}

void fx_crow_field(Fx *fx, const CrowField *field)
{
    static const Tint feathers[3] = { TINT_SOOT, TINT_SOOT, TINT_PLUM };
    static const Tint iron[3] = { TINT_FLAME, TINT_GOLD, TINT_SNOW };
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *c = &field->items[i];
        if (c->events & CROW_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, feathers, 3, middle_of(&c->body), 12, 80.0f, 0.8f);
        }
        if (c->events & CROW_EVENT_CLANG) {
            fx_emit_burst(fx, PARTICLE_EMBER, iron, 3, c->shoe, 6, 70.0f, 0.4f);
        }
    }
}

void fx_observe_stables(Fx *fx, const Game *game)
{
    static const Tint straw[3] = { TINT_GOLD, TINT_CREAM, TINT_DIRT };
    static const Tint splinters[3] = { TINT_COCOA, TINT_DIRT, TINT_GOLD };
    static const Tint iron[3] = { TINT_FLAME, TINT_GOLD, TINT_SNOW };
    for (int i = 0; i < GAME_LANTERNS; i++) {
        const FireLanternPickup *item = game_lantern_place(game, i);
        if (item->active && item->reins) {                                /* the Reins glint on their peg... */
            glint(fx, fx_vec2(item->base.x, item->base.y - 12.0f), 0.0f);
            glint(fx, fx_vec2(item->base.x, item->base.y - 8.0f), 0.5f);
        }
    }
    if (game->player.has_lantern && game->player.lantern_is_reins) {       /* ...and in his hand */
        const Vec2 hand = player_lantern_hand(&game->player);
        glint(fx, fx_vec2(hand.x, hand.y), 0.25f);
    }
    if (!game->stables.present) {
        return;
    }
    const RingField *rings = &game->stables.rings;
    if (rings->events & RING_EVENT_HOOKED) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, iron, 3, rings->items[rings->hooked].pos, 8, 60.0f, 0.5f);
    }
    if (rings->events & RING_EVENT_RELEASED) {
        fx_emit_burst(fx, PARTICLE_PUFF, straw, 2, middle_of(&game->player.body), 3, 18.0f, 0.4f);
    }
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        const Scarecrow *s = &game->stables.scarecrows.items[i];
        if (s->events & SCARECROW_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, straw, 3, middle_of(&s->body), 16, 100.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_PUFF, straw, 2, middle_of(&s->body), 3, 22.0f, 0.5f);
        }
    }
    fx_crow_field(fx, &game->stables.crows);
    for (int i = 0; i < MAX_BRUTES; i++) {
        const Brute *b = &game->stables.brutes.items[i];
        if (b->events & (BRUTE_EVENT_HIT | BRUTE_EVENT_STRUCK)) {
            fx_emit_burst(fx, PARTICLE_FLECK, splinters, 3, middle_of(&b->body), (b->events & BRUTE_EVENT_STRUCK) ? 18 : 8, 90.0f, 0.6f);
        }
        Rect hook;
        if ((b->events & BRUTE_EVENT_SWING) && brute_hook_rect(b, &hook)) {
            fx_emit_burst(fx, PARTICLE_EMBER, iron, 3, fx_vec2(hook.x + hook.w / 2.0f, hook.y + hook.h), 5, 50.0f, 0.3f);
        }
    }
}
