/*
 * room_kitchen_painters.h - The painters of the kitchen's own pieces (render/room_kitchen_<thing>.c, listed in
 *   the table of room_kitchen_art.c), and the two small things its cabinets share (room_kitchen_panel.c).
 *   Each paints one piece into the box its pen gives it, like every painter (room_painters.h).
 */
#ifndef BERNIE_ROOM_KITCHEN_PAINTERS_H
#define BERNIE_ROOM_KITCHEN_PAINTERS_H

#include <stdbool.h>

#include "render/room_painters.h"

/* A painted cabinet door at (x, y), w x h: a raised panel in a frame, its top an arch when `arched`. */
void kitchen_door_face(const RoomPen *pen, int x, int y, int w, int h, bool arched);

/* The crown moulding along the top of a wall cabinet (KITCHEN_CROWN_H rows) and of the pantry, w wide. */
#define KITCHEN_CROWN_H 5
void kitchen_crown(const RoomPen *pen, int w);

/* The black bar handle: 2 pixels thick, `len` long, standing (v) or lying (h), lit on its upper right. */
void kitchen_bar_v(const RoomPen *pen, int x, int y, int len);
void kitchen_bar_h(const RoomPen *pen, int x, int y, int len);

void room_kitchen_wall_paint(const RoomPen *pen, int variant);
void room_kitchen_floor_paint(const RoomPen *pen, int variant);
void room_kitchen_backsplash_paint(const RoomPen *pen, int variant);
void room_kitchen_upper_paint(const RoomPen *pen, int variant);
void room_kitchen_base_paint(const RoomPen *pen, int variant);
void room_kitchen_drawers_paint(const RoomPen *pen, int variant);
void room_kitchen_dishwasher_paint(const RoomPen *pen, int variant);
void room_kitchen_counter_paint(const RoomPen *pen, int variant);
void room_kitchen_sink_paint(const RoomPen *pen, int variant);
void room_kitchen_faucet_paint(const RoomPen *pen, int variant);
void room_kitchen_air_fryer_paint(const RoomPen *pen, int variant);
void room_kitchen_coffee_maker_paint(const RoomPen *pen, int variant);
void room_kitchen_blender_paint(const RoomPen *pen, int variant);
void room_kitchen_cup_paint(const RoomPen *pen, int variant);
void room_kitchen_slider_paint(const RoomPen *pen, int variant);
void room_kitchen_tower_paint(const RoomPen *pen, int variant);
void room_kitchen_mat_paint(const RoomPen *pen, int variant);
void room_kitchen_pantry_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_KITCHEN_PAINTERS_H */
