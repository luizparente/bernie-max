/*
 * game_finale.c - See game_finale.h.
 */
#include "world/game_finale.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_chamber.h"
#include "world/game_claire.h"
#include "world/game_graveyard.h"
#include "world/game_player.h"
#include "world/game_showdown.h"
#include "world/game_sleigh_ride.h"
#include "world/game_stage_clear.h"
#include "world/game_witch_fight.h"

#define DROP_IN_Y      -48.0f       /* above the screen: down through the hole */
#define DROP_IN_APART   18.0f

void game_finale_reset(Game *game)
{
    if (game->finale.kind != FINALE_CATACOMBS) {
        return;
    }
    player_respawn(&game->player, (Vec2){ game->spawn.x, DROP_IN_Y });
    if (game->claire.present) {
        game->claire.player.body.pos = (Vec2){ game->spawn.x - DROP_IN_APART, DROP_IN_Y * 2.0f };
        game->claire.player.on_ground = false;
    }
}

void game_finale_talk(Game *game, FinaleTalk talk)
{
    int count = 0;
    const DialogLine *script = finale_script(talk, &count);
    (void)dialog_open(&game->dialog, script, count, dialog_columns(game->view_w));
}

bool game_finale_talk_over(Game *game, const Input *input)
{
    if (game->dialog.active) {
        dialog_update(&game->dialog, input);
        return false;
    }
    game->dialog.events = 0u;
    return true;
}

bool game_update_finale_scene(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    if (f->kind == FINALE_NONE) {
        return false;
    }
    f->events = 0;
    if (finale_scene(f) == SCENE_LEVEL) {
        return false;
    }
    game_update_sleigh_ride(game, input);
    return true;
}

/* While the story has him his hands are still; at the last door he walks in by himself. */
Input game_finale_input(const Game *game, const Input *input)
{
    const Finale *f = &game->finale;
    Input still = { 0, 0, 0 };
    switch (f->phase) {
    case FIN_WALK:
    case FIN_CAGE:
    case FIN_FIGHT:
    case FIN_FREE:
    case FIN_PASSAGE:
        return f->kind == FINALE_NONE || !game_stage_cleared(game) ? *input : still;
    case FIN_ENTER: {
        const float to_door = f->passage_x - game_player_center_x(game);
        if (fabsf(to_door) > 3.0f && !game_stage_cleared(game)) {
            still.held = to_door < 0.0f ? BUTTON_LEFT : BUTTON_RIGHT;
        }
        return still;
    }
    default:
        return f->kind == FINALE_NONE ? *input : still;
    }
}

void game_finale_hop(Player *player, Vec2 from, Vec2 feet, float u, float height)
{
    u = clampf(u, 0.0f, 1.0f);
    const float s = u * u * (3.0f - 2.0f * u);
    const Vec2 to = { feet.x - player->body.size.x / 2.0f, feet.y - player->body.size.y };
    player->body.pos = (Vec2){ from.x + (to.x - from.x) * s, from.y + (to.y - from.y) * s - sinf(s * 3.14159265f) * height };
    player->body.vel = (Vec2){ 0.0f, 0.0f };
    player->facing = FACING_RIGHT;
    player->on_ground = u >= 1.0f;
}

/* The wall of the fight's ground: no walking back out of it. */
static void keep_in(Player *player, float left)
{
    if (player->body.pos.x < left) {
        player->body.pos.x = left;
        player->body.vel.x = 0.0f;
    }
}

void game_update_finale(Game *game, const Input *input)
{
    Finale *f = &game->finale;
    if (f->kind == FINALE_NONE) {
        return;
    }
    f->t += TICK_DT;
    f->clock += TICK_DT;
    f->santa_t += TICK_DT;
    if (f->locked && !game_player_down(game)) {
        keep_in(&game->player, f->left);
    }
    game_update_graveyard(game);
    game_update_witch_fight(game);
    if (f->kind == FINALE_CATACOMBS) {
        game_update_chamber(game, input);
    } else {
        game_update_showdown(game, input);
    }
}

void game_shove_player_from_finale(Game *game)
{
    if (game->finale.kind == FINALE_NONE) {
        return;
    }
    game_shove_player_from_graveyard(game);
    game_witch_catches_him(game);
}

/* A thrown cane (there is no snow down here or among the graves) spends itself on whatever of theirs it meets. */
void game_strike_finale_with_projectiles(Game *game)
{
    Finale *f = &game->finale;
    if (f->kind == FINALE_NONE) {
        return;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *shot = &game->projectiles.items[i];
        if (shot->state != PROJECTILE_FLYING) {
            continue;
        }
        const Rect area = body_rect(&shot->body);
        const int dir = shot->body.vel.x < 0.0f ? -1 : 1;
        const int hits = wanderers_strike(&f->skeletons, area, dir) + zombies_strike(&f->zombies, area, dir) + ghosts_strike(&f->ghosts, area, dir) +
                         crows_strike(&f->crows, area, dir) + witch_boss_strike(&f->witch, area);
        if (hits > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}

void game_hold_finale_camera(Game *game)
{
    Finale *f = &game->finale;
    if (f->kind == FINALE_NONE || !f->locked) {
        return;
    }
    const float last = (float)(game->map.cols * TILE_SIZE - game->view_w);       /* a screen wider than the ground still shows its end */
    f->camera_floor = fminf(fminf(f->left, last), f->camera_floor + ARENA_CAMERA_GLIDE_SPEED * TICK_DT);
    if (game->camera.x < f->camera_floor) {
        game->camera.x = f->camera_floor;
    }
}
