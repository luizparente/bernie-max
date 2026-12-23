/*
 * game_hot_scenery.[ch] - The springs' interactive scenery (see game_hot_scenery.h).
 */
#include "world/game_hot_scenery.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#include "player/player_punch.h"
#include "world/game_thing_blows.h"
#include "world/game_stage_clear.h"

void hot_barrier_open(Hotsprings *hot, HotBarrier *barrier)
{
    if (!barrier->present || barrier->open) {
        return;
    }
    barrier->open = true;
    barrier->time = 0.0f;
    hot->events |= barrier == &hot->curtain ? HOT_EVENT_CURTAIN : HOT_EVENT_GATE;
}

static void move_barrier(Game *game, HotBarrier *barrier, float takes)
{
    if (!barrier->open) {
        return;
    }
    const bool was = barrier->time >= takes;
    barrier->time += TICK_DT;
    if (!was && barrier->time >= takes) {
        for (int row = barrier->top_row; row <= barrier->bottom_row; row++) {
            tilemap_set(&game->map, barrier->col, row, TILE_EMPTY);
        }
    }
}

static int strike_levers(void *field, Rect box, int dir)
{
    (void)dir;
    return valves_strike(field, box);
}

/* The steam over the monkeys' cave: any blow parts it, not the fan's gust alone (the user, 2026-12-23: without the fan "he cant ever make it into the prisioners to free them"). */
static int strike_curtain(void *field, Rect box, int dir)
{
    (void)dir;
    Hotsprings *hot = field;
    const HotBarrier *curtain = &hot->curtain;
    const Rect area = { (float)(curtain->col * TILE_SIZE) - HOT_CURTAIN_BILLOW_PX, (float)(curtain->top_row * TILE_SIZE), (float)TILE_SIZE + 2.0f * HOT_CURTAIN_BILLOW_PX,
                        (float)((curtain->bottom_row - curtain->top_row + 1) * TILE_SIZE) };
    if (!curtain->present || curtain->open || !rect_overlaps(area, box)) {
        return 0;
    }
    hot_barrier_open(hot, &hot->curtain);
    return 1;
}

/* Right up against the steam a cast or a throw breaks before it is on its way (the column under it is solid): what he does at arm's length counts too. */
static bool at_arms_length(const Player *player, Rect *box)
{
    if (player_swing_rect(player, box)) {
        return true;
    }
    *box = body_rect(&player->body);
    box->x += (float)player->facing * PLAYER_FIST_REACH;
    return player->snow_active && player->snow_thrown;
}

static void blow_the_steam_apart(Game *game)
{
    game_strike_things(game, strike_curtain, &game->hotsprings);
    Rect box;
    if (at_arms_length(&game->player, &box)) {
        (void)strike_curtain(&game->hotsprings, box, (int)game->player.facing);
    }
}

static void pull_levers(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    valves_update(&hot->levers);
    game_strike_things(game, strike_levers, &hot->levers);
    for (int i = 0; i < MAX_VALVES; i++) {
        const Valve *lever = &hot->levers.items[i];
        if (!(lever->events & VALVE_EVENT_TURN)) {
            continue;
        }
        if (lever->group == HOT_GATE_GROUP) {
            hot_barrier_open(hot, &hot->gate);
        } else {
            (void)steams_shut(&hot->vents, lever->group);
        }
        for (int k = 0; k < MAX_HOT_PROPS; k++) {
            HotProp *prop = &hot->props.items[k];
            if (prop->active && prop->kind == HPROP_LEVER && fabsf(prop->x - lever->pos.x) < 1.0f) {
                prop->variant = 1;
            }
        }
    }
}

static void take_coins(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    const Rect him = body_rect(&game->player.body);
    for (int i = 0; i < MAX_HOT_PROPS; i++) {
        HotProp *prop = &hot->props.items[i];
        const bool charm = prop->kind == HPROP_CHARM;
        if (prop->active && (charm || prop->kind == HPROP_BUN) && rect_overlaps((Rect){ prop->x - 6.0f, prop->floor_y - 10.0f, 12.0f, 12.0f }, him)) {
            prop->active = false;
            game->money += COIN_VALUE * (charm ? HOT_CHARM_DOLLARS : HOT_BUN_DOLLARS);
            hot->events |= charm ? HOT_EVENT_CHARM : HOT_EVENT_BUN;
        }
    }
}

void game_update_hot_scenery(Game *game)
{
    Hotsprings *hot = &game->hotsprings;
    pull_levers(game);
    blow_the_steam_apart(game);
    move_barrier(game, &hot->curtain, HOT_CURTAIN_PART_TIME);
    move_barrier(game, &hot->gate, HOT_GATE_TIME);
    take_coins(game);
    if (game_stage_cleared(game)) {                              /* "the steam parts": every bank lifts at the lookout */
        for (int i = 0; i < MAX_HOT_FOGS; i++) {
            hot->fog_clear[i] = FAN_FOG_CLEAR_WIDE_TIME;
        }
    }
}
