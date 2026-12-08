#include "render/room_kitchen_painters.h"

#include "world/room_kitchen.h"

/* The painters of this room's own kinds, indexed by kind - ROOM_KIND_KITCHEN: one row for every KitchenKind (the wall, the
 * floor, the backsplash, the mat and the flat sink are not outlined; the rest, the furniture and what stands on it, is). */
static const RoomPainter k_painters[KITCHEN_KIND_COUNT - ROOM_KIND_KITCHEN] = {
    [KITCHEN_WALL - ROOM_KIND_KITCHEN] = { room_kitchen_wall_paint, false },
    [KITCHEN_FLOOR - ROOM_KIND_KITCHEN] = { room_kitchen_floor_paint, false },
    [KITCHEN_BACKSPLASH - ROOM_KIND_KITCHEN] = { room_kitchen_backsplash_paint, false },
    [KITCHEN_UPPER - ROOM_KIND_KITCHEN] = { room_kitchen_upper_paint, true },
    [KITCHEN_BASE - ROOM_KIND_KITCHEN] = { room_kitchen_base_paint, true },
    [KITCHEN_DRAWERS - ROOM_KIND_KITCHEN] = { room_kitchen_drawers_paint, true },
    [KITCHEN_DISHWASHER - ROOM_KIND_KITCHEN] = { room_kitchen_dishwasher_paint, true },
    [KITCHEN_COUNTER - ROOM_KIND_KITCHEN] = { room_kitchen_counter_paint, true },
    [KITCHEN_SINK - ROOM_KIND_KITCHEN] = { room_kitchen_sink_paint, false },
    [KITCHEN_FAUCET - ROOM_KIND_KITCHEN] = { room_kitchen_faucet_paint, true },
    [KITCHEN_AIR_FRYER - ROOM_KIND_KITCHEN] = { room_kitchen_air_fryer_paint, true },
    [KITCHEN_COFFEE_MAKER - ROOM_KIND_KITCHEN] = { room_kitchen_coffee_maker_paint, true },
    [KITCHEN_BLENDER - ROOM_KIND_KITCHEN] = { room_kitchen_blender_paint, true },
    [KITCHEN_CUP - ROOM_KIND_KITCHEN] = { room_kitchen_cup_paint, true },
    [KITCHEN_SLIDER - ROOM_KIND_KITCHEN] = { room_kitchen_slider_paint, true },
    [KITCHEN_TOWER - ROOM_KIND_KITCHEN] = { room_kitchen_tower_paint, true },
    [KITCHEN_MAT - ROOM_KIND_KITCHEN] = { room_kitchen_mat_paint, false },
    [KITCHEN_PANTRY - ROOM_KIND_KITCHEN] = { room_kitchen_pantry_paint, true },
};

static const RoomPainterSet k_set = { k_painters, KITCHEN_KIND_COUNT - ROOM_KIND_KITCHEN };

/* This room\'s painters, for room_art.c. */
const RoomPainterSet *room_kitchen_painters(void)
{
    return &k_set;
}
