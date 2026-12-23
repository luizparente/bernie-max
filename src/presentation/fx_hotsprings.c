/*
 * fx_hotsprings.[ch] - The springs' own puffs (see fx_hotsprings.h).
 */
#include "presentation/fx_hotsprings.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

static const Tint k_steam[3] = { TINT_SNOW, TINT_CREAM, TINT_SNOW };
static const Tint k_water[3] = { TINT_WATER, TINT_SNOW, TINT_WATER };

static Vec2 middle_of(const Body *body)
{
    return fx_vec2(body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y / 2.0f);
}

static void creatures(Fx *fx, const Hotsprings *hot)
{
    static const Tint fur[3] = { TINT_FUR, TINT_CREAM, TINT_SNOW };
    static const Tint tin[3] = { TINT_GOLD, TINT_SNOW, TINT_EMBER };
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *macaque = &hot->macaques.items[i];
        if (macaque->events & MACAQUE_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, fur, 3, middle_of(&macaque->body), 12, 90.0f, 0.6f);
        }
        if (macaque->events & MACAQUE_EVENT_LAND) {
            fx_emit_burst(fx, PARTICLE_PUFF, k_steam, 3, fx_vec2(middle_of(&macaque->body).x, macaque->body.pos.y + macaque->body.size.y), 2, 20.0f, 0.35f);
        }
    }
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *wisp = &hot->wisps.items[i];
        if (wisp->events & WISP_EVENT_BURST) {
            const Vec2 spout = fx_vec2(middle_of(&wisp->body).x + (float)wisp->facing * 14.0f, middle_of(&wisp->body).y);
            fx_emit_burst(fx, PARTICLE_PUFF, k_steam, 3, spout, 7, 55.0f, 0.5f);
        }
        if (wisp->events & WISP_EVENT_STRUCK) {
            fx_emit_burst(fx, PARTICLE_FLECK, tin, 3, middle_of(&wisp->body), 10, 90.0f, 0.6f);
            fx_emit_burst(fx, PARTICLE_PUFF, k_steam, 3, middle_of(&wisp->body), 5, 40.0f, 0.6f);
        }
    }
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *toad = &hot->toads.items[i];
        if (toad->events & (TOAD_EVENT_HURT | TOAD_EVENT_STRUCK | TOAD_EVENT_HOP | TOAD_EVENT_LAND)) {
            fx_emit_burst(fx, PARTICLE_FLECK, k_water, 3, middle_of(&toad->body), 14, 90.0f, 0.6f);
        }
    }
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        const ToadSplash *splash = &hot->toads.splashes[i];
        if (splash->active && splash->age <= 0.0f) {                    /* born this tick */
            fx_emit_burst(fx, PARTICLE_PUFF, k_steam, 3, fx_vec2(splash->at.x, splash->at.y - 4.0f), 4, 30.0f, 0.6f);
        }
    }
}

void fx_observe_hotsprings(Fx *fx, const Game *game)
{
    static const Tint bamboo[3] = { TINT_MINT, TINT_GOLD, TINT_DIRT };
    static const Tint joy[3] = { TINT_GOLD, TINT_SNOW, TINT_CANDY };
    const Hotsprings *hot = &game->hotsprings;
    creatures(fx, hot);                                                 /* (nothing there outside the springs: the fields are empty) */
    if (hot->events & HOT_EVENT_CURTAIN) {
        for (int row = hot->curtain.top_row; row <= hot->curtain.bottom_row; row++) {
            fx_emit_burst(fx, PARTICLE_PUFF, k_steam, 3, fx_vec2(((float)hot->curtain.col + 0.5f) * (float)TILE_SIZE, ((float)row + 0.5f) * (float)TILE_SIZE), 6, 50.0f, 0.8f);
        }
    }
    if (hot->events & HOT_EVENT_GATE) {
        const Vec2 foot = fx_vec2(((float)hot->gate.col + 0.5f) * (float)TILE_SIZE, (float)((hot->gate.bottom_row + 1) * TILE_SIZE));
        fx_emit_burst(fx, PARTICLE_FLECK, bamboo, 3, foot, 12, 60.0f, 0.6f);
    }
    if (hot->events & (HOT_EVENT_BUN | HOT_EVENT_CHARM)) {
        const Rect body = body_rect(&game->player.body);
        fx_emit_burst(fx, PARTICLE_SPARKLE, joy, 3, fx_vec2(body.x + body.w / 2.0f, body.y), (hot->events & HOT_EVENT_CHARM) ? 14 : 5, 60.0f, 0.5f);
    }
}
