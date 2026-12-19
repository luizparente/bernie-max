/*
 * sfx_mine.[ch] - What is heard in Abandoned Mine (see sfx_mine.h).
 */
#include "sound/sfx_mine.h"

#include <stddef.h>

#include "core/config.h"
#include "sound/sfx_emit.h"
#include "world/game_cart.h"
#include "world/game_player.h"

#define SPREAD 0.1f

static float mid_x(Rect r)
{
    return r.x + r.w / 2.0f;
}

static void gremlins(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_GREMLINS; i++) {
        const Gremlin *g = &game->mine.gremlins.items[i];
        const float x = mid_x(gremlin_rect(g));
        if (g->events & GREMLIN_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_GREMLIN_SKITTER, x, SPREAD);
        }
        if (g->events & GREMLIN_EVENT_TURNED) {
            sfx_emit(sfx, game, SOUND_GREMLIN_HISS, x, SPREAD);
        }
        if (g->events & GREMLIN_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_GREMLIN_HIT, x, SPREAD);
        }
    }
}

static void swoopers(Sfx *sfx, const Game *game)
{
    static const struct { int event; SoundId sound; } k_cues[] = {
        { SWOOPER_EVENT_ALERT, SOUND_SWOOPER_SQUEAK }, { SWOOPER_EVENT_DIVE, SOUND_SWOOPER_DIVE }, { SWOOPER_EVENT_FLAP, SOUND_SWOOPER_FLAP },
        { SWOOPER_EVENT_PERCH, SOUND_SWOOPER_PERCH }, { SWOOPER_EVENT_STRUCK, SOUND_SWOOPER_HIT } };
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        const Swooper *s = &game->mine.swoopers.items[i];
        for (size_t k = 0; k < sizeof k_cues / sizeof k_cues[0]; k++) {
            if (s->events & k_cues[k].event) {
                sfx_emit(sfx, game, k_cues[k].sound, mid_x(swooper_rect(s)), SPREAD);
            }
        }
    }
}

static void golems(Sfx *sfx, const Game *game)
{
    static const struct { int event; SoundId sound; } k_cues[] = {
        { GOLEM_EVENT_STEP, SOUND_GOLEM_STEP }, { GOLEM_EVENT_PULSE, SOUND_GOLEM_PULSE }, { GOLEM_EVENT_SLAM, SOUND_GOLEM_SLAM },
        { GOLEM_EVENT_HIT, SOUND_GOLEM_HIT }, { GOLEM_EVENT_CLINK, SOUND_GOLEM_CLINK }, { GOLEM_EVENT_STRUCK, SOUND_GOLEM_CRUMBLE } };
    for (int i = 0; i < MAX_GOLEMS; i++) {
        const Golem *g = &game->mine.golems.items[i];
        for (size_t k = 0; k < sizeof k_cues / sizeof k_cues[0]; k++) {
            if (g->events & k_cues[k].event) {
                sfx_emit(sfx, game, k_cues[k].sound, mid_x(golem_rect(g)), SPREAD);
            }
        }
    }
}

static void rockfall(Sfx *sfx, const Game *game)
{
    const RockfallField *field = &game->mine.rockfall;
    if (field->events & ROCK_EVENT_CREAK) {
        sfx_emit(sfx, game, SOUND_ROCK_CREAK, field->event_x, 0.0f);
    }
    if (field->events & ROCK_EVENT_PATTER) {
        sfx_emit(sfx, game, SOUND_ROCK_PATTER, field->event_x, SPREAD);
    }
    if (field->events & ROCK_EVENT_ROLL) {
        sfx_emit(sfx, game, SOUND_BOULDER_ROLL, field->event_x, 0.0f);
    }
    for (int i = 0; i < MAX_ROCKS; i++) {
        const Rock *rock = &game->mine.rockfall.items[i];
        const float x = mid_x(rock_rect(rock));
        if (rock->events & ROCK_EVENT_CREAK) {
            sfx_emit(sfx, game, SOUND_ROCK_CREAK, x, SPREAD);
        }
        if (rock->events & ROCK_EVENT_LAND) {
            sfx_emit(sfx, game, SOUND_ROCK_LAND, x, SPREAD);
        }
    }
}

/* The dark is never quiet: a drop falls now and then, near him, at random. And each rail joint the cart crosses knocks. */
static void ambience(Sfx *sfx, const Game *game)
{
    if (sfx->mine_drip_gap <= 0) {
        sfx->mine_drip_gap = rng_range(&sfx->rng, SFX_DRIP_GAP_MIN_TICKS, SFX_DRIP_GAP_MAX_TICKS);
        sfx_emit(sfx, game, SOUND_MINE_DRIP, sfx_player_x(game) + rng_float(&sfx->rng, -SFX_DRIP_REACH_PX, SFX_DRIP_REACH_PX), SPREAD);
    }
    sfx->mine_drip_gap--;
    const int col = (int)(game_player_center_x(game) / (float)TILE_SIZE);
    if (game_cart_riding(game) && game->player.on_ground && col != sfx->mine_cart_col) {
        sfx_emit(sfx, game, SOUND_CART_CLATTER, sfx_player_x(game), SPREAD);
    }
    sfx->mine_cart_col = col;
}

void sfx_observe_mine(Sfx *sfx, const Game *game)
{
    if (!game->mine.present) {
        return;
    }
    gremlins(sfx, game);
    swoopers(sfx, game);
    golems(sfx, game);
    rockfall(sfx, game);
    ambience(sfx, game);
}
