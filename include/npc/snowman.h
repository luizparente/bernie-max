/*
 * snowman.h - Snowmen standing on the terrace platforms, and what they do.
 *
 * There is one on top of every platform the level generator hangs in the air.
 * Each is a little different, from a random stream of its own so the tiles of a
 * level never depend on them: which way it faces, how it holds its twig arms at
 * rest and the colour of its scarf (one solid colour out of
 * SNOWMAN_SCARF_COLOURS). All of them are SNOWMAN_SCALE times as tall as the
 * biggest penguin, hat included.
 *
 * They are friendly until Bernie comes within the wake distance of one that
 * wakes (some never do). Then it wakes up: its eyes light up red, it gets an
 * evil face, and over and over it scoops snow off its platform, packs a
 * snowball, winds up and throws it at him. Once awake it stays that way for
 * good, wherever he goes. Nobody collides with a snowman; only its balls matter
 * (see projectile.h).
 *
 * No SDL here. snowmen_update() runs the behaviour; snowman_pose() says where
 * every part is at this moment, and the sprite painter, the renderer and fx.c
 * all draw from that one answer. Poses are in the snowman's own coordinates:
 * x grows forward (toward where it looks), y grows down, the origin is the
 * middle of its base. A snowman looks left when `mirrored`.
 */
#ifndef BERNIE_SNOWMAN_H
#define BERNIE_SNOWMAN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "player/projectile.h"
#include "core/rng.h"
#include "world/tilemap.h"
#include "core/tuning.h"

typedef enum SnowmanPhase {
    SNOWMAN_CALM,       /* friendly, at rest */
    SNOWMAN_WAKE,       /* eyes flicker on, it jumps, the hat flies up */
    SNOWMAN_GLARE,      /* a snarl and clawing twigs between throws */
    SNOWMAN_SCOOP,      /* crouches, scoops snow off the platform, packs a ball */
    SNOWMAN_WINDUP,     /* straightens up, ball cocked by its head */
    SNOWMAN_THROW,      /* the whip: the ball leaves part way through */
    SNOWMAN_RECOVER     /* follow-through, back to the snarl */
} SnowmanPhase;

typedef enum SnowmanFace {
    SNOWMAN_FACE_FRIENDLY,
    SNOWMAN_FACE_EVIL,      /* brows down, a jagged grin, empty sockets for the eyes */
    SNOWMAN_FACE_ROAR       /* the same, mouth wide open */
} SnowmanFace;

/* Things that happen in one tick, for the effects to dress up (bit flags). */
enum {
    SNOWMAN_EVENT_WAKE = 1,     /* it jolts awake and leaps */
    SNOWMAN_EVENT_LAND = 2,     /* ...and comes down */
    SNOWMAN_EVENT_SCOOP = 4,    /* a hand digs into the snow (every few ticks) */
    SNOWMAN_EVENT_PACKED = 8,   /* the ball is done */
    SNOWMAN_EVENT_THROW = 16    /* the ball leaves its hand */
};

/*
 * Where everything is. The first block says what the pose is; finish() fills
 * in the rest from it. Arm 0 is the near one (toward where it looks), arm 1
 * the far one.
 */
typedef struct SnowmanPose {
    float lift;                 /* the whole figure, px (negative: up) */
    float squash;               /* how crouched the bottom ball is, 0 .. 3 */
    float body_dx;              /* the bottom ball leans forward by this, px */
    float head_dx, head_dy;     /* the head, from rest on the ball (dy down) */
    float hat_dx, hat_dy;       /* the hat, from rest on the head */
    SnowmanFace face;
    float held;                 /* the ball in hand, 0 (none) .. 1 (full size) */

    /* Filled in by finish(). */
    int squash_level;           /* squash, rounded to the ball shape drawn */
    Vec2 shoulder[2];
    Vec2 elbow[2];
    Vec2 hand[2];               /* where each arm really reaches (it may fall short) */
    Vec2 head;                  /* the head ball's centre */
    Vec2 hat;                   /* the middle of the hat's underside */
    Vec2 wrap;                  /* the middle of the scarf's wrap round the neck */
    Vec2 neck;                  /* where its tail is tied: the back of the wrap */
    Vec2 ball;                  /* the centre of the ball in hand */
    float ball_radius;
    int ball_size;              /* 0 .. SNOWMAN_BALL_SIZES - 1: which ball picture */
    float eyes;                 /* how brightly they glow, 0 (out) .. 1 */
    float flare;                /* a stronger glow still, 0 .. 1, for the wind-up */
} SnowmanPose;

typedef struct Snowman {
    bool active;
    Vec2 base;          /* where it meets the platform: x is its middle */
    bool mirrored;      /* looks left (the pictures face right) */
    int look;           /* 0 .. SNOWMAN_LOOKS - 1: how it holds its arms at rest */
    int scarf_colour;   /* 0 .. SNOWMAN_SCARF_COLOURS - 1 */

    /* Decided once, when it is made, and never changed: */
    float wake_range;   /* how near Bernie must come to wake it: share of the screen */
    bool awakens;       /* whether it wakes when Bernie comes near */
    bool late_riser;    /* a sleeper that wakes anyway, one of two ways: */
    bool by_contact;    /* ...when Bernie touches it (and it has no timer), or else
                         * a timer after he has passed it (and touching does nothing) */

    /* The timed riser's count: which side of it he was on, whether he has crossed
     * to the other, and how long ago. It never starts before he crosses. */
    int side;
    bool crossed;
    float late_timer;

    SnowmanPhase phase;
    float time;         /* seconds into the phase */
    float rest;         /* how long the snarl lasts this time */
    float eyes;         /* the glow, 0 .. 1 (it eases, so it can flicker) */
    bool released;      /* this throw has let go of its ball */
    uint32_t events;    /* SNOWMAN_EVENT_* bits for the tick just run */
    Rng rng;
} Snowman;

typedef struct SnowmanField {
    Snowman items[MAX_SNOWMEN];
} SnowmanField;

void snowmen_clear(SnowmanField *snowmen);

/*
 * Adds one (the look and colour are clamped). Its own wake distance is picked
 * now, at random between SNOWMAN_WAKE_MIN_SHARE of SNOWMAN_WAKE_RANGE and all of
 * it, and so is whether it wakes when he comes near (a chance of
 * `activate_percent`) and, if it does not, whether it is a late riser (a chance
 * of `late_percent`), and then which kind of late riser (a chance of
 * `contact_percent` that it wakes on touch rather than on a timer); all of it
 * stays as it is for good. False when the field
 * is full.
 */
bool snowmen_add(SnowmanField *snowmen, Vec2 base, bool mirrored, int look,
                 int scarf_colour, int activate_percent, int late_percent,
                 int contact_percent);

int snowmen_count(const SnowmanField *snowmen);

/*
 * Runs every snowman for one tick. `target` is where Bernie's middle is and
 * `target_vel` how fast he moves; `view_w` the screen's width, which sets how
 * close he must be. Balls that are thrown go into `foe_balls`, and fly through
 * the platform of `map` their snowman stands on (`map` may be NULL: no such
 * platform). A snowman that awakens wakes when he comes within its range; a late
 * riser wakes SNOWMAN_LATE_DELAY seconds after he has crossed its x position, wherever
 * he is by then, or else the moment his box (`target_size`, centred on `target`)
 * touches the snowman's, never both; any other sleeper never does.
 */
void snowmen_update(SnowmanField *snowmen, const TileMap *map,
                    ProjectilePool *foe_balls, Vec2 target, Vec2 target_size,
                    Vec2 target_vel, float view_w);

/* True from the moment it starts waking, for good (it never goes back to CALM). */
bool snowman_is_awake(const Snowman *snowman);

/*
 * How it is built, in whole pixels, from the top: the hat, the head, the bottom
 * ball. The brim overlaps the head by two rows and the head the bottom ball by
 * two.
 */
int snowman_height(void);
int snowman_body_diameter(void);        /* the bottom ball, the biggest */
int snowman_head_diameter(void);
int snowman_hat_height(void);

/* The bottom ball's size at a crouch level (0 .. SNOWMAN_SQUASH_LEVELS - 1). */
float snowman_body_rx(int level);
float snowman_body_ry(int level);

/* The pose now; `clock` (seconds) only drives the small idle movements. */
void snowman_pose(const Snowman *snowman, float clock, SnowmanPose *pose);

/* Local pose coordinates to the world. */
Vec2 snowman_world(const Snowman *snowman, Vec2 local);

/* Where the scarf is tied, in the world. */
Vec2 snowman_neck(const Snowman *snowman, const SnowmanPose *pose);

/* The colour of scarf `colour`, as 0xRRGGBB; out of range is clamped. */
uint32_t snowman_scarf_rgb(int colour);

#endif /* BERNIE_SNOWMAN_H */
