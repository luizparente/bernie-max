/*
 * fx_fort_works.[ch] - The Snow Fort's machines in dust and snow (see fx_fort_works.h).
 */
#include "presentation/fx_fort_works.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

void fx_observe_fort_works(Fx *fx, const Game *game)
{
    static const Tint snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
    static const Tint gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        const Catapult *c = &game->fort.catapults.items[i];
        const Vec2 tip = fx_vec2(c->x - 12.0f, c->feet - 18.0f);
        if (c->events & CATAPULT_EVENT_CREAK) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, fx_vec2(c->x, c->feet - 2.0f), 4, 30.0f, 0.6f);          /* the puff of snow shaken off the arm: the warning */
        }
        if (c->events & CATAPULT_EVENT_LAUNCH) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, tip, 6, 70.0f, 0.5f);
            fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, tip, 8, 110.0f, 0.5f);
        }
        if (c->events & CATAPULT_EVENT_LAND) {
            const Vec2 at = fx_vec2(c->target_x, c->target_y - 6.0f);                 /* Bernie's snowball burst, bigger: flecks, a puff and the dust it kicks up */
            fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, at, 22, 150.0f, 0.65f);
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, at, 8, 80.0f, 0.7f);
            fx_emit_dust(fx, fx_vec2(c->target_x, c->target_y), 5, 36.0f, 16.0f);
        }
        if (c->ball_flying && ((int)(c->timer * 60.0f)) % 2 == 0) {                      /* the ball sheds snow as it flies, like his */
            fx_emit(fx, PARTICLE_FLECK, TINT_SNOW, c->ball, fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f), rng_float(&fx->rng, -10.0f, 4.0f)), rng_float(&fx->rng, 0.22f, 0.36f));
        }
        if (c->events & CATAPULT_EVENT_BREAK) {
            fx_emit_burst(fx, PARTICLE_FLECK, snow, 3, fx_vec2(c->x, c->feet - 10.0f), 18, 130.0f, 0.8f);
        }
    }
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        const Drawbridge *bridge = &game->fort.bridges.items[i];
        if (bridge->events & BRIDGE_EVENT_LANDED) {
            const Vec2 at = fx_vec2((float)((bridge->first_col + bridge->cols / 2) * TILE_SIZE), (float)(bridge->row * TILE_SIZE));
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, at, 10, 90.0f, 0.8f);
        }
        if (bridge->events & BRIDGE_EVENT_LEVER) {
            const Rect lever = drawbridge_lever_rect(bridge);
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx_vec2(lever.x + lever.w / 2.0f, lever.y), 4, 40.0f, 0.4f);
        }
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        const Portcullis *gate = &game->fort.gates.items[i];
        if (gate->events & PORTCULLIS_EVENT_SLAM) {
            fx_emit_burst(fx, PARTICLE_PUFF, snow, 3, fx_vec2((float)(gate->col * TILE_SIZE + TILE_SIZE / 2), (float)((gate->top_row + gate->rows) * TILE_SIZE) - 2.0f), 6, 60.0f, 0.5f);
        }
        if (gate->events & PORTCULLIS_EVENT_LEVER) {
            const Rect lever = portcullis_lever_rect(gate);
            fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx_vec2(lever.x + lever.w / 2.0f, lever.y), 4, 40.0f, 0.4f);
        }
    }
    if (game->clear_ticks == 1) {                                               /* the Baron's banners shatter over the roof as the pole is touched: red and gold shards come down, the lanterns flare */
        static const Tint cloth[3] = { TINT_RED, TINT_GOLD, TINT_RED };
        const float x = game->player.body.pos.x;
        const float y = game->player.body.pos.y;
        fx_emit_burst(fx, PARTICLE_FLECK, cloth, 3, fx_vec2(x, y - 70.0f), 26, 120.0f, 1.2f);
        fx_emit_burst(fx, PARTICLE_FLECK, cloth, 3, fx_vec2(x + 60.0f, y - 90.0f), 18, 100.0f, 1.2f);
        fx_emit_burst(fx, PARTICLE_FLECK, cloth, 3, fx_vec2(x - 60.0f, y - 90.0f), 18, 100.0f, 1.2f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx_vec2(x, y - 50.0f), 12, 90.0f, 0.9f);
    }
}
