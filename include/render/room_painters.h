/*
 * room_painters.h - The painters of the living room's pieces, one per file (room_<thing>.c).
 *
 * Each paints one piece into the box its pen gives it (the box of the RoomPiece in
 * world/livingroom.h) in the look `variant` asks for, and leaves what is outside it alone.
 * The table that says which painter a kind of piece has, and which of them are outlined, is
 * in room_art.c (the shared kinds) and room_<name>_art.c (a room's own).
 */
#ifndef BERNIE_ROOM_PAINTERS_H
#define BERNIE_ROOM_PAINTERS_H

#include <stdbool.h>

#include "render/room_pen.h"

typedef void (*RoomPaintFn)(const RoomPen *pen, int variant);

/* A kind of piece's painter, and whether it is outlined (in a dark shade of its own colours). */
typedef struct RoomPainter {
    RoomPaintFn paint;
    bool outlined;
} RoomPainter;

/* The painters of one room's own kinds: `painters[kind - ROOM_KIND_<ROOM>]`, `count` of them. */
typedef struct RoomPainterSet {
    const RoomPainter *painters;
    int count;
} RoomPainterSet;

/* One per room but the living room (its kinds are the shared ones, below): each in its room_<name>_art.c. */
const RoomPainterSet *room_staircase_painters(void);
const RoomPainterSet *room_upper_staircase_painters(void);
const RoomPainterSet *room_bedroom_painters(void);
const RoomPainterSet *room_playroom_painters(void);
const RoomPainterSet *room_kitchen_painters(void);

/* The painter of a kind of piece (a shared one, or one of a room's own); NULL for a kind nothing paints. */
const RoomPainter *room_painter(int kind);

void room_wall_paint(const RoomPen *pen, int variant);
void room_floor_paint(const RoomPen *pen, int variant);
void room_ceiling_light_paint(const RoomPen *pen, int variant);
void room_window_paint(const RoomPen *pen, int variant);
void room_wreath_paint(const RoomPen *pen, int variant);
void room_picture_paint(const RoomPen *pen, int variant);
void room_plate_paint(const RoomPen *pen, int variant);
void room_lamp_paint(const RoomPen *pen, int variant);
void room_rug_paint(const RoomPen *pen, int variant);
void room_shadow_paint(const RoomPen *pen, int variant);
void room_chair_front_paint(const RoomPen *pen, int variant);
void room_tree_paint(const RoomPen *pen, int variant);
void room_sofa_paint(const RoomPen *pen, int variant);
void room_pillow_paint(const RoomPen *pen, int variant);
void room_plush_paint(const RoomPen *pen, int variant);
void room_basket_paint(const RoomPen *pen, int variant);
void room_gift_paint(const RoomPen *pen, int variant);
void room_chair_side_paint(const RoomPen *pen, int variant);
void room_table_paint(const RoomPen *pen, int variant);
void room_runner_paint(const RoomPen *pen, int variant);
void room_cup_paint(const RoomPen *pen, int variant);
void room_papers_paint(const RoomPen *pen, int variant);
void room_vase_paint(const RoomPen *pen, int variant);
void room_bench_paint(const RoomPen *pen, int variant);
void room_door_paint(const RoomPen *pen, int variant);

#endif /* BERNIE_ROOM_PAINTERS_H */
