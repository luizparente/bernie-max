/*
 * slide_course.[ch] - The mountain Glacier Slide is ridden down: a pure function of (seed, density), built once when the stage is entered.
 *
 * The course is a height field along the run, sampled every SLIDE_STEP_PX px (x grows to the right, y downwards, the ground falls with x):
 * what the sledge rides on, what the picture shows and what every obstacle stands on. Its parts, in the order the brief gives them:
 *
 *   Summit Drop 35-40 degrees, Pine Ridge 40, Icefall 45-50, Snowman Alley 40-45, Boulder Field 50-55, Avalanche Run 45-55 and the packed-ice
 *   chute at its end, with the slope changing smoothly (eased, never a step) between them. SLIDE_COURSE_M of arc, so about 3.5 minutes.
 *
 * Two angles are kept for every sample. `theta` is the real slope, the one the sledge's physics runs on (sledge.h: a = g(sin - mu cos) - k v^2), and
 * the ground is DRAWN gentler: tan(shown) = SLIDE_DISPLAY_SLOPE * tan(real) (tuning.h says why: a 55 degree drop drawn true shows barely 9 m ahead on a
 * 224 px screen). Inside a ramp's module they are the same angle: a kicker is what it looks like, so the table of its flight is true to the picture.
 *
 * Ramps (the brief's "Random ramps"): six authored sites along the run, each run picks SLIDE_RAMP_MIN_PICKS..MAX_PICKS of them (the last, over the
 * crevasse near the end, is always one), each picked site a small, medium, high or big kicker. A ramp is a module spliced into the slope: a flattened
 * bench, a curved kicker that points up at 25-40 degrees over the horizontal, then, over a crevasse, the ground that is the flight's own parabola lowered
 * by a hump (so the landing is the sledge's path touching the ground exactly tangentially at `land_x`), and an eased catch slope back onto the run. The
 * parabola is the design speed's: the kicker brings him to it (sledge.h), which is why the brief's table of ranges holds.
 *
 * What stands on it, each from its own stream of the seed so changing one never reshuffles another: obstacles (stones, rocks, ice blocks, snowmen: sized
 * so that a hop at the local slope clears the first three with a quarter to spare; only snowballs deal with the snowmen), zones of other surface
 * (ice patches, soft powder, wooden half-pipes, the final chute), coins and gift boxes (trails along the ramps' flights, arcs over rocks, clusters behind
 * them), and the scenery: pines and lift posts on the far hillside and signposts that point up to the ramp banners. One allocation holds all of it.
 * No SDL.
 */
#ifndef BERNIE_SLIDE_COURSE_H
#define BERNIE_SLIDE_COURSE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"

typedef enum SlideSection {
    SLIDE_SUMMIT,           /* Summit Drop: a clean opening, scattered stones, the first snowmen */
    SLIDE_PINE_RIDGE,       /* stone fields, small rocks, snow-laden pines, the first ramp */
    SLIDE_ICEFALL,          /* blue ice patches, ice-block clusters, a ramp */
    SLIDE_ALLEY,            /* Snowman Alley: dense snowmen among stones */
    SLIDE_BOULDERS,         /* the steepest, fastest stretch: large rocks, the big ramp */
    SLIDE_AVALANCHE_RUN,    /* the avalanche closes in; the last ramp over the crevasse; the packed-ice chute and the finish */
    SLIDE_SECTION_COUNT
} SlideSection;

/* What the ground is made of at a point (the friction and drag it gives: sledge.h). */
typedef enum SlideSurface {
    SURFACE_SNOW,           /* packed snow */
    SURFACE_ICE,            /* a blue ice patch: slick, it speeds him up */
    SURFACE_POWDER,         /* soft powder: it slows him a little */
    SURFACE_PIPE,           /* a wooden half-pipe: it guides him, no obstacle stands in it */
    SURFACE_RAMP,           /* a ramp's bench and kicker: the kicker brings him to its design speed */
    SURFACE_CREVASSE,       /* the ground under a ramp's flight (only a sledge that fell short ever touches it) */
    SURFACE_CHUTE,          /* the finale's packed-ice sheet */
    SURFACE_COUNT
} SlideSurface;

typedef enum SlideObstacleKind {
    OBSTACLE_STONE,         /* 0.4 m, singly and in loose clusters */
    OBSTACLE_ROCK,          /* dark grey, 0.8 to 1.4 m by the slope */
    OBSTACLE_ICE,           /* translucent blue blocks of 0.8 m, in pairs and trios */
    OBSTACLE_SNOWMAN,       /* booby-trapped: bursts when the sledge or a snowball reaches it */
    OBSTACLE_KIND_COUNT
} SlideObstacleKind;

typedef enum SlideRampKind {
    RAMP_SMALL,             /* 25 degrees */
    RAMP_MEDIUM,            /* 30 */
    RAMP_HIGH,              /* 40 */
    RAMP_BIG,               /* 35, on the steepest ground */
    RAMP_KIND_COUNT
} SlideRampKind;

typedef enum SlideObstacleState {
    OBSTACLE_STANDING,
    OBSTACLE_BROKEN         /* an ice block shattered, a snowman burst: `age` counts the seconds since */
} SlideObstacleState;

/* One thing in the way. `x` is its middle on the ground, `w` and `h` its size in px (it stands on the ground there). */
typedef struct SlideObstacle {
    uint8_t kind;           /* SlideObstacleKind */
    uint8_t variant;        /* which of its looks: fixed at spawn (stones and rocks: size class and shape; ice: how it is cracked; snowman: its build) */
    uint8_t hat;            /* a snowman's hat: 0 none, 1 top hat, 2 a red Baron's-army cap (some of them wear one) */
    uint8_t state;          /* SlideObstacleState */
    float x;
    float w;
    float h;
    float age;              /* seconds since it broke */
} SlideObstacle;

typedef enum SlideCoinKind {
    COIN_SNOWFLAKE,         /* a gold snowflake: one dollar */
    COIN_GIFT               /* a snow-covered gift box on a high arc: SLIDE_GIFT_COINS dollars */
} SlideCoinKind;

typedef struct SlideCoin {
    uint8_t kind;
    bool taken;
    float x;
    float y;                /* its middle, world px */
} SlideCoin;

typedef enum SlidePropKind {
    PROP_PINE,              /* on the far hillside */
    PROP_SIGNPOST           /* on the run's edge: its arrow points up to a ramp banner ahead */
} SlidePropKind;

typedef struct SlideProp {
    uint8_t kind;
    uint8_t look;           /* its variant (a pine's look 0..TREE_LOOKS-1) */
    uint8_t size;           /* a pine's size class 0..2 */
    float x;
    float lift;             /* a pine's place on the hillside's face: 0 = at the run's line, 1 = on the hillside's top edge (it stands IN the snow, never above it) */
} SlideProp;

/* A ramp module: where each part of it lies (world px, all on the run's own x axis), and what its flight is by design. */
typedef struct SlideRamp {
    uint8_t kind;           /* SlideRampKind */
    bool finale;            /* the last ramp: over the crevasse the avalanche crashes into */
    float alpha;            /* the launch angle over the horizontal, radians */
    float v_design;         /* m/s: the kicker brings him to this */
    float bench_x;          /* the bench begins: no hop from here to the lip (the jump decision is made before the ramp) */
    float lip_x;            /* the kicker's end, where the flight begins... */
    float lip_y;
    float land_x;           /* ...and where the catch slope meets its parabola, exactly tangentially */
    float end_x;            /* the ease back onto the run ends */
    float banner_x;         /* the banner and the sparkling trail announce it, standing here */
    float apex_m;           /* by design: how high over the lip the flight goes... */
    float range_m;          /* ...how far across (to the same height) */
    float air_s;            /* ...and for how long (to the same height) */
    float crevasse_px;      /* how deep under the flight the ground lies at its deepest */
} SlideRamp;

/* A stretch of the run with another surface (ice patch, powder, half-pipe, the chute). */
typedef struct SlideZone {
    uint8_t surface;
    float x0;
    float x1;
} SlideZone;

typedef struct SlideCourse {
    uint32_t seed;
    int density_percent;
    int samples;                        /* how many ground samples: x = index * SLIDE_STEP_PX */
    float start_x;                      /* where the sledge starts */
    float finish_x;                     /* the finish pole */
    float end_x;                        /* the last of the ground (the run-out beyond the pole) */
    float avalanche_x;                  /* where the avalanche's rumble begins (the Avalanche Run's start) */
    float section_x[SLIDE_SECTION_COUNT + 1];   /* where each section begins; the last entry is the end */
    int ramp_count;
    SlideRamp ramps[SLIDE_MAX_RAMPS];
    int zone_count;
    SlideZone zones[SLIDE_MAX_ZONES];
    int obstacle_count;
    SlideObstacle obstacles[SLIDE_MAX_OBSTACLES];       /* by x, ascending */
    int coin_count;
    SlideCoin coins[SLIDE_MAX_COINS];
    int prop_count;
    SlideProp props[SLIDE_MAX_PROPS];                   /* by x, ascending */
    float y[SLIDE_MAX_SAMPLES];         /* the ground's height at each sample */
    float theta[SLIDE_MAX_SAMPLES];     /* the real slope there, radians, positive where the ground falls to the right */
    uint8_t surface[SLIDE_MAX_SAMPLES]; /* SlideSurface */
    float arc_x[(int)SLIDE_COURSE_M + (int)SLIDE_RUNOUT_M + 64];    /* x at each metre of arc (for placing things by distance) */
} SlideCourse;

/* Builds the course of `seed`; `density_percent` scales how thick the obstacles are (100 the base; the stage's difficulty sets it). NULL when memory runs out. */
SlideCourse *slide_course_build(uint32_t seed, int density_percent);
void slide_course_free(SlideCourse *course);

/* The ground's height at world x (it holds its end values past either end). */
float slide_ground_y(const SlideCourse *course, float x);

/* The ground's drawn angle at x, radians (positive falling to the right), smoothed over a few samples. */
float slide_ground_angle(const SlideCourse *course, float x);

/* The ground's real slope at x, radians: what the physics runs on. */
float slide_ground_theta(const SlideCourse *course, float x);

/* The surface under x. */
SlideSurface slide_ground_surface(const SlideCourse *course, float x);

/* The section x lies in. */
SlideSection slide_section_at(const SlideCourse *course, float x);

/* The slope the brief gives at `fraction` (0..1) of the run, in radians: eased between its keyframes. */
float slide_base_theta(float fraction);

/* What is drawn of a real slope: atan(SLIDE_DISPLAY_SLOPE * tan(theta)). */
float slide_display_angle(float theta);

/* The ramp whose bench..lip the point x is on (the kicker's lock zone), or NULL. */
const SlideRamp *slide_ramp_at(const SlideCourse *course, float x);

/* The first ramp whose lip is at or after x (the one the sledge is heading for), or NULL. */
const SlideRamp *slide_ramp_ahead(const SlideCourse *course, float x);

/* The index of the first obstacle whose x is >= `x` (obstacle_count when none). */
int slide_first_obstacle_from(const SlideCourse *course, float x);

/* How far along the run x is, 0..1 (by x between start and finish). */
float slide_progress(const SlideCourse *course, float x);

#endif /* BERNIE_SLIDE_COURSE_H */
