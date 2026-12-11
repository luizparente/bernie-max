/*
 * plane.[ch] - The red biplane Bernie flies (see plane.h).
 */
#include "world/plane.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#define TAU_F 6.28318530718f

void plane_init(Plane *plane, Vec2 pos)
{
    *plane = (Plane){ .pos = pos, .speed = PLANE_CRUISE_SPEED };
}

/* One axis: toward `target` at `accel`; with no target (0) down to rest at `drag`; against its own way, the engine and the air together. */
static float steer(float vel, float target, float accel, float drag)
{
    float rate = accel;
    if (target == 0.0f) {
        rate = drag;
    } else if (vel * target < 0.0f) {
        rate = accel + drag;
    }
    return approachf(vel, target, rate * TICK_DT);
}

/* The air's weave at `age` seconds: two sines of different periods on each axis, so it wanders and does not repeat. */
static Vec2 weave(float age)
{
    const float x = 0.6f * sinf(TAU_F * age / PLANE_DRIFT_PERIOD_X_A) + 0.4f * sinf(TAU_F * age / PLANE_DRIFT_PERIOD_X_B + 1.3f);
    const float y = 0.65f * sinf(TAU_F * age / PLANE_DRIFT_PERIOD_Y_A) + 0.35f * sinf(TAU_F * age / PLANE_DRIFT_PERIOD_Y_B + 0.7f);
    return (Vec2){ x * PLANE_DRIFT_SPEED_X, y * PLANE_DRIFT_SPEED_Y };
}

/* -1, 0 or +1 from a pair of buttons (both is none). */
static int axis(const Input *input, Button negative, Button positive)
{
    return (input_is_held(input, positive) ? 1 : 0) - (input_is_held(input, negative) ? 1 : 0);
}

/* Where the nose wants to point, in steps: by how fast it is rising (+) or sinking (-), a full tilt at the stick's own speeds. */
static float pitch_target(const Plane *plane)
{
    const float vy = plane->vel.y + plane->drift.y;
    const float share = vy < 0.0f ? -vy / PLANE_CLIMB_SPEED : -vy / PLANE_DIVE_SPEED;
    return clampf(share * (float)PLANE_PITCH_STEPS, -(float)PLANE_PITCH_STEPS, (float)PLANE_PITCH_STEPS);
}

/* The scene flows on at the plane's speed, whatever the plane is doing (to the end of the sky and no further). */
static void flow_on(Plane *plane, float want_speed, float view_w, float world_w)
{
    plane->speed = approachf(plane->speed, want_speed, PLANE_THROTTLE_ACCEL * TICK_DT);
    plane->scroll = clampf(plane->scroll + plane->speed * TICK_DT, 0.0f, world_w - view_w);
}

/* One tick of the plane in the air: the stick, the weave, the tilt, the fences. */
static void fly(Plane *plane, const Input *input, float view_w, float world_w, bool leaving)
{
    plane->cmd_x = axis(input, BUTTON_LEFT, BUTTON_RIGHT);
    plane->cmd_y = axis(input, BUTTON_UP, BUTTON_DOWN);

    /* The throttle: it always flies forward, a different speed for each key. */
    const float want_speed = plane->cmd_x > 0 ? PLANE_FORWARD_SPEED : (plane->cmd_x < 0 ? PLANE_SLOW_SPEED : PLANE_CRUISE_SPEED);
    plane->speed = approachf(plane->speed, want_speed, PLANE_THROTTLE_ACCEL * TICK_DT);
    /* The slide across the screen and the climb or dive. */
    const float want_slide = plane->cmd_x > 0 ? PLANE_SLIDE_RIGHT_SPEED : (plane->cmd_x < 0 ? -PLANE_SLIDE_LEFT_SPEED : 0.0f);
    const float want_y = plane->cmd_y > 0 ? PLANE_DIVE_SPEED : (plane->cmd_y < 0 ? -PLANE_CLIMB_SPEED : 0.0f);
    plane->vel.x = steer(plane->vel.x, want_slide, PLANE_ACCEL_X, PLANE_DRAG_X);
    plane->vel.y = steer(plane->vel.y, want_y, PLANE_ACCEL_Y, PLANE_DRAG_Y);

    plane->drift = weave(plane->age);
    plane->pitch_vel += (PLANE_PITCH_STIFFNESS * (pitch_target(plane) - plane->pitch) - PLANE_PITCH_DAMPING * plane->pitch_vel) * TICK_DT;
    plane->pitch += plane->pitch_vel * TICK_DT;

    plane->scroll = clampf(plane->scroll + plane->speed * TICK_DT, 0.0f, world_w - view_w);
    plane->pos.x += (plane->speed + plane->vel.x + plane->drift.x) * TICK_DT;
    plane->pos.y += (plane->vel.y + plane->drift.y) * TICK_DT;

    const float min_x = plane->scroll + PLANE_EDGE_MARGIN;
    const float max_x = leaving ? world_w + PLANE_EXIT_MARGIN : plane->scroll + view_w - PLANE_SCREEN_RIGHT_MARGIN;
    if (plane->pos.x < min_x || plane->pos.x > max_x) {
        plane->pos.x = clampf(plane->pos.x, min_x, max_x);
        plane->vel.x = 0.0f;
    }
    if (plane->pos.y < PLANE_MIN_Y || plane->pos.y > PLANE_MAX_Y) {
        plane->pos.y = clampf(plane->pos.y, PLANE_MIN_Y, PLANE_MAX_Y);
        plane->vel.y = 0.0f;
    }
}

/* Thrown: off to the left of the screen, tumbling, until it is out of sight. */
static void tumble(Plane *plane, float view_w, float world_w)
{
    plane->cmd_x = 0;
    plane->cmd_y = 0;
    flow_on(plane, PLANE_CRUISE_SPEED, view_w, world_w);
    plane->pos.x += (plane->speed + plane->knock_vel.x) * TICK_DT;
    plane->pos.y += plane->knock_vel.y * TICK_DT;
    plane->spin += PLANE_KNOCK_SPIN * TICK_DT;
    plane->state_time += TICK_DT;
    const bool out = plane->pos.x - plane->scroll < -PLANE_OFF_MARGIN || plane->pos.y < -PLANE_OFF_MARGIN;
    if (out || plane->state_time >= PLANE_KNOCK_MAX_SECONDS) {
        plane->state = PLANE_AWAY;
        plane->state_time = 0.0f;
        plane->spin = 0.0f;
        plane->pitch = 0.0f;
        plane->pitch_vel = 0.0f;
    }
}

/* Out of sight, waiting at the left edge for the scene to flow on, then it begins to come in. */
static void wait_outside(Plane *plane, float view_w, float world_w)
{
    plane->cmd_x = 0;
    plane->cmd_y = 0;
    flow_on(plane, PLANE_CRUISE_SPEED, view_w, world_w);
    plane->pos = (Vec2){ plane->scroll - PLANE_RETURN_START_MARGIN, plane->hit_y };
    plane->state_time += TICK_DT;
    if (plane->state_time >= PLANE_AWAY_SECONDS) {
        plane->state = PLANE_RETURNING;
        plane->state_time = 0.0f;
        plane->vel = (Vec2){ 0.0f, 0.0f };
        plane->invulnerable = PLANE_INVULNERABLE_TIME;
        plane->events |= PLANE_EVENT_BACK;
    }
}

/* Gliding in over the left edge: up and down are his from the first, along the screen the glide is the plane's own. */
static void glide_in(Plane *plane, const Input *input, float view_w, float world_w)
{
    const Input up_and_down = { input->held & (BUTTON_UP | BUTTON_DOWN), 0, 0 };
    fly(plane, &up_and_down, view_w, world_w, false);
    plane->state_time += TICK_DT;
    const float u = clampf(plane->state_time / PLANE_RETURN_SECONDS, 0.0f, 1.0f);
    const float eased = 1.0f - (1.0f - u) * (1.0f - u);                  /* it slows as it settles */
    plane->pos.x = plane->scroll + (-PLANE_RETURN_START_MARGIN + (PLANE_RETURN_X + PLANE_RETURN_START_MARGIN) * eased);
    plane->vel.x = 0.0f;
    if (u >= 1.0f) {
        plane->state = PLANE_FLYING;
        plane->state_time = 0.0f;
    }
}

void plane_update(Plane *plane, const Input *input, float view_w, float world_w, bool leaving)
{
    plane->events = 0;
    plane->age += TICK_DT;
    plane->invulnerable = fmaxf(plane->invulnerable - TICK_DT, 0.0f);
    switch (plane->state) {
    case PLANE_KNOCKED:
        tumble(plane, view_w, world_w);
        break;
    case PLANE_AWAY:
        wait_outside(plane, view_w, world_w);
        break;
    case PLANE_RETURNING:
        glide_in(plane, input, view_w, world_w);
        break;
    case PLANE_FLYING:
    default:
        fly(plane, input, view_w, world_w, leaving);
        break;
    }
}

bool plane_hurtable(const Plane *plane)
{
    return plane->state == PLANE_FLYING && plane->invulnerable <= 0.0f;
}

bool plane_knock(Plane *plane)
{
    if (!plane_hurtable(plane)) {
        return false;
    }
    plane->state = PLANE_KNOCKED;
    plane->state_time = 0.0f;
    plane->knock_vel = (Vec2){ PLANE_KNOCK_SPEED_X * -1.0f, PLANE_KNOCK_SPEED_Y };
    plane->spin = 0.0f;
    plane->hit_y = plane->pos.y;
    plane->vel = (Vec2){ 0.0f, 0.0f };
    plane->events |= PLANE_EVENT_KNOCKED;
    return true;
}

bool plane_blink_off(const Plane *plane)
{
    return plane->invulnerable > 0.0f && (((int)(plane->invulnerable * 16.0f)) & 1) != 0;
}

bool plane_visible(const Plane *plane)
{
    return plane->state != PLANE_AWAY;
}

float plane_angle_degrees(const Plane *plane)
{
    return plane_pitch_degrees(plane_pitch_step(plane)) + plane->spin;
}

Rect plane_rect(const Plane *plane)
{
    return (Rect){ plane->pos.x - PLANE_HALF_W, plane->pos.y - PLANE_HALF_H, 2.0f * PLANE_HALF_W, 2.0f * PLANE_HALF_H };
}

int plane_pitch_step(const Plane *plane)
{
    return clampi((int)lroundf(plane->pitch), -PLANE_PITCH_STEPS, PLANE_PITCH_STEPS);
}

float plane_pitch_degrees(int step)
{
    return (float)step * PLANE_PITCH_STEP_DEGREES;
}

Vec2 plane_turn(int step, float dx, float dy)
{
    return plane_turn_degrees(plane_pitch_degrees(step), dx, dy);
}

Vec2 plane_turn_degrees(float degrees, float dx, float dy)
{
    const float angle = degrees * 3.14159265f / 180.0f;
    const float c = cosf(angle);
    const float s = sinf(angle);
    /* Nose up turns the picture counter-clockwise: what is ahead of the middle rises. */
    return (Vec2){ dx * c + dy * s, -dx * s + dy * c };
}

Vec2 plane_point(const Plane *plane, float dx, float dy)
{
    const Vec2 turned = plane_turn_degrees(plane_angle_degrees(plane), dx, dy);
    return (Vec2){ plane->pos.x + turned.x, plane->pos.y + turned.y };
}

Vec2 plane_neck(const Plane *plane)
{
    return plane_point(plane, PLANE_NECK_DX, PLANE_NECK_DY);
}

Vec2 plane_parked_middle(int goal_col, int goal_row)
{
    return (Vec2){ (float)(goal_col * TILE_SIZE + TILE_SIZE / 2) + PLANE_PARKED_MIDDLE_DX, (float)(goal_row * TILE_SIZE) + PLANE_PARKED_MIDDLE_DY };
}

float plane_throttle(const Plane *plane)
{
    return plane->speed >= PLANE_CRUISE_SPEED ? (plane->speed - PLANE_CRUISE_SPEED) / (PLANE_FORWARD_SPEED - PLANE_CRUISE_SPEED)
                                              : (plane->speed - PLANE_CRUISE_SPEED) / (PLANE_CRUISE_SPEED - PLANE_SLOW_SPEED);
}
