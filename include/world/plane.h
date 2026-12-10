/*
 * plane.[ch] - The red biplane Bernie flies in Aurora Ridge (the user, 2026-12-10: "Bernie will be flying an airplane... it can go up, down,
 * forwards and backwards", still a side view that flows left to right; the "backwards" was corrected the same day, see below).
 *
 * An aeroplane never flies backwards or hangs still (the user, 2026-12-10: "airplanes dont fly backwards... pressing LEFT should NOT move the plane
 * backwards, it should just move the sprite towards the left edge of the screen, but the rest of the scene continues to move forward, albeit much
 * slower"). It always flies forward at `speed`, and the scene flows by at that speed (`scroll`: the screen's left edge, which is what the camera
 * shows): PLANE_CRUISE_SPEED with nothing pressed, PLANE_FORWARD_SPEED with RIGHT, PLANE_SLOW_SPEED (half the pace, still forwards) with LEFT, easing between
 * them. On top of that the sprite slides across the screen with the stick (PLANE_SLIDE_*, on a little inertia, PLANE_ACCEL_X/DRAG_X): RIGHT to the right
 * edge, LEFT to the left edge, where it stays until the stick moves it again. Up and down are the same free flight as ever (PLANE_ACCEL_Y/DRAG_Y). It
 * never sits still either: the air carries it round on a slow weave in every direction (`drift`, PLANE_DRIFT_*), whatever the stick does. It always faces
 * right. It cannot leave the screen (PLANE_MIN_Y..PLANE_MAX_Y, PLANE_EDGE_MARGIN, PLANE_SCREEN_RIGHT_MARGIN), so at the end of the sky, where the scene stops, it reaches the right margin of the last screen and no further.
 *
 * The picture tilts with the climb (plane_pitch_step: two steps each way) and the head comes out of the cockpit wherever the tilt puts it
 * (plane_neck), so the engine and the painters agree where Bernie is. No SDL.
 */
#ifndef BERNIE_PLANE_H
#define BERNIE_PLANE_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/input.h"

typedef struct Plane {
    Vec2 pos;       /* the middle of the plane (and of its hitbox), world pixels */
    Vec2 vel;       /* px/s: what the stick has made of it ACROSS THE SCREEN (x: the slide) and up and down (y) */
    Vec2 drift;     /* px/s: the air's weave on top of it (a function of `age`); the plane moves by speed + vel + drift */
    float speed;    /* px/s: how fast it flies forward through the sky, always above zero; the scene flows by at this speed */
    float scroll;   /* world x of the left edge of the screen: it moves on by `speed` (to the end of the sky and no further) and the camera shows it */
    float age;      /* seconds in the air */
    float pitch;    /* the nose's tilt in steps (PLANE_PITCH_STEP_DEGREES each): + up (counter-clockwise), - down (clockwise); a spring that chases where the plane is going */
    float pitch_vel;/* steps/s */
    int cmd_x;      /* what the stick asked for in the last tick: +1 RIGHT (full throttle, slide right), -1 LEFT (throttle back, slide left), 0 */
    int cmd_y;      /* +1 down, -1 up, 0 (y grows downwards) */
} Plane;

/* A plane at cruising speed with its middle at `pos`, the screen starting at the start of the sky. */
void plane_init(Plane *plane, Vec2 pos);

/*
 * One tick of flight in a sky `world_w` px long seen through a screen `view_w` px wide. The scene scrolls on by the plane's speed (and stops at the end of
 * the sky); the sprite stays on the screen, between PLANE_EDGE_MARGIN and PLANE_SCREEN_RIGHT_MARGIN of its edges, and stops against them losing the slide it had
 * into them. `leaving` (the stage won) lets it fly on out of the right of the screen and the sky, to PLANE_EXIT_MARGIN past it. Up and down are fenced by
 * PLANE_MIN_Y and PLANE_MAX_Y the same way. Holding both of a pair asks for nothing.
 */
void plane_update(Plane *plane, const Input *input, float view_w, float world_w, bool leaving);

/* Its hitbox. */
Rect plane_rect(const Plane *plane);

/* How far it is tilted: the nose follows where it is going up or down (stick and weave together) on a lightly underdamped spring (PLANE_PITCH_STIFFNESS/DAMPING), so every change of tilt eases in with a touch of overshoot. Rounded to a picture: -PLANE_PITCH_STEPS (nose down, clockwise, sinking or diving) ..
 * +PLANE_PITCH_STEPS (nose up, counter-clockwise, rising); 0 level. */
int plane_pitch_step(const Plane *plane);

/* The tilt of a pitch step in degrees, nose up positive (a step is PLANE_PITCH_STEP_DEGREES). */
float plane_pitch_degrees(int step);

/* A point `(dx, dy)` from the middle of the level plane (x forward, y down), turned with tilt `step` (nose up counter-clockwise): the same offset, from the middle. */
Vec2 plane_turn(int step, float dx, float dy);

/* That point of the plane in world pixels, for the plane's own tilt. */
Vec2 plane_point(const Plane *plane, float dx, float dy);

/* Where the head comes out of the cockpit, in world pixels, for the plane's tilt. */
Vec2 plane_neck(const Plane *plane);

/* The middle of the plane parked at the end of Glimmer Lake, for a goal at tile (`goal_col`, `goal_row`): level, standing on the ice. */
Vec2 plane_parked_middle(int goal_col, int goal_row);

/* Its throttle: 0 at cruising speed, 1 at full throttle (PLANE_FORWARD_SPEED), -1 throttled right back (PLANE_SLOW_SPEED). Drives the engine's note, the wind and the scarf. */
float plane_throttle(const Plane *plane);

#endif /* BERNIE_PLANE_H */
