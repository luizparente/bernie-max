/*
 * fx_finale.[ch] - See fx_finale.h. In the level places are the world's; on the sleigh ride, a screen of its own, they are the screen's.
 */
#include "presentation/fx_finale.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "presentation/fx_emit.h"

static const Tint k_gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
static const Tint k_iron[3] = { TINT_FLAME, TINT_GOLD, TINT_SNOW };
static const Tint k_stone[3] = { TINT_SOOT, TINT_DIRT, TINT_SOOT };
static const Tint k_hex[3] = { TINT_MAGIC_GREEN, TINT_MAGIC_VIOLET, TINT_MAGIC_GREEN };
static const Tint k_joy[3] = { TINT_CANDY, TINT_GOLD, TINT_MINT };

/* Has a beat of `period` seconds just passed on the story's clock? */
static bool beat(const Finale *f, float period)
{
    return (int)floorf(f->clock / period) != (int)floorf((f->clock - TICK_DT) / period);
}

static void story(Fx *fx, const Game *game)
{
    const Finale *f = &game->finale;
    const Vec2 cage = fx_vec2(f->cage_x, f->floor_y - 24.0f);
    const Vec2 santa = fx_vec2(f->santa_x, f->floor_y - 34.0f);
    const Vec2 him = fx_vec2(fx_player_feet(&game->player).x, fx_player_feet(&game->player).y - 12.0f);
    if ((f->events & FINEV_CAGE_HIT) != 0u) {
        fx_emit_burst(fx, PARTICLE_EMBER, k_iron, 3, cage, 10, 90.0f, 0.4f);
    }
    if ((f->events & FINEV_CAGE_BREAK) != 0u) {
        fx_emit_burst(fx, PARTICLE_FLECK, k_iron, 3, cage, 30, 170.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, cage, 30, 110.0f, 1.0f);
        fx_emit_dust(fx, fx_vec2(f->cage_x, f->floor_y), 14, 30.0f, 18.0f);
    }
    if ((f->events & FINEV_SANTA) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, santa, 8, 40.0f, 0.8f);
    }
    if ((f->events & FINEV_SANTA_RUNS) != 0u) {
        fx_emit_dust(fx, fx_vec2(f->santa_x, f->floor_y), 10, 16.0f, 16.0f);
    }
    if ((f->events & FINEV_PASSAGE) != 0u || (f->passage_open > 0.0f && f->passage_open < 1.0f && beat(f, 0.06f))) {
        const Vec2 lintel = fx_vec2(f->passage_x + rng_float(&fx->rng, -16.0f, 16.0f), f->floor_y - 46.0f);
        fx_emit(fx, PARTICLE_FLECK, TINT_SOOT, lintel, fx_vec2(0.0f, 12.0f), 0.7f);
        fx_emit_dust(fx, fx_vec2(f->passage_x, f->floor_y), 2, 16.0f, 8.0f);
        fx_emit_burst(fx, PARTICLE_PUFF, k_stone, 3, lintel, 2, 14.0f, 0.6f);
    }
    if ((f->events & FINEV_ENTER) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, fx_vec2(f->passage_x, f->floor_y - 20.0f), 14, 60.0f, 0.7f);
    }
    if ((f->events & FINEV_CAUGHT) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_hex, 3, him, 12, 90.0f, 0.6f);
    }
    if ((f->events & FINEV_SLEIGH) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_joy, 3, fx_vec2(f->sleigh.x, f->sleigh.y - 20.0f), 24, 80.0f, 1.0f);
    }
    if ((f->events & FINEV_TAKE_OFF) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_joy, 3, fx_vec2(f->sleigh.x, f->sleigh.y - 8.0f), 36, 100.0f, 1.2f);
    }
    if ((f->phase == FIN_SLEIGH_IN || f->phase == FIN_AWAY) && beat(f, 0.05f)) {          /* the stardust the runners leave */
        fx_emit(fx, PARTICLE_SPARKLE, k_gold[rng_range(&fx->rng, 0, 2)], fx_vec2(f->sleigh.x - 30.0f, f->sleigh.y + rng_float(&fx->rng, -12.0f, 4.0f)), fx_vec2(-18.0f, 10.0f), 0.8f);
    }
}

static void ride(Fx *fx, const Game *game)
{
    const Finale *f = &game->finale;
    const Vec2 sleigh = fx_vec2(f->sleigh.x, f->sleigh.y);
    if ((f->events & FINEV_THROW) != 0u) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, fx_vec2(sleigh.x - 8.0f, sleigh.y - 34.0f), 7, 45.0f, 0.5f);
    }
    for (int i = 0; i < f->landing_count && (f->events & FINEV_LAND) != 0u; i++) {          /* each one home: a little firework over the roof */
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_joy, 3, f->landing[i], 18, 70.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_PUFF, k_gold, 3, f->landing[i], 3, 20.0f, 0.6f);
    }
}

void fx_observe_finale(Fx *fx, const Game *game)
{
    const Finale *f = &game->finale;
    if (f->kind == FINALE_NONE) {
        return;
    }
    const FinaleScene scene = finale_scene(f);
    if ((int)scene != fx->finale_scene) {              /* a new screen: nothing of the last one carries over */
        memset(fx->particles, 0, sizeof fx->particles);
        fx->finale_scene = (int)scene;
    }
    if (scene == SCENE_LEVEL) {
        story(fx, game);
    } else {
        ride(fx, game);
    }
}
