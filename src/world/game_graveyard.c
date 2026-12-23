/*
 * game_graveyard.c - See game_graveyard.h.
 */
#include "world/game_graveyard.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"
#include "world/level_finale.h"

#define SUMMON_MAX_ZOMBIES 4
#define SUMMON_MAX_SKELETONS 3
#define SUMMON_NEAR_PX 56.0f
#define RESTING_TIMER 0.8f          /* a fallen skeleton held here lies in pieces (skeleton_fall) */

static int strike_skeletons(void *field, Rect box, int dir)
{
    return wanderers_strike(field, box, dir);
}

static int strike_zombies(void *field, Rect box, int dir)
{
    return zombies_strike(field, box, dir);
}

static int strike_ghosts(void *field, Rect box, int dir)
{
    return ghosts_strike(field, box, dir);
}

static int strike_crows(void *field, Rect box, int dir)
{
    return crows_strike(field, box, dir);
}

static Vec2 his_feet(const Game *game)
{
    const Body *body = &game->player.body;
    return game_player_down(game) ? game->respawn_feet : (Vec2){ game_player_center_x(game), body->pos.y + body->size.y };
}

/* Up comes one at column `col`, if the ground there is whole. */
static bool raise_at(Game *game, int col)
{
    float floor_y;
    if (col < 1 || col >= game->map.cols - 1 || !level_finale_flat(&game->map, col, 1, &floor_y)) {
        return false;
    }
    const float x = ((float)col + 0.5f) * (float)TILE_SIZE;
    return zombies_add(&game->finale.zombies, (Vec2){ x, floor_y }, x > game_player_center_x(game) ? FACING_LEFT : FACING_RIGHT);
}

/* Each new stretch he walks into has its chance of a Grave Crawler ahead of him. */
static void stretches(Game *game)
{
    Finale *f = &game->finale;
    const int col = (int)(game_player_center_x(game) / (float)TILE_SIZE);
    const int stretch = col / ZOMBIE_STRETCH_COLS;
    if (stretch <= f->stretch_reached || f->phase != FIN_WALK) {
        return;
    }
    f->stretch_reached = stretch;
    if (rng_range(&f->rng, 0, 99) >= ZOMBIE_PERCENT) {
        return;
    }
    const int at = col + rng_range(&f->rng, ZOMBIE_AHEAD_MIN_COLS, ZOMBIE_AHEAD_MAX_COLS);
    if (at < f->chamber_col - 2) {
        (void)raise_at(game, at);
    }
}

static void skeletons(Game *game)
{
    WandererField *field = &game->finale.skeletons;
    wanderers_update(field, &game->map, his_feet(game), NULL);
    if (witch_boss_defeated(&game->finale.witch) && game->finale.kind == FINALE_CEMETERY) {
        for (int i = 0; i < MAX_WANDERERS; i++) {
            Wanderer *w = &field->items[i];
            if (w->active && w->state == WANDERER_COLLAPSED) {
                w->timer = minf(w->timer, RESTING_TIMER);
            }
        }
    }
    game_apply_blows(game, strike_skeletons, field);
}

void game_update_graveyard(Game *game)
{
    Finale *f = &game->finale;
    skeletons(game);
    if (f->kind != FINALE_CEMETERY) {
        return;
    }
    stretches(game);
    f->zombies.screen = game_fling_screen(game);
    zombies_update(&f->zombies, &game->map, his_feet(game));
    game_apply_blows(game, strike_zombies, &f->zombies);
    f->ghosts.screen = game_fling_screen(game);
    ghosts_update(&f->ghosts, body_rect(&game->player.body));
    game_apply_blows(game, strike_ghosts, &f->ghosts);
    f->crows.screen = game_fling_screen(game);
    crows_update(&f->crows, &game->map, body_rect(&game->player.body));
    game_apply_blows(game, strike_crows, &f->crows);
}

static void bump_from(Game *game, float from_x)
{
    (void)player_bump(&game->player, game_player_center_x(game) - from_x < 0.0f ? -1 : 1);
}

static float middle(Rect box)
{
    return box.x + box.w / 2.0f;
}

void game_shove_player_from_graveyard(Game *game)
{
    Finale *f = &game->finale;
    if (f->phase == FIN_THREAT) {                               /* she is talking and his hands are still: they wait for her to finish */
        return;
    }
    const Rect him = body_rect(&game->player.body);
    int hit = wanderers_touching(&f->skeletons, him);
    if (hit >= 0) {
        bump_from(game, middle(wanderer_rect(&f->skeletons.items[hit])));
    }
    hit = zombies_touching(&f->zombies, him);
    if (hit >= 0) {
        bump_from(game, middle(zombie_rect(&f->zombies.items[hit])));
    }
    hit = ghosts_touching(&f->ghosts, him);
    if (hit >= 0) {
        bump_from(game, middle(ghost_rect(&f->ghosts.items[hit])));
    }
    hit = crows_touching(&f->crows, him);
    if (hit >= 0) {
        bump_from(game, middle(crow_rect(&f->crows.items[hit])));
    }
    hit = crows_shoe_touching(&f->crows, him);
    if (hit >= 0) {
        bump_from(game, f->crows.items[hit].shoe.x);
    }
}

static int upright_skeletons(const WandererField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *w = &field->items[i];
        count += w->active && w->state != WANDERER_PILE ? 1 : 0;
    }
    return count;
}

void game_graveyard_summon(Game *game)
{
    Finale *f = &game->finale;
    const float him = game_player_center_x(game);
    if (zombies_count(&f->zombies) < SUMMON_MAX_ZOMBIES) {
        const int col = (int)(clampf(him + (rng_range(&f->rng, 0, 1) != 0 ? SUMMON_NEAR_PX : -SUMMON_NEAR_PX), f->left + 24.0f, f->right - 24.0f) / (float)TILE_SIZE);
        (void)raise_at(game, col);
    }
    if (upright_skeletons(&f->skeletons) < SUMMON_MAX_SKELETONS) {
        const float x = clampf(him + (rng_range(&f->rng, 0, 1) != 0 ? SUMMON_NEAR_PX - 10.0f : 10.0f - SUMMON_NEAR_PX), f->left + 16.0f, f->right - 16.0f);
        (void)wanderers_add(&f->skeletons, (Vec2){ x, f->floor_y }, x > him ? FACING_LEFT : FACING_RIGHT, true);
    }
}

void game_graveyard_rest(Game *game)
{
    Finale *f = &game->finale;
    zombies_sink(&f->zombies);
    for (int i = 0; i < MAX_WANDERERS; i++) {
        Wanderer *w = &f->skeletons.items[i];
        if (w->active && w->state != WANDERER_PILE && w->state != WANDERER_COLLAPSED) {
            (void)wanderers_strike(&f->skeletons, wanderer_rect(w), w->facing > 0 ? -1 : 1);
        }
    }
}
