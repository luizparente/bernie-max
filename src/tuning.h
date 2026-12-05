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
#define PLAYER_DUCK_SPEED        50.0f  /* ducked walking: half the top speed */
#define PLAYER_GROUND_ACCEL     650.0f
#define PLAYER_GROUND_FRICTION  750.0f
#define PLAYER_TURN_DECEL      1100.0f  /* braking while pushing the other way */
#define PLAYER_DUCK_FRICTION    300.0f  /* slowing down while ducked (a short slide) */
#define PLAYER_AIR_ACCEL        480.0f  /* steering while airborne */
#define PLAYER_AIR_DRAG           0.0f  /* none: momentum is kept in the air */

/*
 * ---- Jumping and gravity --------------------------------------------------
 * One constant gravity acts on everything, rising or falling, so a jump is a
 * symmetric parabola (h = v^2 / 2g, apex at t = v / g). Instead of picking g
 * and v by hand we choose how high and how long the jump is and derive both:
 *   g = 2h / t^2        v = 2h / t
 */
#define PLAYER_JUMP_HEIGHT       50.4f  /* px at the apex, button held (~3 tiles) */
#define PLAYER_JUMP_APEX_TIME     0.35f /* seconds from take-off to the apex */
#define GRAVITY    (2.0f * PLAYER_JUMP_HEIGHT / \
                    (PLAYER_JUMP_APEX_TIME * PLAYER_JUMP_APEX_TIME))
#define PLAYER_JUMP_SPEED  (2.0f * PLAYER_JUMP_HEIGHT / PLAYER_JUMP_APEX_TIME)

#define PLAYER_JUMP_CUT_SPEED   140.0f  /* upward speed cap once released */
#define PLAYER_MAX_FALL_SPEED   380.0f  /* terminal velocity */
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

/* ---- Breaking blocks ---------------------------------------------------- */
#define PLAYER_HEAD_BUMP_REACH    1.0f  /* px above the head that count as a hit */
#define PLAYER_UPPERCUT_REACH    32.0f  /* a present this close above raises the arm */
#define PLAYER_UPPERCUT_HOLD      0.20f /* arm stays raised after breaking one (s) */
#define MAX_DEBRIS              128
#define DEBRIS_GRID               4     /* a block shatters into GRID^2 pieces */
#define DEBRIS_SPREAD            14.0f  /* sideways px/s per px from block centre */
#define DEBRIS_POP_SPEED        230.0f  /* initial upward speed */
#define DEBRIS_POP_SLOPE          8.0f  /* extra lift per px above block centre */
#define DEBRIS_JITTER_X          25.0f  /* random +/- sideways px/s */
#define DEBRIS_JITTER_Y          30.0f  /* random +/- vertical px/s */
#define DEBRIS_SPIN_MIN           4.0f  /* tumble speed, quarter turns/s */
#define DEBRIS_SPIN_MAX          12.0f
#define DEBRIS_LIFETIME           1.6f  /* long enough to fall off the screen */

/* ---- Camera ------------------------------------------------------------- */
/*
 * Bernie moves freely inside a dead zone, measured from the left edge of the
 * view as a fraction of its width; the camera only moves when he leaves it.
 * The zone sits left of centre so more of the way ahead is visible.
 */
#define CAMERA_ZONE_LEFT          0.30f
#define CAMERA_ZONE_RIGHT         0.45f

/* ---- Levels ------------------------------------------------------------- */
/*
 * Every generated level is exactly this long, whatever the difficulty. At the
 * typical pace of a player who is jumping, ducking and stopping to punch
 * presents (well under the top speed) this is five to seven minutes.
 */
#define LEVEL_LENGTH_COLS      1700

/* ---- Animation ---------------------------------------------------------- */
#define PLAYER_WALK_STRIDE_PX     6.0f  /* distance walked per animation step */
#define PLAYER_WALK_MIN_SPEED     1.0f  /* slower than this he is standing still */

/* ---- Snowball projectile ------------------------------------------------ */
#define MAX_PROJECTILES          8
#define SNOWBALL_SIZE            6.0f
#define SNOWBALL_SPEED         170.0f
#define SNOWBALL_START_VY       60.0f
#define SNOWBALL_BOUNCE_SPEED  200.0f
#define SNOWBALL_MAX_FALL      300.0f
#define SNOWBALL_LIFETIME        3.0f
#define SNOWBALL_BURST_TIME      0.15f

#endif /* BERNIE_TUNING_H */
