/*
 * mine_light.c - What lights Abandoned Mine (see mine_light.h).
 */
#include "world/mine_light.h"

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_cart.h"
#include "world/game_lanterns.h"
#include "world/game_player.h"

float mine_light_target(const Game *game)
{
    return game->mine.torch_found ? MINE_TORCH_LIGHT_RADIUS_PX : MINE_LIGHT_RADIUS_PX;
}

static void push(MineLight *out, int *count, int max, float x, float y, float radius, float core, float strength)
{
    if (*count < max) {
        out[(*count)++] = (MineLight){ x, y, radius, core, strength };
    }
}

int mine_lights(const Game *game, float time, MineLight *out, int max)
{
    int count = 0;
    if (!game->mine.present) {
        return 0;
    }
    const Body *body = &game->player.body;
    const float cx = game_player_center_x(game);
    const float cy = body->pos.y + body->size.y / 2.0f;
    if (!game_player_down(game)) {
        push(out, &count, max, cx, cy, game->mine.light_radius, MINE_LIGHT_CORE, 1.0f);              /* his own */
    }
    if (game_cart_riding(game)) {                                                                          /* the headlamp: warm light thrown forward along the track */
        push(out, &count, max, cx + MINE_HEADLAMP_AHEAD_PX, cy, MINE_HEADLAMP_RADIUS_PX, MINE_LIGHT_CORE, 1.0f);
    }
    for (int i = 0; i < GAME_LANTERNS; i++) {                                                              /* the torch waiting in its bracket burns: it is seen from afar */
        const FireLanternPickup *torch = game_lantern_place(game, i);
        if (torch->active && torch->torch) {
            push(out, &count, max, torch->base.x, torch->base.y - 16.0f, MINE_LAMP_RADIUS_PX, MINE_LIGHT_CORE, 1.0f);
        }
    }
    if (game->has_goal) {                                                                                  /* the surface light round the lift cage: the way out is seen from afar */
        push(out, &count, max, (float)(game->goal_col * TILE_SIZE + TILE_SIZE / 2), (float)(game->goal_row * TILE_SIZE) - 20.0f, MINE_EXIT_LIGHT_PX, MINE_LIGHT_CORE, 1.0f);
    }
    for (int i = 0; i < MAX_VILLAGERS; i++) {                                                            /* each miner's helmet lamp */
        const Villager *miner = &game->villagers.items[i];
        if (miner->active) {
            push(out, &count, max, miner->feet.x, miner->feet.y - 20.0f, MINE_MINER_LIGHT_PX, MINE_LIGHT_CORE * 0.7f, 1.0f);
        }
    }
    const Fireball *ball = &game->fireball;
    if (fireball_present(ball)) {                                                                          /* a flame he threw lights the dark where it is */
        const Rect box = fireball_rect(ball);
        const float radius = ball->kind == FIREBALL_STREAM ? TORCH_STREAM_LIGHT_PX : (ball->state == FIREBALL_BURN ? MINE_FLAME_LIGHT_RADIUS_PX * 1.4f : MINE_FLAME_LIGHT_RADIUS_PX);
        push(out, &count, max, box.x + box.w / 2.0f, box.y + box.h / 2.0f, radius, MINE_LIGHT_CORE, 1.0f);
    }
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        const MineLamp *lamp = &game->mine.lamps.items[i];
        if (lamp->active) {
            const float flicker = mine_lamp_flicker(lamp, time);
            push(out, &count, max, lamp->pos.x, lamp->pos.y, MINE_LAMP_RADIUS_PX * flicker, MINE_LIGHT_CORE * 0.6f, 1.0f);
        }
    }
    return count;
}
