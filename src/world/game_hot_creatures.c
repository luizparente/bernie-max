/*
 * game_hot_creatures.[ch] - The springs' creatures as a rule (see game_hot_creatures.h).
 */
#include "world/game_hot_creatures.h"

#include "world/game_blows.h"
#include "world/game_fling.h"
#include "world/game_player.h"

static int strike_macaques(void *field, Rect box, int dir)
{
    return steam_macaques_strike(field, box, dir);
}

static int strike_wisps(void *field, Rect box, int dir)
{
    return kettle_wisps_strike(field, box, dir);
}

static int strike_toads(void *field, Rect box, int dir)
{
    return geyser_toads_strike(field, box, dir);
}

void game_update_hot_creatures(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    const Rect him = body_rect(&game->player.body);
    const FlingScreen screen = game_fling_screen(game);
    hot->macaques.screen = screen;
    hot->wisps.screen = screen;
    hot->toads.screen = screen;
    steam_macaques_update(&hot->macaques, &game->map);
    game_apply_blows(game, strike_macaques, &hot->macaques);
    kettle_wisps_update(&hot->wisps, him);
    game_apply_blows(game, strike_wisps, &hot->wisps);
    geyser_toads_update(&hot->toads, &game->map, him);
    game_apply_blows(game, strike_toads, &hot->toads);
}

/* Shoved away from `from_x`. */
static void shove_from(Game *game, float from_x)
{
    (void)player_bump(&game->player, game_player_center_x(game) < from_x ? -1 : 1);
}

static void shove_off(Game *game, Rect box)
{
    shove_from(game, box.x + box.w / 2.0f);
}

void game_shove_player_from_hot_creatures(Game *game)
{
    const Hotsprings *hot = &game->hotsprings;
    const Rect him = body_rect(&game->player.body);
    const int macaque = steam_macaques_touching(&hot->macaques, him);
    if (macaque >= 0) {
        shove_off(game, steam_macaque_rect(&hot->macaques.items[macaque]));
    }
    const int wisp = kettle_wisps_touching(&hot->wisps, him);
    if (wisp >= 0) {
        shove_off(game, kettle_wisp_rect(&hot->wisps.items[wisp]));
    }
    for (int i = 0; i < MAX_WISPS; i++) {
        const Rect cone = kettle_wisp_cone(&hot->wisps.items[i]);
        if (cone.w > 0.0f && rect_overlaps(cone, him)) {
            shove_off(game, kettle_wisp_rect(&hot->wisps.items[i]));
        }
    }
    const int toad = geyser_toads_touching(&hot->toads, him);
    if (toad >= 0) {
        shove_off(game, geyser_toad_rect(&hot->toads.items[toad]));
    }
    float from_x = 0.0f;
    if (geyser_toads_scalding(&hot->toads, him, &from_x)) {
        shove_from(game, from_x);
    }
}
