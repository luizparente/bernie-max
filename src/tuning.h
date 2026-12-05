/*
 * tuning.h - Gameplay feel constants.
 *
 * Every value here is meant to be tweaked while play-testing.
 * Units: pixels and seconds (so speeds are px/s and accelerations px/s^2).
 */
#ifndef BERNIE_TUNING_H
#define BERNIE_TUNING_H

/* ---- Bernie: body ------------------------------------------------------ */
#define PLAYER_WIDTH            12.0f
#define PLAYER_HEIGHT           22.0f   /* standing */
#define PLAYER_DUCK_HEIGHT      16.0f   /* fits a one-tile-high gap exactly */

/* ---- Bernie: horizontal movement --------------------------------------- */
#define PLAYER_MAX_SPEED        100.0f
#define PLAYER_CRAWL_SPEED       40.0f  /* forced duck (no room to stand up) */
#define PLAYER_GROUND_ACCEL     650.0f
#define PLAYER_GROUND_FRICTION  750.0f
#define PLAYER_TURN_DECEL      1100.0f  /* braking while pushing the other way */
#define PLAYER_DUCK_FRICTION    300.0f  /* ducking keeps a short slide */
#define PLAYER_AIR_ACCEL        480.0f
#define PLAYER_AIR_DRAG         120.0f

/* ---- Bernie: jumping and gravity --------------------------------------- */
#define PLAYER_JUMP_SPEED       360.0f  /* ~4.5 tiles with the button held */
#define PLAYER_JUMP_CUT_SPEED   140.0f  /* upward speed cap once released */
#define PLAYER_GRAVITY_RISE     900.0f
#define PLAYER_GRAVITY_FALL    1300.0f
#define PLAYER_MAX_FALL_SPEED   380.0f
#define PLAYER_COYOTE_TIME        0.08f /* grace after walking off a ledge */
#define PLAYER_JUMP_BUFFER_TIME   0.10f /* early press remembered until landing */

/* ---- Bernie: punch ------------------------------------------------------ */
#define PLAYER_PUNCH_DURATION     0.30f
#define PLAYER_PUNCH_ACTIVE_START 0.08f /* seconds after start the fist is live */
#define PLAYER_PUNCH_ACTIVE_END   0.22f
#define PLAYER_FIST_REACH         8.0f  /* beyond the body edge */
#define PLAYER_FIST_HEIGHT        8.0f
#define PLAYER_FIST_TOP_STAND    13.0f  /* top of fist above the feet */
#define PLAYER_FIST_TOP_DUCK      9.0f

/* ---- Bernie: snowballs -------------------------------------------------- */
#define PLAYER_THROW_DURATION     0.20f
#define PLAYER_MAX_SNOWBALLS      2     /* simultaneously in flight */
#define PLAYER_HAND_TOP_STAND    14.0f  /* top of a thrown ball above the feet */
#define PLAYER_HAND_TOP_DUCK     10.0f

/* ---- Animation ---------------------------------------------------------- */
#define PLAYER_WALK_STRIDE_PX     6.0f  /* distance walked per animation step */

/* ---- Snowball projectile ------------------------------------------------ */
#define MAX_PROJECTILES          8
#define SNOWBALL_SIZE            6.0f
#define SNOWBALL_SPEED         170.0f
#define SNOWBALL_START_VY       60.0f
#define SNOWBALL_BOUNCE_SPEED  200.0f
#define SNOWBALL_GRAVITY       900.0f
#define SNOWBALL_MAX_FALL      300.0f
#define SNOWBALL_LIFETIME        3.0f
#define SNOWBALL_BURST_TIME      0.15f

#endif /* BERNIE_TUNING_H */
