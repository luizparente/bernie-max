/*
 * sniper.h - The Icing Snipers of Gingerbread Village.
 *
 * A gingerbread soldier on a rooftop or a ledge, in the Baron's pay. While he is within SNIPER_RANGE_PX of it (and not too far above or below) it
 * turns to face him and, SNIPER_FIRST_DELAY after seeing him and then every SNIPER_FIRE_GAP seconds (a rhythm of its own, rolled once at spawn), lobs a
 * slow blob of icing at where he stands: an arc (ICING_BLOB_SPEED_X) that he can see coming and walk out of. There is no warning flash: the slowness
 * of the lob is the dodge. A blob that lands on him sticks: for STICKY_SECONDS he runs at STICKY_SPEED_PERCENT of his pace (Player.sticky_timer); a blob
 * that lands on the ground leaves a patch of icing (STICKY_PATCH_SECONDS) that does the same to whoever crosses it; a blob that hits a wall or a roof
 * only splats. Touching a soldier shoves him like a penguin does. Every blow (fist, somersault, boomerang, fireball, Yo-Yo) throws it away at that instant, spinning, on the penguin's arc (fling.h: out past the edge of the
 * screen, then gone for good); the Icy Sword freezes it (freeze.h), and a frozen soldier does not fire.
 *
 * `sniper_pose` says how it looks now (which way it faces, the recoil of a shot, the ice); the painter and the effects both
 * draw from that one answer. No SDL.
 */
#ifndef BERNIE_SNIPER_H
#define BERNIE_SNIPER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum SniperState {
    SNIPER_WATCHING,        /* standing its post: aims and fires when he is in range */
    SNIPER_FLUNG            /* struck: thrown at once, harmless, out of the screen (fling.h) */
} SniperState;

/* What happened in the last tick (bits of Sniper.events), for the effects and the sounds. */
enum {
    SNIPER_EVENT_FIRE = 1,      /* it has just lobbed a blob */
    SNIPER_EVENT_STRUCK = 2,    /* it has just been struck (a crack of cookie and a puff of crumbs) */
    SNIPER_EVENT_FROZEN = 4,    /* the Icy Sword has just frozen it */
    SNIPER_EVENT_THAWED = 8     /* it is let go */
};

typedef struct Sniper {
    bool active;
    SniperState state;
    Vec2 feet;              /* where it stands (bottom middle) */
    int facing;             /* -1 or +1 */
    float countdown;        /* seconds to the next shot (runs only while he is in range) */
    float gap;              /* seconds between its shots: its own, fixed at spawn */
    float recoil;           /* seconds since the last shot (the pose kicks back), SNIPER_RECOIL_TIME at rest */
    Body fly;               /* flung: the soldier as it flies (feet follow it) */
    float timer;            /* flung: seconds it has flown */
    float frozen;           /* seconds of ice left (freeze.h); 0 = not frozen */
    uint8_t events;
} Sniper;

/* What happened to a blob in the last tick. */
enum {
    BLOB_EVENT_SPLAT = 1,       /* it burst on the street, a wall or a roof */
    BLOB_EVENT_STUCK = 2        /* it landed on him */
};

typedef struct IcingBlob {
    bool active;
    bool dead;              /* it burst or stuck this tick: reported once, gone the next */
    Vec2 pos;               /* its middle */
    Vec2 vel;
    float age;
    uint8_t events;
} IcingBlob;

typedef struct StickyPatch {
    bool active;
    float x;                /* its middle */
    float y;                /* the street's surface */
    float life;             /* seconds left */
} StickyPatch;

typedef struct SniperField {
    FlingScreen screen;     /* what is on screen, so that a flung soldier is not gone until it is out of it (set every tick) */
    Sniper items[MAX_SNIPERS];
    IcingBlob blobs[MAX_ICING_BLOBS];
    StickyPatch patches[MAX_STICKY_PATCHES];
} SniperField;

typedef struct SniperPose {
    int facing;
    float kick;             /* 0 at rest .. 1 the instant of a shot: the recoil */
    float frozen;           /* 0 not frozen .. 1 just frozen */
} SniperPose;

void snipers_clear(SniperField *snipers);

/* Stands one on its post with its feet at `feet`, its rhythm rolled from `seed`. False when the field is full. */
bool snipers_add(SniperField *snipers, Vec2 feet, Facing facing, uint32_t seed);

/*
 * Posts along columns `first_col`..`last_col`: the tops of houses and ledges (bricks, flat for SNIPER_PERCH_COLS tiles, with SNIPER_AIR_ROWS of open air
 * over them), SNIPER_GAP_MIN_COLS to SNIPER_GAP_MAX_COLS apart (times `gap_percent`/100), closing up towards the end (enemy_ramp.h); the first from
 * SNIPER_FIRST_FROM_COL on. From `seed` (a stream of its own). Returns how many.
 */
int snipers_place(SniperField *snipers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/*
 * One tick, `target_feet` being where he stands. Soldiers in range aim and fire; blobs fly and burst. Gives how many blobs landed on `body` (his box) this tick.
 */
int snipers_update(SniperField *snipers, const TileMap *map, Vec2 target_feet, Rect body);

Rect sniper_rect(const Sniper *sniper);

/* Throws every soldier (not already flung) whose box overlaps `area` away from the blow, spinning; how many. */
int snipers_strike(SniperField *snipers, Rect area);

/* Freezes every soldier (not flung or frozen) whose box overlaps `area`; how many. */
int snipers_freeze(SniperField *snipers, Rect area);

/* The standing, unfrozen soldier touching `body` (the first), or -1. */
int snipers_touching(const SniperField *snipers, Rect body);

/* Is `body` standing in a patch of icing? */
bool snipers_patch_touching(const SniperField *snipers, Rect body);

/* How many soldiers are about (whole or crumbling), and how many blobs are in the air. */
int snipers_count(const SniperField *snipers);
int snipers_blobs_flying(const SniperField *snipers);

SniperPose sniper_pose(const Sniper *sniper);

#endif /* BERNIE_SNIPER_H */
