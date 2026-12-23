/*
 * fx_villagers.[ch] - The trapped gingerbread folk (see fx_villagers.h).
 */
#include "presentation/fx_villagers.h"

#include "presentation/fx_emit.h"

void fx_observe_villagers(Fx *fx, const Game *game)
{
    static const Tint icing[2][3] = { { TINT_SNOW, TINT_ICE, TINT_SNOW }, { TINT_COCOA, TINT_DIRT, TINT_GOLD } };     /* the village's icing; the workshop's toy-crate wood */
    static const Tint joy[3] = { TINT_CANDY, TINT_GOLD, TINT_MINT };
    const Tint *wrap = icing[game->params.theme == LEVEL_THEME_WORKSHOP || game->stables.present || game->hotsprings.present ? 1 : 0];       /* (the stalls' gates are timber too) */
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        if (!villager->active || villager->events == 0) {
            continue;
        }
        const Vec2 middle = fx_vec2(villager->feet.x, villager->feet.y - VILLAGER_HEIGHT / 2.0f);
        if (villager->events & VILLAGER_EVENT_CRACK) {
            fx_emit_burst(fx, PARTICLE_FLECK, wrap, 3, middle, 10, 70.0f, 0.5f);
        }
        if (villager->events & VILLAGER_EVENT_FREED) {
            fx_emit_burst(fx, PARTICLE_FLECK, wrap, 3, middle, 20, 120.0f, 0.8f);
            fx_emit_burst(fx, PARTICLE_SPARKLE, joy, 3, middle, 12, 90.0f, 0.9f);
        }
        if (villager->events & VILLAGER_EVENT_CHEER) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, joy, 3, fx_vec2(villager->feet.x, villager->feet.y - VILLAGER_HEIGHT), 4, 40.0f, 0.5f);
        }
    }
    if (game->villagers.reward_event) {
        const Rect body = body_rect(&game->player.body);
        const Vec2 above = fx_vec2(body.x + body.w / 2.0f, body.y - 20.0f);
        fx_emit_burst(fx, PARTICLE_FLECK, joy, 3, above, 40, 150.0f, 1.4f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, joy, 3, above, 24, 110.0f, 1.2f);
    }
}
