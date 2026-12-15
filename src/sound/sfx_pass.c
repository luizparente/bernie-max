/*
 * sfx_pass.[ch] - What is heard on Blizzard Pass (see sfx_pass.h).
 */
#include "sound/sfx_pass.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "sound/sfx_emit.h"

#define SPREAD       0.08f
#define STEP_SPREAD  0.12f

static void wind_loop(Sfx *sfx, const Game *game)
{
    if (!game->pass.present || game->indoors) {
        if (sfx->wind.sound == SOUND_PASS_WIND) {
            sfx->wind.sound = SOUND_PLANE_WIND;               /* (the sky stage's loop is its own again) */
            sfx->wind.gain = 0.0f;
        }
        return;
    }
    const Wind *wind = &game->pass.wind;
    const float warning = wind_warning(wind);
    sfx->wind.sound = SOUND_PASS_WIND;
    sfx->wind.gain = (SFX_PASS_WIND_GAIN_REST + (SFX_PASS_WIND_GAIN_GUST - SFX_PASS_WIND_GAIN_REST) * warning) * wind->fade;
    sfx->wind.pitch = 0.9f + 0.3f * warning;
    sfx->wind.pan = 0.0f;
    if (wind->events & WIND_EVENT_GUST) {
        sfx_emit(sfx, game, SOUND_WIND_GUST, sfx_player_x(game), 0.0f);
    }
}

static void snowballs(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SNOWBALLS; i++) {
        const Snowball *ball = &game->pass.avalanche.items[i];
        if (!ball->active) {
            continue;
        }
        const float x = ball->state == SNOWBALL_WARNING ? game->camera.x + (float)game->view_w : ball->pos.x;
        if (ball->events & SNOWBALL_EVENT_WARN) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_RUMBLE, x, 0.0f);
        }
        if (ball->events & SNOWBALL_EVENT_ENTER) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_ROLL, x, SPREAD);
        }
        if (ball->events & SNOWBALL_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_BURST, x, SPREAD);
        }
        if (ball->events & SNOWBALL_EVENT_SLED) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_SLED, x, SPREAD);
        }
        if (ball->events & SNOWBALL_EVENT_LAND) {
            sfx_emit(sfx, game, SOUND_SNOWBALL_LAND, x, SPREAD);
        }
    }
}

static void icicles(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *icicle = &game->pass.icicles.items[i];
        if (icicle->events & ICICLE_EVENT_SHAKE) {
            sfx_emit(sfx, game, SOUND_ICICLE_SHAKE, icicle->x, SPREAD);
        }
        if (icicle->events & ICICLE_EVENT_FALL) {
            sfx_emit(sfx, game, SOUND_ICICLE_DROP, icicle->x, SPREAD);
        }
        if (icicle->events & ICICLE_EVENT_SHATTER) {
            sfx_emit(sfx, game, SOUND_ICICLE_SHATTER, icicle->x, SPREAD);
        }
    }
}

static void skeletons(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *w = &game->pass.wanderers.items[i];
        if (w->events & WANDERER_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_WANDERER_STEP, w->body.pos.x, STEP_SPREAD);
        }
        if (w->events & WANDERER_EVENT_RISE) {
            sfx_emit(sfx, game, SOUND_WANDERER_RISE, w->body.pos.x, SPREAD);
        }
        if (w->events & WANDERER_EVENT_NOTICE) {
            sfx_emit(sfx, game, SOUND_WANDERER_GROAN, w->body.pos.x, SPREAD);
        }
        if (w->events & WANDERER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_WANDERER_HIT, w->body.pos.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        const Swordsman *s = &game->pass.swordsmen.items[i];
        if (s->events & SWORDSMAN_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_SWORDSMAN_STEP, s->body.pos.x, STEP_SPREAD);
        }
        if (s->events & SWORDSMAN_EVENT_RAISE) {
            sfx_emit(sfx, game, SOUND_SWORDSMAN_RAISE, s->body.pos.x, SPREAD);
        }
        if (s->events & SWORDSMAN_EVENT_LUNGE) {
            sfx_emit(sfx, game, SOUND_SWORDSMAN_LUNGE, s->body.pos.x, SPREAD);
        }
        if (s->events & SWORDSMAN_EVENT_REASSEMBLE) {
            sfx_emit(sfx, game, SOUND_WANDERER_RISE, s->body.pos.x, SPREAD);                     /* the same clatter as a heap rising */
        }
        if (s->events & SWORDSMAN_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SWORDSMAN_HIT, s->body.pos.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_ARCHERS; i++) {
        const Archer *a = &game->pass.archers.items[i];
        if (a->events & ARCHER_EVENT_DRAW) {
            sfx_emit(sfx, game, SOUND_ARCHER_DRAW, a->feet.x, SPREAD);
        }
        if (a->events & ARCHER_EVENT_FIRE) {
            sfx_emit(sfx, game, SOUND_ARCHER_FIRE, a->feet.x, SPREAD);
        }
        if (a->events & ARCHER_EVENT_REASSEMBLE) {
            sfx_emit(sfx, game, SOUND_WANDERER_RISE, a->feet.x, SPREAD);
        }
        if (a->events & ARCHER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_ARCHER_HIT, a->feet.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_ARROWS; i++) {
        const Arrow *arrow = &game->pass.archers.arrows[i];
        if (arrow->events & ARROW_EVENT_STUCK) {
            sfx_emit(sfx, game, SOUND_ARROW_STICK, arrow->pos.x, SPREAD);
        }
        if (arrow->events & ARROW_EVENT_BLOCKED) {
            sfx_emit(sfx, game, SOUND_BELL_DEFLECT, arrow->pos.x, SPREAD);
        }
    }
}

static void bell(Sfx *sfx, const Game *game)
{
    const BellRing *ring = &game->bell_ring;
    if (ring->events & BELL_EVENT_RING) {
        sfx_emit(sfx, game, (ring->events & BELL_EVENT_CHARGED) ? SOUND_BELL_CHARGED : SOUND_BELL_RING, ring->origin.x, 0.0f);
    }
    if (ring->events & BELL_EVENT_HIT) {
        sfx_emit(sfx, game, SOUND_BELL_HIT, ring->origin.x + (float)ring->dir * ring->radius, SPREAD);
    }
    const bool full = game->player.has_lantern && game->player.lantern_is_bell && game->player.cannon_charging && game->player.cannon_charge >= BELL_CHARGE_TIME;
    if (full && !sfx->bell_charged) {
        sfx_emit(sfx, game, SOUND_BELL_READY, sfx_player_x(game), 0.0f);
    }
    sfx->bell_charged = full;
}

static void snowbanks(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &game->workshop.warps.items[i];
        if (warp->events & WARP_EVENT_ENTER) {
            sfx_emit(sfx, game, SOUND_SNOWBANK_ENTER, warp->in.x, SPREAD);
        }
        if (warp->events & WARP_EVENT_EXIT) {
            sfx_emit(sfx, game, SOUND_SNOWBANK_EXIT, warp->out.x, SPREAD);
        }
    }
}

void sfx_observe_pass(Sfx *sfx, const Game *game)
{
    wind_loop(sfx, game);
    if (!game->pass.present) {
        sfx->bell_charged = false;
        return;
    }
    snowballs(sfx, game);
    icicles(sfx, game);
    skeletons(sfx, game);
    bell(sfx, game);
    snowbanks(sfx, game);
    for (int i = 0; i < game->thin_ice.count; i++) {
        if (game->thin_ice.items[i].events & THIN_ICE_EVENT_BREAK) {
            const ThinPatch *patch = &game->thin_ice.items[i];
            sfx_emit(sfx, game, SOUND_LEDGE_CRUMBLE, (float)(patch->col * TILE_SIZE + patch->cols * TILE_SIZE / 2), SPREAD);
        }
    }
}
