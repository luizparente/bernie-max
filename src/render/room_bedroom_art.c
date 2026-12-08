#include "render/room_painters.h"

#include "render/room_bedroom_painters.h"
#include "world/room_bedroom.h"

/* The painters of this room's own kinds, indexed by kind - ROOM_KIND_BEDROOM: one row for every BedroomKind. */
static const RoomPainter k_painters[BEDROOM_KIND_COUNT - ROOM_KIND_BEDROOM] = {
    [BEDROOM_WALL - ROOM_KIND_BEDROOM] = { room_bedroom_wall_paint, false },
    [BEDROOM_FLOOR - ROOM_KIND_BEDROOM] = { room_bedroom_floor_paint, false },
    [BEDROOM_LIGHT - ROOM_KIND_BEDROOM] = { room_bedroom_light_paint, false },
    [BEDROOM_DOORWAY - ROOM_KIND_BEDROOM] = { room_bedroom_doorway_paint, true },
    [BEDROOM_DOOR - ROOM_KIND_BEDROOM] = { room_bedroom_door_paint, true },
    [BEDROOM_CRIB - ROOM_KIND_BEDROOM] = { room_bedroom_crib_paint, true },
    [BEDROOM_HEADBOARD - ROOM_KIND_BEDROOM] = { room_bedroom_headboard_paint, true },
    [BEDROOM_BED - ROOM_KIND_BEDROOM] = { room_bedroom_bed_paint, true },
    [BEDROOM_PILLOW - ROOM_KIND_BEDROOM] = { room_bedroom_pillow_paint, true },
    [BEDROOM_SHELF - ROOM_KIND_BEDROOM] = { room_bedroom_shelf_paint, true },
    [BEDROOM_ORNAMENT - ROOM_KIND_BEDROOM] = { room_bedroom_ornament_paint, true },
    [BEDROOM_TABLE - ROOM_KIND_BEDROOM] = { room_bedroom_table_paint, true },
    [BEDROOM_WINDOW - ROOM_KIND_BEDROOM] = { room_bedroom_window_paint, true },
};

static const RoomPainterSet k_set = { k_painters, (int)(sizeof k_painters / sizeof k_painters[0]) };

/* This room\'s painters, for room_art.c. */
const RoomPainterSet *room_bedroom_painters(void)
{
    return &k_set;
}
