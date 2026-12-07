/*
 * bernie_anim.h - How Bernie looks as he moves: which frame to show, and his
 * scarf.
 *
 * Presentation only. The engine decides what Bernie is doing (player_pose());
 * this module watches it, keeps a little memory (how long he has stood still,
 * whether he just landed, which way his scarf is blowing) and turns that into
 * a smooth picture. It only ever reads a Player and has its own random
 * generator, so it can never change how the game plays, and the same game
 * always animates the same way.
 */
#ifndef BERNIE_BERNIE_ANIM_H
#define BERNIE_BERNIE_ANIM_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "player/player.h"
#include "player/player_frames.h"
#include "core/rng.h"
#include "presentation/scarf.h"

enum {
    SCARF_NODES = 7,    /* a chain from the neck to the tip of the scarf */
    CLIMB_SCARF_NODES = 5   /* ...of which the tail down his back on a ladder shows this many */
};

typedef struct BernieAnim {
    PlayerFrame frame;              /* what to draw right now */
    Vec2 neck;                      /* where the scarf is tied, in world px */

    float time;                     /* seconds, drives small flutters */
    Rng rng;
    float idle_time;                /* seconds spent standing about */
    float blink_timer;              /* seconds until the next blink */
    int blink_left;                 /* ticks the eyes stay shut */
    int land_ticks;                 /* ticks since a hard landing, 0 = none */
    bool was_on_ground;
    float last_vy;
    int settle_ticks;               /* easing from a stride into standing */
    PlayerFrame settle_frame;
    int walk_index;                 /* where in the gait he was last */
    float spin_time;                /* seconds into a somersault, 0 = none */
    float neck_side;                /* -1..1: which side the scarf hangs on */
    bool ready;                     /* the scarf has been placed */
    float climb_seen;               /* climb_distance last tick: is he moving? */
    float climb_blend;              /* 0..1: how far the scarf is tied at his back,
                                     * for a ladder, rather than at his neck */
    ScarfNode scarf[SCARF_NODES];

    /* Set from outside (fx.c) each tick; both 0 in a still, windless world. */
    float wind;                     /* px/tick^2 the air pushes the scarf and hair, +x */
    float ripple;                   /* extra flutter of the scarf in the breeze */

    /* The cowlick on the crown: a spring that leans away from his motion. */
    float tuft_lean;                /* px, world x, + is to the right */
    float tuft_lean_vel;
    float tuft_lift;                /* -1 flattened .. +1 standing tall */
    float tuft_lift_vel;
    PlayerFrame tuft_frame;         /* the frame it saw last, to feel the steps */

    /* Cold: after standing about he shivers now and then. */
    int shake_x;                    /* px to draw him (and his scarf) to one side */
} BernieAnim;

/*
 * The cowlick as rows of hair going up from the crown: row 0 is the base, on the
 * top of the head, and `dx[i]` is how far row i is shifted sideways in world
 * pixels (+ right) by the lean. `rows` is how tall it stands, 2 to
 * TUFT_MAX_ROWS. None (rows 0) while he is tucked in a somersault.
 */
enum { TUFT_MAX_ROWS = 4 };
typedef struct Tuft {
    int rows;
    int dx[TUFT_MAX_ROWS];
} Tuft;

Tuft bernie_tuft(const BernieAnim *anim);

/* How a candy cane in his hand is shown in a frame. */
typedef enum HeldCane {
    HELD_NONE,
    HELD_CARRY,         /* resting in the hand, pointing up and forward */
    HELD_BACK,          /* wound back for a throw */
    HELD_SWING,         /* held out forward: the swing of a thrown cane */
    HELD_SLASH          /* a sword strike: see sword_strike() */
} HeldCane;

/*
 * How the golden boomerang in his hand is shown in a frame: resting in the
 * hand, held in the arm swinging back for the throw (coil), or spinning up in
 * the fist cocked behind his head (charge). Not at all in the frames after the
 * release, and not while he is tucked, climbing, punching or scooping snow.
 */
typedef enum HeldBoomerang {
    HELD_BOOM_NONE,
    HELD_BOOM_CARRY,
    HELD_BOOM_COIL,
    HELD_BOOM_CHARGE
} HeldBoomerang;

/*
 * Where the middle of the boomerang is in `frame`, as an offset from the middle
 * of his feet (x toward the way he faces, y up).
 */
HeldBoomerang bernie_held_boomerang(PlayerFrame frame, Vec2 *grip);

/*
 * Where the sword is `seconds` into a strike (a punch with a sword in hand):
 * snapped back and up, cut forward and down in a blink, held out through the
 * follow-through, then brought back to rest. Presentation only; the hit itself
 * is the fist box the engine already uses.
 */
typedef struct SwordStrike {
    float degrees;      /* the blade's direction: 0 forward, -90 up, +90 down */
    Vec2 hand;          /* how far the hand moves from the fist (x forward, y up) */
} SwordStrike;

SwordStrike sword_strike(float seconds);

/* Strike times the renderer uses for its flash and its trail. */
#define SWORD_STRIKE_IMPACT 0.080f      /* the fist box goes live: it lands here */
#define SWORD_STRIKE_TRAIL_START 0.040f /* the cut, in which it leaves a trail */
#define SWORD_STRIKE_TRAIL_END 0.140f

/*
 * What to draw in his hand in `frame` and where the grip is, as an offset from
 * the middle of his feet (x toward the way he faces, y up). `sword` says he
 * wields one; the frames of a throw show their cane whatever `sword` is.
 */
HeldCane bernie_held_cane(PlayerFrame frame, bool sword, Vec2 *grip);

void bernie_anim_init(BernieAnim *anim, uint32_t seed);

/* Observes `player` after one simulation tick; picks the frame and moves the
 * scarf. */
void bernie_anim_update(BernieAnim *anim, const Player *player);

/* Which of the gait's eight frames is `distance` pixels into a walk. */
int bernie_walk_index(float distance);

/* The frame a walk shows `distance` pixels in. */
PlayerFrame bernie_walk_frame(float distance);

#endif /* BERNIE_BERNIE_ANIM_H */
