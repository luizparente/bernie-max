/*
 * fx_witch_boss.[ch] - See fx_witch_boss.h.
 */
#include "presentation/fx_witch_boss.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "presentation/fx_emit.h"

static const Tint k_magic[3] = { TINT_MAGIC_GREEN, TINT_MAGIC_VIOLET, TINT_MAGIC_GREEN };
static const Tint k_hurt[3] = { TINT_GOLD, TINT_MAGIC_PINK, TINT_SNOW };
static const Tint k_bone[3] = { TINT_FEATHER, TINT_SNOW, TINT_FEATHER };
static const Tint k_dust[3] = { TINT_DIRT, TINT_SOOT, TINT_DIRT };

/* Has a beat of `period` seconds just passed on her clock? */
static bool beat(const WitchBoss *witch, float period)
{
    return (int)floorf(witch->clock / period) != (int)floorf((witch->clock - TICK_DT) / period);
}

/* What happens once, at her. */
static void blows(Fx *fx, const WitchBoss *w)
{
    static const struct {
        uint32_t event;
        const Tint *tints;
        int sparks, puffs;
        float speed, life;
    } k_bursts[] = {
        { BOSS_EVENT_ENTER, k_magic, 24, 8, 90.0f, 0.9f },     { BOSS_EVENT_HEX, k_magic, 8, 0, 70.0f, 0.4f },
        { BOSS_EVENT_SUMMON, k_magic, 30, 4, 110.0f, 1.0f },   { BOSS_EVENT_HIT, k_hurt, 28, 6, 140.0f, 0.7f },
        { BOSS_EVENT_SHIELD, k_magic, 14, 0, 100.0f, 0.3f },   { BOSS_EVENT_ROUND_WON, k_magic, 36, 8, 130.0f, 1.0f },
        { BOSS_EVENT_DEFEATED, k_hurt, 48, 10, 150.0f, 1.2f },
    };
    for (size_t i = 0; i < sizeof k_bursts / sizeof k_bursts[0]; i++) {
        if ((w->events & k_bursts[i].event) != 0u) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, k_bursts[i].tints, 3, w->pos, k_bursts[i].sparks, k_bursts[i].speed, k_bursts[i].life);
            fx_emit_burst(fx, PARTICLE_PUFF, k_bursts[i].tints, 3, w->pos, k_bursts[i].puffs, 45.0f, k_bursts[i].life);
        }
    }
    if ((w->events & BOSS_EVENT_FELL) != 0u) {
        fx_emit_dust(fx, fx_vec2(w->pos.x, w->floor_y), 18, 26.0f, 22.0f);
        fx_emit_burst(fx, PARTICLE_FLECK, k_dust, 3, fx_vec2(w->pos.x, w->floor_y - 3.0f), 20, 90.0f, 0.8f);
    }
}

/* What goes on for as long as a move lasts. */
static void moves(Fx *fx, const WitchBoss *w)
{
    const float wand = w->pos.x + (float)w->facing * 14.0f;
    if (w->move == BOSS_CAST && beat(w, 0.05f)) {                       /* green motes drawn in to the wand */
        const float a = rng_float(&fx->rng, 0.0f, 6.2831853f);
        const Vec2 from = fx_vec2(wand + cosf(a) * 20.0f, w->pos.y - 8.0f + sinf(a) * 20.0f);
        fx_emit(fx, PARTICLE_SPARKLE, TINT_MAGIC_GREEN, from, fx_vec2(-cosf(a) * 56.0f, -sinf(a) * 56.0f), 0.35f);
    }
    if ((w->move == BOSS_SWOOP || w->move == BOSS_FLEE) && beat(w, 0.04f)) {
        fx_emit(fx, PARTICLE_PUFF, TINT_SOOT, fx_vec2(w->pos.x - (float)w->facing * 18.0f, w->pos.y + 6.0f), fx_vec2(0.0f, -6.0f), 0.45f);
        fx_emit(fx, PARTICLE_SPARKLE, TINT_MAGIC_VIOLET, fx_vec2(w->pos.x - (float)w->facing * 22.0f, w->pos.y + rng_float(&fx->rng, -6.0f, 10.0f)), fx_vec2(0.0f, 8.0f), 0.5f);
    }
    if (w->move == BOSS_SUMMON && beat(w, 0.06f)) {                     /* the ground answers her */
        fx_emit(fx, PARTICLE_EMBER, TINT_MAGIC_GREEN, fx_vec2(rng_float(&fx->rng, w->left, w->right), w->floor_y - 1.0f), fx_vec2(0.0f, -rng_float(&fx->rng, 20.0f, 50.0f)), 0.8f);
    }
}

void fx_observe_witch_boss(Fx *fx, const Game *game)
{
    const WitchBoss *w = &game->finale.witch;
    blows(fx, w);
    moves(fx, w);
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {                          /* nothing of hers just vanishes: a hex that ends, bursts */
        const Hex *hex = &w->hexes[i];
        if (fx->boss_hex[i] && !hex->active) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, k_magic, 3, hex->pos, 14, 80.0f, 0.45f);
            fx_emit_burst(fx, PARTICLE_PUFF, k_magic, 3, hex->pos, 4, 30.0f, 0.5f);
        }
        fx->boss_hex[i] = hex->active;
    }
    for (int i = 0; i < MAX_BOSS_SKULLS; i++) {
        const BossSkull *skull = &w->skulls[i];
        const Vec2 at = fx_vec2(skull->x, skull->y);
        if (skull->active && skull->warn > 0.0f && beat(w, 0.12f)) {    /* grit shaken loose above the place */
            fx_emit(fx, PARTICLE_FLECK, TINT_DIRT, fx_vec2(skull->x + rng_float(&fx->rng, -5.0f, 5.0f), skull->y), fx_vec2(0.0f, 10.0f), 0.5f);
        }
        if (fx->boss_skull[i] && !skull->active) {
            fx_emit_burst(fx, PARTICLE_FLECK, k_bone, 3, at, 12, 90.0f, 0.7f);
            fx_emit_burst(fx, PARTICLE_PUFF, k_dust, 3, at, 3, 25.0f, 0.5f);
        }
        fx->boss_skull[i] = skull->active;
    }
}
