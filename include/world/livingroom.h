/*
 * livingroom.h - The living room: where the first stage begins (design in progress).
 *
 * One hand-made room, a flat classic-platformer view of the real one (two photographs of
 * it, joined into one wider room): the window with its string of lights at the left, the
 * floor lamp, the dark leather sofa with its pillows and the plush doll, the Christmas tree
 * and the presents at its foot, the dining table with its plaid runner, the bench, the
 * chairs and the framed picture over it, and the barn door at the right.
 *
 * Bernie is small in it (22 px; the furniture is drawn at about two thirds of real size so he is
 * not a speck, see the scale in livingroom.c), so the furniture is what he climbs:
 * the sofa, the presents, a chair seat and the table are the steps of a path from the window
 * to the door. This file holds what the PLAYER meets (the solid blocks, as ASCII like
 * levels.h, and where he starts) and WHAT STANDS WHERE (the pieces, in pixels, in the order
 * they are painted: back to front). How each piece looks is the renderer's business
 * (render/room_art.h); that the two agree is what the pieces and the blocks here are for
 * (tests/test_livingroom.c checks that the sofa, the table and the chairs are painted where
 * the solid blocks are).
 *
 * It is one room of the house (`--stage house`, housewalk.h); where in the game it finally
 * belongs is still to be decided, which is why nothing else knows about it yet but the Game
 * (`living_room`) that tells the renderer what to draw.
 */
#ifndef BERNIE_LIVINGROOM_H
#define BERNIE_LIVINGROOM_H

#include "world/house.h"

/* The room is as wide as the widest screen, so the camera never shows past its walls. */
#define LIVING_ROOM_COLS 64

/* The living room: its blocks and its pieces (see house.h for how to load and read them). */
const RoomDef *room_living_room(void);

#endif /* BERNIE_LIVINGROOM_H */
