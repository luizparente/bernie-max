/*
 * fx_dead.[ch] - See fx_dead.h.
 */
#include "presentation/fx_dead.h"

#include "presentation/fx_emit.h"
#include "presentation/fx_pass.h"
#include "presentation/fx_stables.h"

static void zombies(Fx *fx, const ZombieField *field)
{
    static const Tint earth[3] = { TINT_DIRT, TINT_SOOT, TINT_DIRT };
    static const Tint rot[3] = { TINT_MAGIC_GREEN, TINT_DIRT, TINT_FEATHER };
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        const Zombie *z = &field->items[i];
        const Vec2 feet = fx_vec2(z->body.pos.x + z->body.size.x / 2.0f, z->body.pos.y + z->body.size.y);
        if ((z->events & ZOMBIE_EVENT_RISE) != 0u) {
            fx_emit_burst(fx, PARTICLE_FLECK, earth, 3, fx_vec2(feet.x, feet.y - 3.0f), 14, 70.0f, 0.7f);
            fx_emit_dust(fx, feet, 6, 12.0f, 12.0f);
        }
        if ((z->events & (ZOMBIE_EVENT_SINK | ZOMBIE_EVENT_HAUL)) != 0u) {
            fx_emit_burst(fx, PARTICLE_FLECK, earth, 3, fx_vec2(feet.x, feet.y - 2.0f), (z->events & ZOMBIE_EVENT_SINK) != 0u ? 10 : 2, 40.0f, 0.5f);
        }
        if ((z->events & ZOMBIE_EVENT_STRUCK) != 0u) {
            fx_emit_burst(fx, PARTICLE_FLECK, rot, 3, fx_vec2(feet.x, feet.y - 14.0f), 16, 120.0f, 0.7f);
            fx_emit_dust(fx, feet, 6, 14.0f, 14.0f);
        }
    }
}

static void ghosts(Fx *fx, const GhostField *field)
{
    static const Tint pale[3] = { TINT_ICE, TINT_SNOW, TINT_MAGIC_VIOLET };
    for (int i = 0; i < MAX_GHOSTS; i++) {
        const Ghost *g = &field->items[i];
        const Vec2 middle = fx_vec2(g->body.pos.x + g->body.size.x / 2.0f, g->body.pos.y + g->body.size.y / 2.0f);
        if ((g->events & (GHOST_EVENT_MOAN | GHOST_EVENT_LUNGE)) != 0u) {
            fx_emit_burst(fx, PARTICLE_SMOKE, pale, 3, middle, (g->events & GHOST_EVENT_LUNGE) != 0u ? 8 : 4, 24.0f, 0.8f);
        }
        if ((g->events & GHOST_EVENT_STRUCK) != 0u) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, pale, 3, middle, 16, 100.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_PUFF, pale, 3, middle, 6, 40.0f, 0.7f);
        }
    }
}

void fx_observe_dead(Fx *fx, const Game *game)
{
    zombies(fx, &game->finale.zombies);
    ghosts(fx, &game->finale.ghosts);
    fx_wanderer_field(fx, &game->finale.skeletons);
    fx_crow_field(fx, &game->finale.crows);
}
