/*
 * game_halls_sockets.[ch] - See game_halls_sockets.h.
 */
#include "world/game_halls_sockets.h"

#include "core/config.h"
#include "items/sunbeam.h"

#define BURST_STEPS 4

Rect game_halls_socket_rect(const HallsProp *prop)
{
    return (Rect){ prop->x - 7.0f, prop->y - 19.0f, 14.0f, 16.0f };
}

static void lay(Game *game, int col, int row, int cols)
{
    for (int c = col; c < col + cols; c++) {
        if (tilemap_get(&game->map, c, row) == TILE_EMPTY) {
            tilemap_set(&game->map, c, row, TILE_HARPOON_STEP);            /* one-way: he jumps up through it */
        }
    }
}

static void open(Game *game, const HallsSocket *socket)
{
    Halls *halls = &game->halls;
    if (socket->opens == HOPEN_GATE) {
        (void)portcullises_strike(&halls->bars, &game->map, portcullis_lever_rect(&halls->bars.items[socket->panel]));
        return;
    }
    lay(game, socket->col, socket->row, socket->cols);
    lay(game, socket->col2, socket->row2, socket->cols2);
    const int spans[2] = { socket->bridge, socket->bridge2 };
    for (int i = 0; i < 2; i++) {
        if (spans[i] >= 0) {
            HallsProp *bridge = &halls->props.items[spans[i]];
            bridge->state = 1;
            halls_event(halls, HEV_BRIDGE, (Vec2){ bridge->x, bridge->y });
        }
    }
}

void game_update_halls_sockets(Game *game)
{
    Halls *halls = &game->halls;
    const Fireball *ball = &game->fireball;
    for (int i = 0; i < halls->socket_count; i++) {
        HallsSocket *socket = &halls->sockets[i];
        HallsProp *prop = &halls->props.items[socket->prop];
        if (!socket->lit && sunbeam_is(ball->kind) && ball->state == FIREBALL_FLYING && rect_overlaps(fireball_rect(ball), game_halls_socket_rect(prop))) {
            socket->lit = true;
            prop->age = 0.0f;
            halls_event(halls, HEV_SOCKET, (Vec2){ prop->x, prop->y });
            open(game, socket);
        }
        if (socket->lit) {                                  /* the rainbow bursts out, then it burns steady */
            prop->age += TICK_DT;
            const int step = (int)(prop->age / (HALLS_SOCKET_BURST_TIME / (float)BURST_STEPS));
            prop->state = step < BURST_STEPS ? 2 + step : 1;
        }
    }
}
