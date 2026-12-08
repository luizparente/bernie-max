/*
 * room_upper_staircase_painters.h - The painters of the landing's own pieces (UpperStaircaseKind, world/room_upper_staircase.h),
 *   one per file (room_upper_staircase_<thing>.c); the table that lists them is in room_upper_staircase_art.c.
 *   Each paints its piece into the box its pen gives it, in the look `variant` asks for.
 */
#ifndef BERNIE_ROOM_UPPER_STAIRCASE_PAINTERS_H
#define BERNIE_ROOM_UPPER_STAIRCASE_PAINTERS_H

#include "render/room_painters.h"

/* The white casing of a door or a doorway, CASING_W wide, over the pen's whole box (room_upper_staircase_casing.c). */
#define CASING_W 4
void room_upper_staircase_casing_paint(const RoomPen *pen);

void room_upper_staircase_wall_paint(const RoomPen *pen, int variant);
void room_upper_staircase_carpet_paint(const RoomPen *pen, int variant);
void room_upper_staircase_doorway_paint(const RoomPen *pen, int variant);
void room_upper_staircase_door_paint(const RoomPen *pen, int variant);
void room_upper_staircase_picture_paint(const RoomPen *pen, int variant);
void room_upper_staircase_pendants_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_UPPER_STAIRCASE_PAINTERS_H */
