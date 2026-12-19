/*
 * fx_rockfall.c - A rock bursting (see fx_rockfall.h).
 */
#include "presentation/fx_rockfall.h"

#include "core/tuning.h"
#include "presentation/fx_emit.h"
#include "world/rockfall.h"

#define DUST_STALACTITE   4
#define DUST_BIG          6        /* a cave-in's rock, a boulder */
#define GRIT_STALACTITE   6
#define GRIT_BIG          10
#define GRIT_SPEED_PX     80.0f
#define GRIT_LIFE         0.6f

void fx_observe_rockfall(Fx *fx, const Game *game)
{
    static const Tint grit[3] = { TINT_DIRT, TINT_COCOA, TINT_SNOW };
    for (int i = 0; i < MAX_ROCKS; i++) {
        const Rock *rock = &game->mine.rockfall.items[i];
        if (!rock->active || !(rock->events & ROCK_EVENT_LAND)) {
            continue;
        }
        const Vec2 feet = fx_vec2(rock->body.pos.x + rock->body.size.x / 2.0f, rock->body.pos.y + rock->body.size.y);
        const bool big = rock->kind == ROCK_FALLING || rock->kind == ROCK_BOULDER;
        if (rock->kind == ROCK_PEBBLE) {
            fx_emit_dust(fx, feet, 1, 12.0f, 6.0f);
            continue;
        }
        fx_emit_dust(fx, feet, big ? DUST_BIG : DUST_STALACTITE, 34.0f, 16.0f);
        fx_emit_burst(fx, PARTICLE_FLECK, grit, 3, fx_vec2(feet.x, feet.y - 2.0f), big ? GRIT_BIG : GRIT_STALACTITE, GRIT_SPEED_PX, GRIT_LIFE);
    }
}
