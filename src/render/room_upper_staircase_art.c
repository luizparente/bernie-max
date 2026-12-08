#include "render/room_upper_staircase_painters.h"

#include "world/room_upper_staircase.h"

/* The painters of this room's own kinds, indexed by kind - ROOM_KIND_UPPER_STAIRCASE (the order of UpperStaircaseKind). */
static const RoomPainter k_painters[UPPER_STAIRCASE_KINDS] = {
    [UPPER_STAIRCASE_KIND_WALL - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_wall_paint, false },
    [UPPER_STAIRCASE_KIND_CARPET - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_carpet_paint, false },
    [UPPER_STAIRCASE_KIND_DOORWAY - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_doorway_paint, false },
    [UPPER_STAIRCASE_KIND_DOOR - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_door_paint, true },
    [UPPER_STAIRCASE_KIND_PICTURE - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_picture_paint, true },
    [UPPER_STAIRCASE_KIND_PENDANTS - ROOM_KIND_UPPER_STAIRCASE] = { room_upper_staircase_pendants_paint, false },
};

static const RoomPainterSet k_set = { k_painters, UPPER_STAIRCASE_KINDS };

/* This room\'s painters, for room_art.c. */
const RoomPainterSet *room_upper_staircase_painters(void)
{
    return &k_set;
}
