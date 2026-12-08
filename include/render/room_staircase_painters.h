/*
 * room_staircase_painters.h - The painters of the entrance hall's own pieces (world/room_staircase.h), one per
 *   file (room_staircase_<thing>.c). Same contract as room_painters.h: each paints its piece into the box its pen gives it.
 */
#ifndef BERNIE_ROOM_STAIRCASE_PAINTERS_H
#define BERNIE_ROOM_STAIRCASE_PAINTERS_H

#include "render/room_painters.h"

void room_staircase_wall_paint(const RoomPen *pen, int variant);
void room_staircase_floor_paint(const RoomPen *pen, int variant);
void room_staircase_beam_paint(const RoomPen *pen, int variant);
void room_staircase_picture_paint(const RoomPen *pen, int variant);
void room_staircase_door_paint(const RoomPen *pen, int variant);
void room_staircase_mat_paint(const RoomPen *pen, int variant);
void room_staircase_stairs_paint(const RoomPen *pen, int variant);
void room_staircase_landing_paint(const RoomPen *pen, int variant);
void room_staircase_banister_paint(const RoomPen *pen, int variant);
void room_staircase_gate_paint(const RoomPen *pen, int variant);
void room_staircase_dresser_paint(const RoomPen *pen, int variant);
void room_staircase_bag_paint(const RoomPen *pen, int variant);
void room_staircase_plant_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_STAIRCASE_PAINTERS_H */
