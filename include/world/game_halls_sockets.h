/*
 * game_halls_sockets.[ch] - The prism sockets: the Sunlight Hand Mirror's beam lights one, and it lays its bridge of light or holds its panel aside.
 */
#ifndef BERNIE_GAME_HALLS_SOCKETS_H
#define BERNIE_GAME_HALLS_SOCKETS_H

#include "world/game.h"

void game_update_halls_sockets(Game *game);

/* The box of the crystal in a socket, which a beam must strike. */
Rect game_halls_socket_rect(const HallsProp *prop);

#endif /* BERNIE_GAME_HALLS_SOCKETS_H */
