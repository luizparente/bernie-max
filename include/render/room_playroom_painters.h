/*
 * room_playroom_painters.h - The painters of the playroom's own pieces, one per file (room_playroom_<thing>.c); the table
 *   that lists them (and says which are outlined) is room_playroom_painters in room_playroom_art.c.
 */
#ifndef BERNIE_ROOM_PLAYROOM_PAINTERS_H
#define BERNIE_ROOM_PLAYROOM_PAINTERS_H

#include "render/room_painters.h"
#include "render/room_playroom_colors.h"

void room_playroom_wall_paint(const RoomPen *pen, int variant);
void room_playroom_floor_paint(const RoomPen *pen, int variant);
void room_playroom_window_paint(const RoomPen *pen, int variant);
void room_playroom_window_sticker_paint(const RoomPen *pen, int variant);
void room_playroom_window_lights_paint(const RoomPen *pen, int variant);
void room_playroom_rainbow_paint(const RoomPen *pen, int variant);
void room_playroom_fan_paint(const RoomPen *pen, int variant);
void room_playroom_truck_paint(const RoomPen *pen, int variant);
void room_playroom_blocks_paint(const RoomPen *pen, int variant);
void room_playroom_kitchen_paint(const RoomPen *pen, int variant);
void room_playroom_piano_paint(const RoomPen *pen, int variant);
void room_playroom_dollhouse_paint(const RoomPen *pen, int variant);
void room_playroom_robot_paint(const RoomPen *pen, int variant);
void room_playroom_cubby_paint(const RoomPen *pen, int variant);
void room_playroom_books_paint(const RoomPen *pen, int variant);
void room_playroom_plush_paint(const RoomPen *pen, int variant);
void room_playroom_tub_paint(const RoomPen *pen, int variant);
void room_playroom_door_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_PLAYROOM_PAINTERS_H */
