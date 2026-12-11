/*
 * sprite_biplane.[ch] - The red biplane: the one Bernie finds at the end of Glimmer Lake and flies in Aurora Ridge (the user, 2026-12-10: "the same
 *   one he found at the end of the lake... we want it red as the primary color", after a reference sprite: a round gold cowling, a long body
 *   that narrows towards the tail with diagonal light streaks, two slim wings on slanted struts, an open cockpit, a striped tail fin and a big
 *   wheel on a leg).
 *
 * Facing right, seen from the side, sized for Bernie: only his head (14 px wide, with his tuft 16 tall) comes out of the cockpit, so the cockpit
 * is 18 px across and the wing is 16 px above it. The body is red, the wings, cowling and tail-plane the reference's warm gold.
 *
 * PLANE_PITCH_STEPS * 2 + 1 sprites, one for each tilt the plane can have (plane.h): the picture is the same shapes turned about the plane's middle,
 * sampled per pixel, so a tilted plane is as clean as a level one (nothing is rotated after being drawn). The propeller, wheel hub, head and scarf are
 * not in them: the draw calls put them where `plane_turn` (plane.h) says, which turns a point of the level picture with the same tilt.
 */
#ifndef BERNIE_SPRITE_BIPLANE_H
#define BERNIE_SPRITE_BIPLANE_H

#include "core/geometry.h"
#include "core/tuning.h"
#include "render/sprite_art.h"

#define BIPLANE_FRAMES (2 * PLANE_PITCH_STEPS + 1)
#define BIPLANE_W 116           /* each frame's cell: room for the biggest tilt */
#define BIPLANE_H 88
#define BIPLANE_MIDDLE_X 58     /* the plane's middle (the point it turns about) in the cell */
#define BIPLANE_MIDDLE_Y 48

/* Points of the level picture, as offsets from the plane's middle (x forward, y down). */
#define BIPLANE_HUB_DX 40.0f    /* the propeller's hub (the spinner's middle) */
#define BIPLANE_HUB_DY 1.0f
#define BIPLANE_WHEEL_DX 4.0f   /* the wheel's centre */
#define BIPLANE_WHEEL_DY 20.0f
#define BIPLANE_TAIL_DX -48.0f      /* the tip of the tail */
#define BIPLANE_WHEEL_BOTTOM_DY 25.5f   /* the underside of the tyre */

/* The colour (0xRRGGBB, or -1 for none) of the level picture at an offset (dx, dy) from the plane's middle, and the part's depth (0 the front) and group: the same shapes the nine tilts are painted from, for the one that tumbles (draw_plane_tumble.h) to be painted from at any angle. */
int biplane_colour(float dx, float dy, int *depth, int *group);

/* Puts this thing's sprites into the table of definitions. */
void biplane_sprites_define(SpriteDef *defs);

#endif /* BERNIE_SPRITE_BIPLANE_H */
