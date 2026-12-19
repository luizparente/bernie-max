/*
 * sledge.[ch] - The sledge Bernie and Claire ride down Glacier Slide: its physics, in the brief's own words.
 *
 * One world scale: 1 tile = 1 m = 16 px, g = 9.81 m/s^2 (the brief's "if it feels too fast, scale all velocities by s and gravity by s^2":
 * SLIDE_SPEED_SCALE is s, so every trajectory keeps its shape).
 *
 * Three ways of moving, and the sledge is always in exactly one:
 *   GROUND  it rides the height field (slide_course.h) at `speed` m/s along it: a = g (sin(theta) - mu cos(theta)) - k v^2, mu and k those of the
 *           surface under it (SLIDE_FRICTION 0.05 and SLIDE_DRAG 0.02 on packed snow, which gives each angle its terminal speed: 16.2 m/s at 35 degrees up to
 *           19.7 at 55). On a ramp's bench and kicker it is eased to the ramp's design speed instead (no drag on the way up).
 *   HOP     the hop: SLIDE_HOP_SPEED_M m/s perpendicular to the slope under the slope's normal gravity g cos(theta), so airtime T = 2 vn / (g cos theta)
 *           and height h = vn^2 / (2 g cos theta): steeper ground, longer and higher hops. Along the slope there is no friction in the air (only the drag).
 *           It cannot start from a ramp's bench to its lip (the jump is decided before the ramp), and not in the air.
 *   FLIGHT  past a kicker's lip it is a free body: constant horizontal speed, vertical speed changing by g a second, the path a parabola from the lip
 *           (computed in closed form from the launch, so it matches the ground that was built round it exactly) until it touches the ground. The
 *           angle between its velocity and the ground's decides the landing: within SLIDE_LAND_CLEAN_DEG of the slope's a clean touchdown (a burst of
 *           snow spray), up to SLIDE_LAND_ROUGH_DEG a bump, beyond it a hard one (each keeps less of its speed). Nothing ever stops it: there is
 *           no way to fail the run, only to be slow.
 *
 * A blow (sledge_hit) takes a share of the speed, throws it up a little and starts the reaction and the blink in which nothing can hurt it again.
 * No SDL.
 */
#ifndef BERNIE_SLEDGE_H
#define BERNIE_SLEDGE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/slide_course.h"

typedef enum SledgeMode {
    SLEDGE_GROUND,
    SLEDGE_HOP,
    SLEDGE_FLIGHT
} SledgeMode;

typedef enum SledgeLanding {
    LANDING_NONE,
    LANDING_SOFT,       /* a hop's touchdown */
    LANDING_CLEAN,      /* a flight's, within SLIDE_LAND_CLEAN_DEG of the slope */
    LANDING_ROUGH,      /* a bump */
    LANDING_HARD
} SledgeLanding;

/* What happened in the last tick (bits of Sledge.events), for the effects and the sounds. */
enum {
    SLEDGE_EVENT_HOP = 1,
    SLEDGE_EVENT_LAUNCH = 2,    /* off a kicker's lip */
    SLEDGE_EVENT_LAND = 4       /* `landing` says how */
};

typedef struct Sledge {
    Vec2 pos;               /* where the runners are, world px (over the ground by `height` while he hops or flies) */
    Vec2 vel;               /* px/s: the way it is going (ground: along the slope; flight: the free body's) */
    float speed;            /* m/s along the slope (the flight's: the free body's speed) */
    SledgeMode mode;
    float height;           /* m of clearance between the runners and the ground straight under them */
    float normal_speed;     /* hop: m/s perpendicular to the slope, away from it */
    float tilt;             /* radians, nose down positive: the ground's angle on the ground, the path's in the air, a little behind */
    float flight_time;      /* seconds since it left the lip */
    Vec2 launch_pos;        /* the flight's start... */
    Vec2 launch_vel;        /* ...and its velocity, px/s */
    float apex_m;           /* the most clearance this flight has reached */
    int ramp;               /* the ramp being flown (index into the course), or -1 */
    SledgeLanding landing;        /* how the last landing was... */
    float landing_off_deg;  /* ...and how far off the slope's angle the path was as it touched (flights only) */
    float squash;           /* seconds left of the landing's compression */
    float hit_time;         /* seconds left of the hit reaction */
    float invulnerable;     /* seconds left in which nothing can hurt it */
    float throw_time;       /* seconds left of the throwing pose */
    float air_time;         /* seconds the current hop or flight has lasted */
    uint8_t events;
} Sledge;

/* The gravity of the slide in m/s^2 (g times the speed scale squared). */
float slide_gravity(void);

/* Acceleration along the slope, m/s^2, on `surface` at real slope `theta` (radians) going `speed` m/s. */
float sledge_accel(float theta, SlideSurface surface, float speed);

/* The speed that acceleration settles at on a slope (0 where it would not move): 16.2 m/s on snow at 35 degrees. */
float sledge_terminal_speed(float theta, SlideSurface surface);

/* A hop's height along the slope's normal (m), its airtime (s), and how high above the ground it lifts the runners vertically, in the picture (m). */
float sledge_hop_height(float theta);
float sledge_hop_air_time(float theta);
float sledge_hop_clearance(float theta);

/* A sledge at rest at the course's start. */
void sledge_init(Sledge *sledge, const SlideCourse *course);

/* One tick: `hop` is the hop button's press. */
void sledge_update(Sledge *sledge, const SlideCourse *course, bool hop);

/* A blow: keeps `speed_share` of its speed, pops up a little, begins the reaction and the blink. False (nothing happens) while it cannot be hurt. */
bool sledge_hit(Sledge *sledge, float speed_share);

/* The throwing pose for a moment. */
void sledge_throw(Sledge *sledge);

/* True while it blinks (hurt, and a tick of it that is not drawn is not used: it only stays safe). */
bool sledge_blinking(const Sledge *sledge);

/* The vertical clearance of the runners over the ground at world x, in metres, measured at an obstacle's x (the runners' line carried to it): what a hop or a flight clears. */
float sledge_clearance_at(const Sledge *sledge, const SlideCourse *course, float x);

/* The ground speed in px/s horizontally (what the scenery flows by at). */
float sledge_horizontal_speed(const Sledge *sledge);

#endif /* BERNIE_SLEDGE_H */
