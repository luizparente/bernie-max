/*
 * game_halls_things.[ch] - See game_halls_things.h.
 */
#include "world/game_halls_things.h"

#include <stddef.h>

#include "world/game_thing_blows.h"
#include "world/game_player.h"

Rect game_halls_thing_rect(const HallsProp *prop)
{
    switch (prop->kind) {
    case QPROP_SPIKES:
        return (Rect){ prop->x - 6.0f, prop->y - 12.0f, 12.0f, 12.0f };
    case QPROP_ICICLES:
        return (Rect){ prop->x - 10.0f, prop->y - 22.0f, 20.0f, 22.0f };
    case QPROP_COIN:
        return (Rect){ prop->x - 6.0f, prop->y - 13.0f, 12.0f, 13.0f };
    case QPROP_SWAN:
    case QPROP_ANGEL:
    case QPROP_ROSES:
        return (Rect){ prop->x - 11.0f, prop->y - 28.0f, 22.0f, 28.0f };
    default:
        return (Rect){ 0.0f, 0.0f, 0.0f, 0.0f };
    }
}

static bool is_sculpture(HallsPropKind kind)
{
    return kind == QPROP_SWAN || kind == QPROP_ANGEL || kind == QPROP_ROSES;
}

int game_halls_shatter(Game *game, Rect box)
{
    int broken = 0;
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &game->halls.props.items[i];
        if (!p->active || !is_sculpture(p->kind) || !rect_overlaps(box, game_halls_thing_rect(p))) {
            continue;
        }
        p->kind = QPROP_SHARDS;                             /* what is left of it */
        broken++;
        for (int burst = 0; burst < HALLS_SCULPTURE_BURSTS; burst++) {
            (void)coins_burst(&game->coins, (Vec2){ p->x, p->y - 16.0f });
        }
        halls_event(&game->halls, HEV_SHATTER, (Vec2){ p->x, p->y - 14.0f });
    }
    return broken;
}

static int strike(void *game, Rect box, int dir)
{
    (void)dir;
    return game_halls_shatter(game, box);
}

void game_update_halls_things(Game *game)
{
    game_strike_things(game, strike, game);
    const Rect body = body_rect(&game->player.body);
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &game->halls.props.items[i];
        if (p->active && p->kind == QPROP_COIN && rect_overlaps(body, game_halls_thing_rect(p))) {
            p->active = false;
            game->money += COIN_VALUE;
            halls_event(&game->halls, HEV_COIN, (Vec2){ p->x, p->y - 6.0f });
        }
    }
}

void game_shove_player_from_halls_things(Game *game)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active || (p->kind != QPROP_SPIKES && p->kind != QPROP_ICICLES) || !rect_overlaps(body_rect(&game->player.body), game_halls_thing_rect(p))) {
            continue;
        }
        if (player_bump(&game->player, game_player_center_x(game) < p->x ? -1 : 1)) {
            halls_event(&game->halls, p->kind == QPROP_SPIKES ? HEV_SPIKES : HEV_ICICLE, (Vec2){ p->x, p->y - 8.0f });
        }
    }
}
