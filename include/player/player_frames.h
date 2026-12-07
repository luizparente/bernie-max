/*
 * player_frames.h - Every drawn frame of Bernie.
 *
 * No SDL here: the animation logic (bernie_anim.h) chooses frames from this
 * list and the sprite atlas (sprites.h) paints them, and neither needs the
 * other. Every frame is a SPRITE_PLAYER_SIZE square, drawn facing right, with
 * his hitbox centred horizontally and its bottom on the last row.
 */
#ifndef BERNIE_PLAYER_FRAMES_H
#define BERNIE_PLAYER_FRAMES_H

typedef enum PlayerFrame {
    /* Standing: he breathes (two frames), blinks (the same two, eyes shut) and,
     * if left alone long enough, taps a foot. */
    PF_IDLE_0,
    PF_IDLE_1,
    PF_IDLE_BLINK_0,
    PF_IDLE_BLINK_1,
    PF_IDLE_TAP,

    /*
     * The walk is an eight-frame gait: contact, down, passing and up for each
     * leg. Frame 0 is a passing pose, almost the standing one, so a walk grows
     * out of standing and settles back into it without a pop.
     */
    PF_WALK_0,
    PF_WALK_1,
    PF_WALK_2,
    PF_WALK_3,
    PF_WALK_4,
    PF_WALK_5,
    PF_WALK_6,
    PF_WALK_7,
    PF_SKID,                    /* braking hard against his own momentum */

    /* In the air, by vertical speed: just left the ground, still rising, the
     * top of the arc, starting to fall, falling fast. */
    PF_JUMP_RISE_0,
    PF_JUMP_RISE_1,
    PF_JUMP_APEX,
    PF_JUMP_FALL_0,
    PF_JUMP_FALL_1,
    PF_LAND_0,                  /* squashed by a landing... */
    PF_LAND_1,                  /* ...and straightening up */
    PF_UPPERCUT,                /* arm thrown up at a present overhead */

    PF_DUCK,
    PF_DUCK_WALK_0,             /* the shuffle: one boot, then the other, lifts */
    PF_DUCK_WALK_1,

    PF_PUNCH,
    PF_PUNCH_WALK_0,            /* punching while striding */
    PF_PUNCH_WALK_1,
    PF_PUNCH_AIR,
    PF_PUNCH_DUCK,
    PF_PUNCH_DUCK_WALK_0,
    PF_PUNCH_DUCK_WALK_1,

    PF_SNOW_BEND,               /* the snow cycle: lean down to the snow, */
    PF_SNOW_SCOOP,              /* pack a ball in the hand, */
    PF_SNOW_WIND,               /* stand with the arm cocked back, */
    PF_SNOW_SWING,              /* arm forward, the ball still in the fist */
    PF_SNOW_THROW,              /* the ball is gone: follow-through */

    /* The same cycle with a candy cane: the bend, grab and follow-through
     * frames above are shared; these two differ in having no snowball. The
     * cane in his hand is drawn over the frame (see bernie_held_cane). */
    PF_CANE_WIND,
    PF_CANE_SWING,

    /*
     * Throwing the golden boomerang, in order: crouching into it with the arm
     * swinging back (coil), the whole body wound up, the arm cocked right back
     * and up (wind), the lunge as the arm snaps through (snap), the follow-
     * through with the arm out low and long, and the hand held out to catch it.
     * The boomerang in his hand is drawn over the frames that have it (see
     * bernie_held_boomerang).
     */
    PF_BOOM_COIL,
    PF_BOOM_WIND,
    PF_BOOM_SNAP,
    PF_BOOM_FOLLOW,
    PF_BOOM_CATCH,

    /* The same throws in mid-air, with the legs of a jump: a cane's wind-up and
     * swing and the follow-through that both share, and the boomerang's wind-up
     * (there is no crouch to coil into in the air), snap and follow-through. */
    PF_CANE_AIR_WIND,
    PF_CANE_AIR_SWING,
    PF_THROW_AIR,
    PF_BOOM_AIR_WIND,
    PF_BOOM_AIR_SNAP,
    PF_BOOM_AIR_FOLLOW,

    /* Climbing a ladder, seen from behind: the left hand reaches and the right
     * foot steps (0), passing (1), the right hand and the left foot (2),
     * passing (3). Never mirrored. */
    PF_CLIMB_0,
    PF_CLIMB_1,
    PF_CLIMB_2,
    PF_CLIMB_3,

    /*
     * The mid-air somersault: one tucked-up Bernie, turned an eighth of a turn
     * further each frame (clockwise when he faces right).
     */
    PF_SOMERSAULT_0,
    PF_SOMERSAULT_1,
    PF_SOMERSAULT_2,
    PF_SOMERSAULT_3,
    PF_SOMERSAULT_4,
    PF_SOMERSAULT_5,
    PF_SOMERSAULT_6,
    PF_SOMERSAULT_7,

    PF_COUNT
} PlayerFrame;

enum {
    PF_WALK_FRAMES = 8,
    PF_SOMERSAULT_FRAMES = 8,
    SOMERSAULT_PIVOT_Y = 9,     /* the spin's centre, px above his feet */
    SPRITE_PLAYER_SIZE = 24
};

/*
 * Where the scarf is tied while he is tucked, in the ball's own (unturned)
 * pixels: from its centre, x toward the way he faces and y down. The
 * animation turns it with the ball.
 */
#define SOMERSAULT_NECK_X   (-5.5f)
#define SOMERSAULT_NECK_Y   (-1.5f)

#endif /* BERNIE_PLAYER_FRAMES_H */
