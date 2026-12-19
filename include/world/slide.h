/*
 * slide.h - The state of a Glacier Slide run: the course, the sledge, what has been thrown and what has happened this tick.
 *
 * `Game.slide` holds one; outside the slide (theme LEVEL_THEME_SLIDE) its course is NULL. The rule that moves it is game_slide.h; the
 * picture, the sounds and the effects only read it (the events of the tick are how they know what just happened).
 */
#ifndef BERNIE_SLIDE_H
#define BERNIE_SLIDE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/sledge.h"
#include "world/slide_course.h"

/* What can happen in a tick, for the effects and the sounds (SlideEvent.kind). */
typedef enum SlideEventKind {
    SLIDE_EVENT_HOP,
    SLIDE_EVENT_LAUNCH,
    SLIDE_EVENT_LAND_SOFT,
    SLIDE_EVENT_LAND_CLEAN,
    SLIDE_EVENT_LAND_ROUGH,
    SLIDE_EVENT_LAND_HARD,
    SLIDE_EVENT_HIT_STONE,
    SLIDE_EVENT_HIT_ROCK,
    SLIDE_EVENT_ICE_SHATTER,
    SLIDE_EVENT_SNOWMAN_BURST,      /* the sledge ran into it: arg 1 */
    SLIDE_EVENT_SNOWMAN_POPPED,     /* a snowball set it off from a distance: arg 0 */
    SLIDE_EVENT_THROW,
    SLIDE_EVENT_BALL_SPLAT,         /* a snowball came down on the snow */
    SLIDE_EVENT_COIN,
    SLIDE_EVENT_GIFT,
    SLIDE_EVENT_SURFACE,            /* he rode onto another surface: arg is the SlideSurface */
    SLIDE_EVENT_BANNER,             /* he passed a ramp's banner */
    SLIDE_EVENT_RUMBLE,             /* the avalanche's rumble begins */
    SLIDE_EVENT_CRASH,              /* the wall crashes into the last ramp */
    SLIDE_EVENT_FINISH,
    SLIDE_EVENT_KIND_COUNT
} SlideEventKind;

typedef struct SlideEvent {
    uint8_t kind;
    int arg;
    Vec2 at;            /* where, world px */
    Vec2 vel;           /* px/s: a direction for what is thrown up */
} SlideEvent;

/* A snowball in the air: it keeps pace with the slope (along it at `speed`, over it at `height`). */
typedef struct SlideBall {
    bool active;
    float x;
    float speed;        /* m/s along the slope */
    float height;       /* m over the ground */
    float normal_speed; /* m/s away from it */
    float age;
} SlideBall;

typedef struct Slide {
    SlideCourse *course;
    Sledge sledge;
    SlideBall balls[SLIDE_MAX_BALLS];
    float throw_cooldown;
    Vec2 camera;                /* the screen's top left corner, world px */
    float lead;                 /* how far in from the left edge he stands (the camera eases it) */
    float hold_y;               /* the camera's height when the pole was passed: it stays there */
    float avalanche_front;      /* world x of the avalanche's body (meaningless before it starts) */
    float avalanche_dust;       /* 0..1: how much of the screen the rumble's haze fills */
    bool avalanche_on;          /* the rumble has begun */
    bool crashed;               /* the wall has crashed into the last ramp */
    int next_banner;            /* the next ramp whose banner he has yet to pass */
    SlideSurface surface;       /* what he is on (to see him come onto another) */
    int hits;                   /* blows taken */
    int coins_taken;
    float time;                 /* seconds on the run */
    int event_count;
    SlideEvent events[SLIDE_MAX_FX];
} Slide;

#endif /* BERNIE_SLIDE_H */
