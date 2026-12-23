/*
 * game_hot_scenery.[ch] - The springs' interactive scenery (see game_hot_scenery.h).
 */
#include "world/game_hot_scenery.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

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
    move_barrier(game, &hot->curtain, HOT_CURTAIN_PART_TIME);
    move_barrier(game, &hot->gate, HOT_GATE_TIME);
    take_coins(game);
    if (game_stage_cleared(game)) {                              /* "the steam parts": every bank lifts at the lookout */
        for (int i = 0; i < MAX_HOT_FOGS; i++) {
            hot->fog_clear[i] = FAN_FOG_CLEAR_WIDE_TIME;
        }
    }
}
