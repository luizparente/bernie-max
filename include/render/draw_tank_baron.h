/*
 * draw_tank_baron.[ch] - The Sugar Plum Baron, who drives the Cannon Tank: a little villain standing in the turret's hatch in profile, facing the way the cannon points.
 * He is hand-drawn from bitmaps like the sprites, not built from shapes: a tall plum top hat with a gold-buckled band and a pink plume, a stern face with a scowling
 * brow, a red-ringed eye, a beak of a nose, a great cream moustache with curled tips and a pointed goatee, a white ruffled cravat, a raspberry coat with a high dark collar,
 * gold epaulet and buttons. His face is one of TANK_FACE_COUNT (scowl, blink, roar, alarm, pain, dizzy, sleep), chosen from what the tank is doing; the more the tank has
 * been hurt, the worse he looks (a bruise, a plaster, a dented hat). He is painted per pixel like the tank (see draw_tank_look.h).
 */
#ifndef BERNIE_DRAW_TANK_BARON_H
#define BERNIE_DRAW_TANK_BARON_H

#include "render/draw_tank_look.h"

/* Where he stands: the bitmap's first column is this far right of the tank's middle, and its top row this far up from its feet. */
#define BARON_X0     (-3)
#define BARON_TOP_UP 51
/* The row up from the tank's feet where his waist is hidden by the hatch's rim. */
#define BARON_WAIST_UP 32

/* The colour of the Baron's pixel at (x right of the tank's middle, up from its feet); TANK_NONE where he is not. */
uint32_t tank_baron_pixel(const TankLook *look, int x, int up);

#endif /* BERNIE_DRAW_TANK_BARON_H */
