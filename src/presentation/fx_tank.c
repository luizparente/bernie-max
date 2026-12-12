/*
 * fx_tank.[ch] - The Cannon Tank (see fx_tank.h).
 */
#include "presentation/fx_tank.h"

#include "core/config.h"
#include "presentation/fx_emit.h"
#include "world/game_tank.h"

void fx_observe_tank(Fx *fx, const Game *game)
{
    static const Tint smoke[3] = { TINT_COCOA, TINT_SNOW, TINT_COCOA };
    static const Tint steam[3] = { TINT_SNOW, TINT_CREAM, TINT_SNOW };
    static const Tint spark[3] = { TINT_FLAME, TINT_GOLD, TINT_EMBER };
    static const Tint candy[3] = { TINT_CANDY, TINT_CREAM, TINT_MINT };
    static const Tint goo[3] = { TINT_SYRUP, TINT_GOLD, TINT_COCOA };
    const Tank *tank = &game->tank;
    if (!tank->present) {
        return;
    }
    if (game->arena_door_events & ARENA_DOOR_EVENT_ROSE) {          /* each row of the iron door comes up in a puff of dust and a few sparks */
        const Vec2 base = game_arena_door_dust_at(game);
        fx_emit_burst(fx, PARTICLE_FLECK, smoke, 3, base, 6, 40.0f, 0.5f);
        fx_emit_burst(fx, PARTICLE_EMBER, spark, 3, fx_vec2(base.x, base.y - (float)TILE_SIZE), 2, 50.0f, 0.4f);
    }
    if (game->arena_door_events & ARENA_DOOR_EVENT_SHUT) {
        fx_emit_burst(fx, PARTICLE_FLECK, smoke, 3, game_arena_door_dust_at(game), 18, 90.0f, 0.9f);
    }
    const Vec2 middle = fx_vec2(tank->pos.x + TANK_WIDTH / 2.0f, tank->pos.y + TANK_HEIGHT / 2.0f);
    const Vec2 feet = fx_vec2(middle.x, tank->pos.y + TANK_HEIGHT);
    const Rect core = tank_core_rect(tank);
    const Vec2 hatch = fx_vec2(core.x + core.w / 2.0f, core.y);
    if (tank->events & TANK_EVENT_LOB) {
        const Vec2 muzzle = fx_vec2(middle.x + (float)tank->facing * (TANK_WIDTH / 2.0f + 6.0f), tank->pos.y + 6.0f);
        fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, muzzle, 4, 40.0f, 0.5f);
        fx_emit_burst(fx, PARTICLE_EMBER, spark, 3, muzzle, 5, 70.0f, 0.3f);
    }
    if (tank->events & TANK_EVENT_CRASH) {
        fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, feet, 8, 60.0f, 0.7f);
        fx_emit_burst(fx, PARTICLE_FLECK, spark, 3, fx_vec2(middle.x + (float)tank->facing * TANK_WIDTH / 2.0f, middle.y), 14, 120.0f, 0.5f);
    }
    if (tank->events & TANK_EVENT_VENT) {
        fx_emit_burst(fx, PARTICLE_PUFF, steam, 3, hatch, 8, 50.0f, 0.9f);
    }
    if ((tank->events & TANK_EVENT_STEP) && tank->mode == TANK_CHARGING) {
        fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, feet, 2, 30.0f, 0.4f);
    }
    if (tank->events & TANK_EVENT_CLANG) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, spark, 3, middle, 6, 90.0f, 0.3f);
    }
    if (tank->events & TANK_EVENT_HIT) {
        fx_emit_burst(fx, PARTICLE_FLECK, candy, 3, hatch, 16, 110.0f, 0.7f);
        fx_emit_burst(fx, PARTICLE_PUFF, steam, 3, hatch, 6, 60.0f, 0.7f);
    }
    if (tank->events & TANK_EVENT_BOOM) {
        fx_emit_burst(fx, PARTICLE_FLECK, candy, 3, middle, 30, 160.0f, 1.2f);
        fx_emit_burst(fx, PARTICLE_EMBER, spark, 3, middle, 20, 140.0f, 0.9f);
    }
    if (tank->mode == TANK_VENTING && rng_percent(&fx->rng, 25)) {                       /* steam leaks from the open core all the while */
        fx_emit(fx, PARTICLE_PUFF, TINT_SNOW, hatch, fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f), rng_float(&fx->rng, -40.0f, -18.0f)), rng_float(&fx->rng, 0.5f, 0.9f));
    }
    if (tank->mode == TANK_DYING && rng_percent(&fx->rng, 60)) {                          /* ...and it throws off sparks and bits as it shakes apart */
        fx_emit(fx, PARTICLE_EMBER, TINT_FLAME, fx_vec2(middle.x + rng_float(&fx->rng, -26.0f, 26.0f), middle.y + rng_float(&fx->rng, -14.0f, 10.0f)),
                fx_vec2(rng_float(&fx->rng, -40.0f, 40.0f), rng_float(&fx->rng, -80.0f, -20.0f)), rng_float(&fx->rng, 0.4f, 0.9f));
    }
    if (tank->events & (TANK_EVENT_FROZEN | TANK_EVENT_THAWED)) {
        static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
        fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, middle, 14, 90.0f, 0.5f);
    }
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        const TankShell *shell = &tank->shells[i];
        if (shell->events & TANK_SHELL_EVENT_BURST) {
            fx_emit_burst(fx, PARTICLE_FLECK, goo, 3, fx_vec2(shell->pos.x, shell->pos.y), 12, 80.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_PUFF, smoke, 3, fx_vec2(shell->pos.x, shell->pos.y), 3, 30.0f, 0.5f);
        }
    }
}
