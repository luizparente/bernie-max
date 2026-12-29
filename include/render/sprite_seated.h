/*
 * sprite_seated.[ch] - Bernie and Claire sitting on the sledge, in Glacier Slide. They are NOT new characters: each is built from the very bitmaps of the standing
 *   one (his head, eyes, mouths, scarf-wound torso, arms and boots in sprite_bernie.c; her bangs, pigtail, dress, arms and red shoes in sprite_claire.c), put in a
 *   different place: the torso upright on the seat, the legs (the standing legs, one of them turned a quarter and drawn in the far leg's colours) stretched forward along
 *   the board, an arm out to the front or thrown up. Each file composes its own grid of glyphs (`bernie_seated_grid`, `claire_seated_grid`); this file turns the grid with the
 *   slope under the sledge (a RotSprite-style turn: the art is doubled twice by EPX, which keeps its corners and outlines whole, each pixel of the result takes the commonest glyph of 16 samples of the enlarged art, and at 0 degrees the grid is copied exactly; every pixel stays a hard square, nothing is smoothed) into one atlas sprite for each rider, look and tilt.
 *
 * A grid is SEATED_GRID squares wide and tall with the hip (the middle of the torso's bottom edge) at SEATED_HIP_X, SEATED_HIP_Y: the turn is about the hip, so a sprite
 * is drawn with its middle on the rider's seat.
 */
#ifndef BERNIE_SPRITE_SEATED_H
#define BERNIE_SPRITE_SEATED_H

#include "render/sprite_art.h"

#define SEATED_GRID 44
#define SEATED_HIP_X 22
#define SEATED_HIP_Y 22

/* How far the head sinks between the shoulders with an arm thrown up (the uppercut's own 3 px). */
#define SEATED_UP_SHRUG 3

/* Bernie's crown: how high above his hip the top of his head is (his torso 6 + his head 12). */
#define SEATED_BERNIE_CROWN 18

/* With an arm thrown up (SEAT_UP), where the arm is in the upright grid: the fist is 5 wide and 4 tall, the forearm under it a column in and 4 wide. */
#define SEATED_ARM_X (SEATED_HIP_X - 4)
#define SEATED_ARM_Y (SEATED_HIP_Y - 15)

typedef char SeatedGrid[SEATED_GRID][SEATED_GRID];

typedef enum SeatedRider {
    SEATED_BERNIE,
    SEATED_CLAIRE
} SeatedRider;

typedef enum SeatedLook {
    SEAT_RIDE,          /* eyes open, a smile, an arm out to the front (his on the rope, hers on his back) */
    SEAT_BLINK,         /* the same, eyes shut */
    SEAT_YELL,          /* wide eyes, mouth open: fast */
    SEAT_UP,            /* both of them throw an arm up: the hop and the flight */
    SEAT_THROW,         /* his throwing arm and the snowball in his fist (she keeps to SEAT_RIDE) */
    SEAT_WINCE          /* squinting, teeth set: a blow */
} SeatedLook;

/* The pieces a rider is made of, painted in this order: the far leg, the body (torso, head, hair, face, an arm), the near leg. The legs lie along the board and are turned with
 * the slope; the body sits up, leaning only a little with it (below), so he and she look as upright as they do in every other stage. */
typedef enum SeatedPart {
    SEAT_PART_FAR_LEG,
    SEAT_PART_BODY,
    SEAT_PART_NEAR_LEG
} SeatedPart;

/* Puts the seated sprites into the table of definitions. */
void seated_sprites_define(SpriteDef *defs);

/* The sprite of a rider in a look, turned `tilt` radians clockwise on the screen (the slope's angle: the nose down the hill is positive); the nearest step. */
SpriteId sprite_seated(SeatedRider rider, SeatedLook look, float tilt);

/* How far the body of the sprite chosen for `tilt` leans, radians (the same sense as `tilt`): SLIDE_RIDER_LEAN of the legs' turn, in steps of a few degrees, at most SLIDE_RIDER_LEAN_MAX_DEG. */
float sprite_seated_body_lean(float tilt);

/* What the composers (sprite_bernie.c, sprite_claire.c) put a grid together with. */
void seated_clear(SeatedGrid grid);
void seated_put(SeatedGrid grid, const Bitmap *bitmap, int x, int y);
/* A raised arm bitmap with its top row at y, its last row (the sleeve) repeated down to row `to_y`, so the arm runs unbroken into the shoulder. */
void seated_put_arm_up(SeatedGrid grid, const Bitmap *bitmap, int x, int y, int to_y);
/* One leg of a standing-legs bitmap (columns first_col .. first_col + cols - 1), turned a quarter counter-clockwise: its top row (the hip) is the left column, its sole the right. `far`: in the far leg's colours. */
void seated_put_leg(SeatedGrid grid, const Bitmap *bitmap, int first_col, int cols, int x, int y, bool far);

#endif /* BERNIE_SPRITE_SEATED_H */
