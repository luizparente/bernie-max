#include "render/room_playroom_painters.h"

#include "world/room_playroom.h"

/* The painters of this room's own kinds, indexed by kind - ROOM_KIND_PLAYROOM (the order of PlayroomKind). */
static const RoomPainter k_painters[PLAYROOM_KIND_COUNT - ROOM_KIND_PLAYROOM] = {
    [PLAYROOM_WALL - ROOM_KIND_PLAYROOM] = { room_playroom_wall_paint, false },
    [PLAYROOM_FLOOR - ROOM_KIND_PLAYROOM] = { room_playroom_floor_paint, false },
    [PLAYROOM_WINDOW - ROOM_KIND_PLAYROOM] = { room_playroom_window_paint, true },
    [PLAYROOM_WINDOW_STICKER - ROOM_KIND_PLAYROOM] = { room_playroom_window_sticker_paint, false },
    [PLAYROOM_WINDOW_LIGHTS - ROOM_KIND_PLAYROOM] = { room_playroom_window_lights_paint, false },
    [PLAYROOM_RAINBOW - ROOM_KIND_PLAYROOM] = { room_playroom_rainbow_paint, false },
    [PLAYROOM_FAN - ROOM_KIND_PLAYROOM] = { room_playroom_fan_paint, true },
    [PLAYROOM_TRUCK - ROOM_KIND_PLAYROOM] = { room_playroom_truck_paint, true },
    [PLAYROOM_BLOCKS - ROOM_KIND_PLAYROOM] = { room_playroom_blocks_paint, true },
    [PLAYROOM_KITCHEN - ROOM_KIND_PLAYROOM] = { room_playroom_kitchen_paint, true },
    [PLAYROOM_PIANO - ROOM_KIND_PLAYROOM] = { room_playroom_piano_paint, true },
    [PLAYROOM_DOLLHOUSE - ROOM_KIND_PLAYROOM] = { room_playroom_dollhouse_paint, true },
    [PLAYROOM_ROBOT - ROOM_KIND_PLAYROOM] = { room_playroom_robot_paint, true },
    [PLAYROOM_CUBBY - ROOM_KIND_PLAYROOM] = { room_playroom_cubby_paint, true },
    [PLAYROOM_BOOKS - ROOM_KIND_PLAYROOM] = { room_playroom_books_paint, true },
    [PLAYROOM_PLUSH - ROOM_KIND_PLAYROOM] = { room_playroom_plush_paint, true },
    [PLAYROOM_TUB - ROOM_KIND_PLAYROOM] = { room_playroom_tub_paint, true },
    [PLAYROOM_DOOR - ROOM_KIND_PLAYROOM] = { room_playroom_door_paint, true },
};

static const RoomPainterSet k_set = { k_painters, PLAYROOM_KIND_COUNT - ROOM_KIND_PLAYROOM };

/* This room\'s painters, for room_art.c. */
const RoomPainterSet *room_playroom_painters(void)
{
    return &k_set;
}
