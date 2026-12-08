#include "world/house.h"

#include <stddef.h>
#include <string.h>

#include "world/livingroom.h"
#include "world/room_staircase.h"
#include "world/room_upper_staircase.h"
#include "world/room_bedroom.h"
#include "world/room_playroom.h"
#include "world/room_kitchen.h"

/* How to get at each room's data: one accessor each, from the room's own file. */
static const RoomDef *(*const k_rooms[HOUSE_ROOM_COUNT])(void) = {
    [HOUSE_LIVING_ROOM] = room_living_room,
    [HOUSE_STAIRCASE] = room_staircase,
    [HOUSE_UPPER_STAIRCASE] = room_upper_staircase,
    [HOUSE_BEDROOM] = room_bedroom,
    [HOUSE_PLAYROOM] = room_playroom,
    [HOUSE_KITCHEN] = room_kitchen,
};

const RoomDef *house_room(HouseRoom room)
{
    return (int)room >= 0 && room < HOUSE_ROOM_COUNT ? k_rooms[room]() : NULL;
}

bool house_room_find(const char *key, HouseRoom *room)
{
    for (int i = 0; key != NULL && room != NULL && i < HOUSE_ROOM_COUNT; i++) {
        if (strcmp(k_rooms[i]()->key, key) == 0) {
            *room = (HouseRoom)i;
            return true;
        }
    }
    return false;
}

const RoomPiece *house_room_pieces(HouseRoom room, int *count)
{
    const RoomDef *def = house_room(room);
    if (count != NULL) {
        *count = def != NULL ? def->piece_count : 0;
    }
    return def != NULL ? def->pieces : NULL;
}

bool house_room_load(HouseRoom room, TileMap *map, Vec2 *spawn)
{
    const RoomDef *def = house_room(room);
    if (def == NULL || map == NULL || spawn == NULL) {
        return false;
    }
    return tilemap_load_ascii(map, def->rows, def->row_count, spawn);
}
