/*
 * cannoneer.h - The Frozen Cannoneers of the Icebound Wreck.
 *
 * A stocky pirate gunner encased in ice, in a cracked tricorn, his braided beard frozen into icicles and his eyes burning green, standing behind a rusted deck cannon with brass trim.
 * He faces him whenever he is within CANNONEER_RANGE_PX; every `gap` seconds (his own rhythm, rolled once at spawn) he lights the FUSE and flashes for CANNONEER_FUSE_TIME (the warning),
 * then fires ONE cannonball at where he stands, in an arc. The deck's list bends the shot's flight (the ball is pulled sideways: CANNONBALL_LIST_PULL), so a long shot drifts. The
 * cannon recoils on the slick deck (CANNONEER_RECOIL_PX, over CANNONEER_RECOIL_TIME). A ball that hits him shoves him back; one that misses bursts on the planks or a wall in a splash of splinters
 * and ice. The cannoneer is TOUGH: it takes CANNONEER_HITS blows (the first staggers it for CANNONEER_STAGGER_TIME, the fuse snuffed, and it cannot be struck again till it has shaken that off),
 * and the last flings it away (fling.h) with its cannon. Touching it shoves him. The Icy Sword freezes it, and a frozen gunner does not fire. No SDL.
 */
#ifndef BERNIE_CANNONEER_H
#define BERNIE_CANNONEER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/listing.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum CannoneerState {
    CANNONEER_IDLE,         /* beside the cannon: a fidget; aims when he is in range */
    CANNONEER_LIGHTING,     /* the fuse lit, the flash: the shot comes when it ends */
    CANNONEER_STAGGERED,    /* hit once: reeling, the fuse out */
    CANNONEER_FLUNG         /* struck for the last time: thrown at once, out of the screen */
} CannoneerState;

enum {
    CANNONEER_EVENT_LIGHT = 1,      /* the fuse is lit */
    CANNONEER_EVENT_FIRE = 2,       /* the cannon goes off */
    CANNONEER_EVENT_HURT = 4,       /* a blow that did not finish it */
    CANNONEER_EVENT_STRUCK = 8,     /* the last blow: flung */
    CANNONEER_EVENT_FROZEN = 16,
    CANNONEER_EVENT_THAWED = 32
};

typedef struct Cannoneer {
    bool active;
    CannoneerState state;
    Body body;              /* the gunner and the cannon together */
    int facing;             /* -1 or +1: the way the cannon points */
    int hits_left;
    float gap;              /* seconds between his shots: his own */
    float countdown;        /* seconds to the next fuse (runs only while he is in range) */
    float timer;            /* seconds in the state (flung: seconds flown) */
    float recoil;           /* seconds since the last shot (the cannon's slide) */
    float clock;            /* seconds since it was made: the fidget */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Cannoneer;

enum {
    CANNONBALL_EVENT_HIT = 1,       /* it struck him */
    CANNONBALL_EVENT_BURST = 2      /* it burst on the planks or a wall */
};

typedef struct Cannonball {
    bool active;
    Vec2 pos;               /* the middle */
    Vec2 vel;
    float age;
    float splash;           /* > 0 while it is bursting: seconds since */
    uint8_t events;
} Cannonball;

typedef struct CannoneerField {
    FlingScreen screen;     /* what is on screen (set every tick) */
    Cannoneer items[MAX_CANNONEERS];
    Cannonball balls[MAX_CANNONBALLS];
} CannoneerField;

typedef struct CannoneerPose {
    float fuse;             /* 0 .. 1: how far the fuse has burnt (0 when not lit) */
    float flash;            /* 0 .. 1: the flash of the warning */
    float recoil_px;        /* how far the cannon has slid back from where it fired, in px (>= 0) */
    float stagger;          /* 0 .. 1: reeling from a blow */
    float fidget;           /* -1 .. +1: the idle fidget */
    float frozen;           /* 0 not frozen .. 1 just frozen */
    int hits_left;
} CannoneerPose;

void cannoneers_clear(CannoneerField *cannoneers);

/* Stands one with its feet at `feet` (the middle of the gunner and the cannon), the cannon pointing `facing`, its rhythm rolled from `seed`. False when the field is full. */
bool cannoneers_add(CannoneerField *cannoneers, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Along columns `first_col`..`last_col`: on firm floor CANNONEER_FLAT_COLS wide with CANNONEER_AIR_ROWS of open air over it, CANNONEER_GAP_MIN_COLS to
 * CANNONEER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h), from `seed` (a stream of its own). Returns how many.
 */
int cannoneers_place(CannoneerField *cannoneers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick: `target` is the middle of his body and `body` his box; gives how many balls struck him. `listing` (may be NULL) bends the shots and slides the cannon. */
int cannoneers_update(CannoneerField *cannoneers, const TileMap *map, Vec2 target, Rect body, const Listing *listing);

Rect cannoneer_rect(const Cannoneer *cannoneer);
Rect cannonball_rect(const Cannonball *ball);

/* Strikes every cannoneer whose box overlaps `area` (toward `dir`): the first blow staggers, the last flings. How many were struck. */
int cannoneers_strike(CannoneerField *cannoneers, Rect area, int dir);

int cannoneers_freeze(CannoneerField *cannoneers, Rect area);

/* The cannoneer (unfrozen, not flung) touching `body` (the first), or -1. */
int cannoneers_touching(const CannoneerField *cannoneers, Rect body);

int cannoneers_count(const CannoneerField *cannoneers);

/* True while any gunner's fuse burns (the music sharpens). */
bool cannoneers_fuse_lit(const CannoneerField *cannoneers);
int cannoneers_balls_flying(const CannoneerField *cannoneers);

/* The mouth of the cannon (world px) where the ball leaves. */
Vec2 cannoneer_mouth(const Cannoneer *cannoneer);

CannoneerPose cannoneer_pose(const Cannoneer *cannoneer);

#endif /* BERNIE_CANNONEER_H */
