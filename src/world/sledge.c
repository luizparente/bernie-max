/*
 * sledge.[ch] - The sledge's physics (see sledge.h).
 */
#include "world/sledge.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#define DEG (3.14159265f / 180.0f)

float slide_gravity(void)
{
    return SLIDE_GRAVITY_M * SLIDE_SPEED_SCALE * SLIDE_SPEED_SCALE;
}

/* Friction and drag of a surface. */
static void surface_constants(SlideSurface surface, float *mu, float *drag)
{
    switch (surface) {
    case SURFACE_ICE:
        *mu = SLIDE_ICE_FRICTION;
        *drag = SLIDE_ICE_DRAG;
        break;
    case SURFACE_POWDER:
        *mu = SLIDE_POWDER_FRICTION;
        *drag = SLIDE_POWDER_DRAG;
        break;
    case SURFACE_CHUTE:
        *mu = SLIDE_CHUTE_FRICTION;
        *drag = SLIDE_CHUTE_DRAG;
        break;
    default:                            /* packed snow, the pipe, the ramp and the crevasse's floor */
        *mu = SLIDE_FRICTION;
        *drag = SLIDE_DRAG;
        break;
    }
}

float sledge_accel(float theta, SlideSurface surface, float speed)
{
    float mu;
    float drag;
    surface_constants(surface, &mu, &drag);
    return slide_gravity() * (sinf(theta) - mu * cosf(theta)) - drag * speed * speed;
}

float sledge_terminal_speed(float theta, SlideSurface surface)
{
    float mu;
    float drag;
    surface_constants(surface, &mu, &drag);
    const float pull = slide_gravity() * (sinf(theta) - mu * cosf(theta));
    return pull > 0.0f ? sqrtf(pull / drag) : 0.0f;
}

float sledge_hop_height(float theta)
{
    const float vn = SLIDE_HOP_SPEED_M * SLIDE_SPEED_SCALE;
    return vn * vn / (2.0f * slide_gravity() * cosf(theta));
}

float sledge_hop_air_time(float theta)
{
    return 2.0f * SLIDE_HOP_SPEED_M * SLIDE_SPEED_SCALE / (slide_gravity() * cosf(theta));
}

float sledge_hop_clearance(float theta)
{
    return sledge_hop_height(theta) / cosf(slide_display_angle(theta));
}

void sledge_init(Sledge *sledge, const SlideCourse *course)
{
    *sledge = (Sledge){ 0 };
    sledge->ramp = -1;
    sledge->mode = SLEDGE_GROUND;
    sledge->pos = (Vec2){ course->start_x, slide_ground_y(course, course->start_x) };
    sledge->tilt = slide_ground_angle(course, course->start_x);
    sledge->speed = 0.0f;
}

bool sledge_blinking(const Sledge *sledge)
{
    return sledge->invulnerable > 0.0f;
}

void sledge_throw(Sledge *sledge)
{
    sledge->throw_time = 0.32f;
}

bool sledge_hit(Sledge *sledge, float speed_share)
{
    if (sledge->invulnerable > 0.0f) {
        return false;
    }
    sledge->speed = maxf(sledge->speed * speed_share, SLIDE_MIN_SPEED_M);
    sledge->hit_time = SLIDE_HIT_TIME;
    sledge->invulnerable = SLIDE_INVULNERABLE_TIME;
    if (sledge->mode == SLEDGE_GROUND) {
        sledge->mode = SLEDGE_HOP;
        sledge->normal_speed = SLIDE_HIT_POP_M * SLIDE_SPEED_SCALE;
        sledge->air_time = 0.0f;
    }
    return true;
}

float sledge_horizontal_speed(const Sledge *sledge)
{
    return sledge->vel.x;
}

float sledge_clearance_at(const Sledge *sledge, const SlideCourse *course, float x)
{
    /* The runners' line, carried along its own direction to x, against the ground there. */
    const float run = sledge->vel.x != 0.0f ? sledge->vel.y / sledge->vel.x : 0.0f;
    const float runner_y = sledge->pos.y + run * (x - sledge->pos.x);
    return (slide_ground_y(course, x) - runner_y) / SLIDE_PX_PER_M;
}

/* The tilt that the picture should be at: the ground's angle, or the path's in the air. */
static float tilt_target(const Sledge *sledge, const SlideCourse *course)
{
    if (sledge->mode == SLEDGE_FLIGHT) {
        return atan2f(sledge->vel.y, sledge->vel.x);
    }
    const float ground = slide_ground_angle(course, sledge->pos.x);
    return sledge->mode == SLEDGE_HOP ? ground - 0.10f * clampf(sledge->normal_speed / SLIDE_HOP_SPEED_M, -1.0f, 1.0f) : ground;
}

/* Leaves the ground at the ramp's lip: a free body from there (the hop's extra height, if it was hopping, comes with it). */
static void launch(Sledge *sledge, const SlideCourse *course, int ramp_index, float overshoot_px)
{
    const SlideRamp *ramp = &course->ramps[ramp_index];
    const float angle = -ramp->alpha;
    const float speed_px = (sledge->mode == SLEDGE_GROUND ? ramp->v_design : sledge->speed) * SLIDE_PX_PER_M;
    Vec2 vel = { speed_px * cosf(angle), speed_px * sinf(angle) };
    Vec2 pos = { ramp->lip_x, ramp->lip_y };
    if (sledge->mode == SLEDGE_HOP) {
        vel.x += sinf(angle) * sledge->normal_speed * SLIDE_PX_PER_M;       /* away from the ground: the normal that points out of it */
        vel.y -= cosf(angle) * sledge->normal_speed * SLIDE_PX_PER_M;
        pos.y -= sledge->height * SLIDE_PX_PER_M / cosf(angle);
    }
    sledge->mode = SLEDGE_FLIGHT;
    sledge->ramp = ramp_index;
    sledge->launch_pos = pos;
    sledge->launch_vel = vel;
    sledge->flight_time = vel.x > 0.0f ? overshoot_px / vel.x : 0.0f;       /* it has already come this far past the lip */
    sledge->apex_m = 0.0f;
    sledge->air_time = 0.0f;
    sledge->events |= SLEDGE_EVENT_LAUNCH;
}

/* The free body: closed form from the lip, so it follows the parabola the ground was built round to the pixel. */
static void fly(Sledge *sledge, const SlideCourse *course)
{
    sledge->flight_time += TICK_DT;
    sledge->air_time += TICK_DT;
    const float t = sledge->flight_time;
    const float g = slide_gravity() * SLIDE_PX_PER_M;
    sledge->pos.x = sledge->launch_pos.x + sledge->launch_vel.x * t;
    sledge->pos.y = sledge->launch_pos.y + sledge->launch_vel.y * t + 0.5f * g * t * t;
    sledge->vel = (Vec2){ sledge->launch_vel.x, sledge->launch_vel.y + g * t };
    sledge->speed = hypotf(sledge->vel.x, sledge->vel.y) / SLIDE_PX_PER_M;
    const float ground = slide_ground_y(course, sledge->pos.x);
    sledge->height = maxf((ground - sledge->pos.y) / SLIDE_PX_PER_M, 0.0f);
    sledge->apex_m = maxf(sledge->apex_m, sledge->height);
    if (sledge->pos.y < ground) {
        return;
    }
    /* It touches: how much of its way is along the ground, and how much into it. */
    const float angle = slide_ground_angle(course, sledge->pos.x);
    const float along = sledge->vel.x * cosf(angle) + sledge->vel.y * sinf(angle);
    const float into = -sledge->vel.x * sinf(angle) + sledge->vel.y * cosf(angle);
    const float off = fabsf(atan2f(into, maxf(along, 1.0f))) / DEG;
    float share = 1.0f;
    sledge->landing_off_deg = off;
    sledge->landing = LANDING_CLEAN;
    if (off > SLIDE_LAND_ROUGH_DEG) {
        sledge->landing = LANDING_HARD;
        share = SLIDE_LAND_HARD_SPEED;
    } else if (off > SLIDE_LAND_CLEAN_DEG) {
        sledge->landing = LANDING_ROUGH;
        share = SLIDE_LAND_ROUGH_SPEED;
    }
    sledge->mode = SLEDGE_GROUND;
    sledge->pos.y = ground;
    sledge->height = 0.0f;
    sledge->speed = maxf(maxf(along, 0.0f) / SLIDE_PX_PER_M * share, SLIDE_MIN_SPEED_M);
    sledge->ramp = -1;
    sledge->squash = SLIDE_LAND_SQUASH_TIME;
    sledge->events |= SLEDGE_EVENT_LAND;
}

/* On the ground or hopping: along the slope. */
static void ride(Sledge *sledge, const SlideCourse *course, bool hop)
{
    const float before_x = sledge->pos.x;
    const float theta = slide_ground_theta(course, before_x);
    const float angle = slide_ground_angle(course, before_x);
    const SlideSurface surface = slide_ground_surface(course, before_x);
    const SlideRamp *lock = slide_ramp_at(course, before_x);
    const bool airborne = sledge->mode == SLEDGE_HOP;

    if (hop && !airborne && lock == NULL) {
        sledge->mode = SLEDGE_HOP;
        sledge->normal_speed = SLIDE_HOP_SPEED_M * SLIDE_SPEED_SCALE;
        sledge->air_time = 0.0f;
        sledge->events |= SLEDGE_EVENT_HOP;
    }
    if (lock != NULL && surface == SURFACE_RAMP && !airborne) {
        sledge->speed = approachf(sledge->speed, lock->v_design, SLIDE_LAUNCH_EASE * TICK_DT);
    } else if (sledge->mode == SLEDGE_HOP) {
        const float drag = SLIDE_DRAG * sledge->speed * sledge->speed;       /* in the air there is no friction, only the drag */
        sledge->speed += (slide_gravity() * sinf(theta) - drag) * TICK_DT;
    } else {
        sledge->speed += sledge_accel(theta, surface, sledge->speed) * TICK_DT;
    }
    sledge->speed = maxf(sledge->speed, SLIDE_MIN_SPEED_M);

    if (sledge->mode == SLEDGE_HOP) {
        sledge->height += sledge->normal_speed * TICK_DT;
        sledge->normal_speed -= slide_gravity() * cosf(theta) * TICK_DT;
        sledge->air_time += TICK_DT;
    }
    float x = before_x + sledge->speed * SLIDE_PX_PER_M * cosf(angle) * TICK_DT;
    x = minf(x, course->end_x);

    const SlideRamp *ahead = slide_ramp_ahead(course, before_x);
    const int ramp_index = ahead != NULL ? (int)(ahead - course->ramps) : -1;
    if (ahead != NULL && x >= ahead->lip_x) {
        sledge->pos.x = x;
        sledge->vel = (Vec2){ sledge->speed * SLIDE_PX_PER_M * cosf(angle), sledge->speed * SLIDE_PX_PER_M * sinf(angle) };
        launch(sledge, course, ramp_index, x - ahead->lip_x);
        return;
    }
    sledge->pos.x = x;
    const float now = slide_ground_angle(course, x);
    sledge->vel = (Vec2){ sledge->speed * SLIDE_PX_PER_M * cosf(now), sledge->speed * SLIDE_PX_PER_M * sinf(now) };
    if (sledge->mode == SLEDGE_HOP && sledge->height <= 0.0f && sledge->normal_speed < 0.0f) {
        sledge->mode = SLEDGE_GROUND;
        sledge->height = 0.0f;
        sledge->landing = LANDING_SOFT;
        sledge->squash = SLIDE_LAND_SQUASH_TIME * 0.5f;
        sledge->events |= SLEDGE_EVENT_LAND;
    }
    sledge->pos.y = slide_ground_y(course, x) - sledge->height * SLIDE_PX_PER_M / cosf(now);
}

void sledge_update(Sledge *sledge, const SlideCourse *course, bool hop)
{
    sledge->events = 0;
    sledge->hit_time = maxf(sledge->hit_time - TICK_DT, 0.0f);
    sledge->invulnerable = maxf(sledge->invulnerable - TICK_DT, 0.0f);
    sledge->squash = maxf(sledge->squash - TICK_DT, 0.0f);
    sledge->throw_time = maxf(sledge->throw_time - TICK_DT, 0.0f);
    if (sledge->mode == SLEDGE_FLIGHT) {
        fly(sledge, course);
    } else {
        ride(sledge, course, hop);
    }
    sledge->tilt += (tilt_target(sledge, course) - sledge->tilt) * minf(SLIDE_TILT_FOLLOW * TICK_DT, 1.0f);
}
