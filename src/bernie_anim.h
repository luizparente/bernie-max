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

#include "geometry.h"
#include "player.h"
#include "player_frames.h"
#include "rng.h"

enum {
    SCARF_NODES = 7     /* a chain from the neck to the tip of the scarf */
};

typedef struct ScarfNode {
    Vec2 pos;           /* world pixels */
    Vec2 prev;          /* last tick's position (Verlet integration) */
} ScarfNode;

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
    ScarfNode scarf[SCARF_NODES];
} BernieAnim;

/* How a candy cane in his hand is shown in a frame. */
typedef enum HeldCane {
    HELD_NONE,
    HELD_CARRY,         /* resting in the hand, pointing up and forward */
    HELD_BACK,          /* wound back for a throw */
    HELD_SWING          /* held out forward: a sword swing, or the throw's swing */
} HeldCane;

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
