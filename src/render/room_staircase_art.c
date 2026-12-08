#include "render/room_staircase_painters.h"

#include "world/room_staircase.h"

/* The painters of this room's own kinds, indexed by kind - ROOM_KIND_STAIRCASE (the same order as StaircaseKind). */
static const RoomPainter k_painters[STAIRCASE_KIND_COUNT - ROOM_KIND_STAIRCASE] = {
    [STAIRCASE_WALL - ROOM_KIND_STAIRCASE] = { room_staircase_wall_paint, false },
    [STAIRCASE_FLOOR - ROOM_KIND_STAIRCASE] = { room_staircase_floor_paint, false },
    [STAIRCASE_BEAM - ROOM_KIND_STAIRCASE] = { room_staircase_beam_paint, false },
    [STAIRCASE_PICTURE - ROOM_KIND_STAIRCASE] = { room_staircase_picture_paint, true },
    [STAIRCASE_DOOR - ROOM_KIND_STAIRCASE] = { room_staircase_door_paint, true },
    [STAIRCASE_MAT - ROOM_KIND_STAIRCASE] = { room_staircase_mat_paint, false },
    [STAIRCASE_STAIRS - ROOM_KIND_STAIRCASE] = { room_staircase_stairs_paint, true },
    [STAIRCASE_LANDING - ROOM_KIND_STAIRCASE] = { room_staircase_landing_paint, false },
    [STAIRCASE_BANISTER - ROOM_KIND_STAIRCASE] = { room_staircase_banister_paint, false },
    [STAIRCASE_GATE - ROOM_KIND_STAIRCASE] = { room_staircase_gate_paint, true },
    [STAIRCASE_DRESSER - ROOM_KIND_STAIRCASE] = { room_staircase_dresser_paint, true },
    [STAIRCASE_BAG - ROOM_KIND_STAIRCASE] = { room_staircase_bag_paint, true },
    [STAIRCASE_PLANT - ROOM_KIND_STAIRCASE] = { room_staircase_plant_paint, true },
};

static const RoomPainterSet k_set = { k_painters, STAIRCASE_KIND_COUNT - ROOM_KIND_STAIRCASE };

/* This room\'s painters, for room_art.c. */
const RoomPainterSet *room_staircase_painters(void)
{
    return &k_set;
}
