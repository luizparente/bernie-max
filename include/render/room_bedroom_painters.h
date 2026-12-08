/*
 * room_bedroom_painters.h - The painters of the bedroom's own kinds of piece (world/room_bedroom.h), one per file
 *   (room_bedroom_<thing>.c). Each paints one piece into the box its pen gives it, in the look `variant` asks for;
 *   the table that lists them, and which are outlined, is in room_bedroom_art.c.
 */
#ifndef BERNIE_ROOM_BEDROOM_PAINTERS_H
#define BERNIE_ROOM_BEDROOM_PAINTERS_H

#include "render/room_pen.h"

void room_bedroom_wall_paint(const RoomPen *pen, int variant);
void room_bedroom_floor_paint(const RoomPen *pen, int variant);
void room_bedroom_light_paint(const RoomPen *pen, int variant);
void room_bedroom_doorway_paint(const RoomPen *pen, int variant);
void room_bedroom_door_paint(const RoomPen *pen, int variant);
void room_bedroom_crib_paint(const RoomPen *pen, int variant);
void room_bedroom_headboard_paint(const RoomPen *pen, int variant);
void room_bedroom_bed_paint(const RoomPen *pen, int variant);
void room_bedroom_pillow_paint(const RoomPen *pen, int variant);
void room_bedroom_shelf_paint(const RoomPen *pen, int variant);
void room_bedroom_ornament_paint(const RoomPen *pen, int variant);
void room_bedroom_table_paint(const RoomPen *pen, int variant);
void room_bedroom_window_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_BEDROOM_PAINTERS_H */
