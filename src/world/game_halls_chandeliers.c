/*
 * game_halls_chandeliers.[ch] - See game_halls_chandeliers.h.
 */
#include "world/game_halls_chandeliers.h"

#include "world/game_time_stop.h"

#include <math.h>

#include "core/config.h"
#include "world/game_player.h"

#define ONE_TURN        6.2831853f
#define SWING_RIGHT     1       /* the drawings the glass hangs back in as it goes right... */
#define SWING_LEFT      5       /* ...and left */
#define SWING_STILL_PX  0.25f   /* slower than this a tick, it hangs straight */

static int lean(float moved)
{
    return moved > SWING_STILL_PX ? SWING_RIGHT : (moved < -SWING_STILL_PX ? SWING_LEFT : 0);
}

static void ride(Game *game)
{
    Halls *halls = &game->halls;
    for (int i = 0; i < halls->link_count; i++) {
        const Mover *mover = &game->workshop.movers.items[halls->links[i].mover];
        HallsProp *prop = &halls->props.items[halls->links[i].prop];
        prop->x = mover->pos.x + mover->width / 2.0f;
        prop->y = mover->pos.y;
        if (prop->kind == QPROP_CHANDELIER) {
            prop->state = lean(mover->delta.x);
        }
    }
}

static void sweep(Game *game)
{
    Halls *halls = &game->halls;
    for (int i = 0; i < halls->sweep_count; i++) {
        HallsSweep *s = &halls->sweeps[i];
        HallsProp *prop = &halls->props.items[s->prop];
        if (game_time_stopped(game, game_halls_sweep_rect(prop))) {
            continue;                                       /* the watch: it hangs where it has swung to */
        }
        const float before = sinf(ONE_TURN * s->phase / HALLS_SWEEP_PERIOD);
        s->phase = fmodf(s->phase + TICK_DT, HALLS_SWEEP_PERIOD);
        const float now = sinf(ONE_TURN * s->phase / HALLS_SWEEP_PERIOD);
        const float x = prop->anchor + now * HALLS_SWEEP_PX;
        prop->state = lean(x - prop->x);
        prop->x = x;
        if ((before < 0.0f) != (now < 0.0f)) {
            halls_event(halls, HEV_SWEEP, (Vec2){ x, prop->y });
        }
    }
}

void game_update_halls_chandeliers(Game *game)
{
    ride(game);
    sweep(game);
}

Rect game_halls_sweep_rect(const HallsProp *prop)
{
    return (Rect){ prop->x - 9.0f, prop->y + 30.0f, 18.0f, 16.0f };
}

void game_shove_player_from_halls_chandeliers(Game *game)
{
    const Halls *halls = &game->halls;
    for (int i = 0; i < halls->sweep_count; i++) {
        const Rect box = game_halls_sweep_rect(&halls->props.items[halls->sweeps[i].prop]);
        if (rect_overlaps(box, body_rect(&game->player.body))) {
            (void)player_bump(&game->player, game_player_center_x(game) < box.x + box.w / 2.0f ? -1 : 1);
        }
    }
}
