/*
 * player.h - Bernie Max: movement, jumping, ducking, punching, snow throwing.
 *
 * The player has no explicit state machine. Everything is derived from a few
 * orthogonal facts (on_ground, ducking, action timers), which keeps the
 * controls responsive and makes combinations such as "punch while jumping"
 * or "punch while ducking" work without extra states.
 */
#ifndef BERNIE_PLAYER_H
#define BERNIE_PLAYER_H

#include "candycane.h"
#include "enemy.h"
#include "geometry.h"
#include "debris.h"
#include "input.h"
#include "physics.h"
#include "projectile.h"
#include "tilemap.h"

/* What the renderer should show. */
typedef enum PlayerPose {
    PLAYER_POSE_IDLE,
    PLAYER_POSE_WALK,
    PLAYER_POSE_JUMP,       /* airborne, rising or falling */
    PLAYER_POSE_UPPERCUT,   /* airborne, arm up at a present overhead */
    PLAYER_POSE_SOMERSAULT, /* airborne, tucked and spinning */
    PLAYER_POSE_DUCK,
    PLAYER_POSE_DUCK_WALK,
    PLAYER_POSE_PUNCH,
    PLAYER_POSE_PUNCH_WALK,
    PLAYER_POSE_PUNCH_AIR,
    PLAYER_POSE_PUNCH_DUCK,
    PLAYER_POSE_PUNCH_DUCK_WALK,
    PLAYER_POSE_SNOW_BEND,  /* the snow cycle, in order; its last step, the */
    PLAYER_POSE_SNOW_SCOOP, /* ...and ends with PLAYER_POSE_SNOW_THROW */
    PLAYER_POSE_SNOW_WIND,
    PLAYER_POSE_SNOW_SWING,
    PLAYER_POSE_SNOW_THROW, /* the ball has left his hand: follow-through */
    PLAYER_POSE_CANE_WIND,  /* the same cycle with a candy cane in hand: the */
    PLAYER_POSE_CANE_SWING  /* bend, grab and follow-through poses are shared */
} PlayerPose;

typedef struct Player {
    Body body;
    Facing facing;
    bool on_ground;
    bool ducking;
    bool jumping;               /* rising because of a jump (variable height) */
    bool somersaulting;         /* in the mid-air somersault (until he lands) */
    bool somersault_used;       /* ...already done in this jump */
    float coyote_timer;         /* seconds left to jump after leaving a ledge */
    float jump_buffer_timer;    /* seconds an early jump press stays valid */
    float punch_timer;          /* seconds left in the punch; 0 when idle */
    float uppercut_timer;       /* arm stays up this long after breaking one */
    bool present_overhead;      /* a present is within reach above his head */
    bool on_snow;               /* standing on ground with snow on top */
    bool snow_active;           /* in a scoop-and-throw cycle (Shift held) */
    bool cane_throw;            /* ...and it is a candy cane he is throwing */
    bool cane_grabbed;          /* ...and it has been taken from the ground */
    int cane_target;            /* ...which one, in the CaneField */
    int sword_hits;             /* hits left in the cane he wields; 0 = none */
    bool snow_thrown;           /* ...and the ball has already left his hand */
    float snow_time;            /* seconds into the cycle */
    float snow_cooldown;        /* seconds before the next cycle may start */
    float walk_distance;        /* pixels walked on the ground, drives the walk cycle */
    float stagger_timer;        /* seconds he reels from a shove: no steering */
    float invulnerable_timer;   /* seconds before another penguin can shove him */
} Player;

/* Places Bernie standing with his feet at `feet` (bottom-centre of the box). */
void player_init(Player *player, Vec2 feet);

/*
 * Advances one tick. Punching, or bumping a head against a ceiling, may
 * destroy breakable tiles in `map` (their fragments go to `debris`);
 * the snow cycle adds snowballs to `projectiles`. Standing in front of a
 * candy cane in `canes` (which may be NULL for none) with Shift throws it
 * instead, and ducking there takes it as a sword. A punch, a sword swing or a
 * somersault landing that reaches a penguin in `enemies` (NULL for none)
 * throws it out of the screen; with a sword that counts as a hit.
 */
void player_update(Player *player, const Input *input, TileMap *map,
                   CaneField *canes, EnemyField *enemies,
                   ProjectilePool *projectiles, DebrisPool *debris);

/*
 * A penguin shoves him: up and away in `dir` (-1 or +1), cutting short a snow
 * throw, and he cannot be shoved again for PLAYER_INVULNERABLE_TIME. Returns
 * false (and does nothing) while he still cannot be.
 */
bool player_bump(Player *player, int dir);

/* True while he wields a cane as a sword. */
bool player_has_sword(const Player *player);

PlayerPose player_pose(const Player *player);

/* Step of the 4-frame walk cycle (0..3). */
int player_walk_step(const Player *player);

/*
 * Writes the area just under his feet and returns true while a somersault is
 * falling and smashing whatever it lands on (penguins are tested against the
 * same box).
 */
bool player_stomp_rect(const Player *player, Rect *out);

/* Writes the fist hitbox and returns true while a punch can hit things. */
bool player_fist_rect(const Player *player, Rect *out);

#endif /* BERNIE_PLAYER_H */
