/*
 * sfx.h - Works out which sound effects the game just earned.
 *
 * Like fx.h, this only ever *reads* a Game: it watches what changed during a
 * tick and says which sounds go with it, where they come from, and how loud.
 * It owns its own random generator and feeds nothing back, so the simulation
 * plays identically with or without it, and it contains no SDL (audio.c plays
 * what it reports). That also makes it testable without a sound card.
 *
 *   jump            Bernie leaves the ground, or a ladder, in a jump
 *   punch           a punch or sword swing starts (hit or miss)
 *   snowman awake   a snowman jolts awake
 *   present break   a present shatters (punch, head, snowball, somersault)
 *   cane break      a candy cane shatters
 *   pickup          an item is taken (today a planted candy cane; every new
 *                   kind of item adds its line to observe_pickups in sfx.c)
 *   snow scoop      Bernie, or a snowman, scoops snow up off the ground
 *   snowball throw  a snowball leaves his hand, or a snowman's
 *   snowball hit    a snowball bursts on the ground, a wall, a present, a
 *                   penguin, Bernie or another ball (not when it just times out)
 *   cane throw      a candy cane leaves his hand (grabbed from the ground or
 *                   wielded as a sword)
 *   enemy hit       a penguin is struck the first time: it tumbles and comes back
 *   enemy banish    ...and struck again while dazed: it is sent off for good
 *   hurt            Bernie is shoved by a penguin or hit by a snowman's ball
 */
#ifndef BERNIE_SFX_H
#define BERNIE_SFX_H

#include <stdbool.h>
#include <stdint.h>

#include "game.h"
#include "projectile.h"
#include "rng.h"
#include "synth.h"

enum {
    SFX_MAX_EVENTS = 16     /* most sounds reported for one tick */
};

typedef struct SoundEvent {
    SoundId sound;
    float gain;     /* 0 .. 1 */
    float pan;      /* -1 (left) .. +1 (right) */
    float pitch;    /* playback speed: 1 as rendered, a little more is higher */
} SoundEvent;

typedef struct Sfx {
    Rng rng;                            /* the small pitch variations */
    bool was_jumping;                   /* what the last tick showed... */
    bool was_punching;
    bool was_released;                  /* a snow or cane throw has let go of its missile */
    bool was_scooping;                  /* his hand is in the snow */
    int scoop_idle[MAX_SNOWMEN];        /* ticks since each snowman last dug in */
    ProjectileState ball_state[2 * MAX_PROJECTILES];    /* Bernie's balls, then the snowmen's */
    float ball_age[2 * MAX_PROJECTILES];                /* seconds each had flown, last tick */
    bool was_hurt;                      /* ...and in the grace period after a shove */
    bool cane_standing[MAX_CANES];      /* which canes stood */
    int8_t enemy_state[MAX_ENEMIES];    /* each penguin's EnemyState, -1 if none */
    int last_deaths;                    /* the level being listened to: a new... */
    int last_levels;                    /* ...one is a cut, not pickups */
    SoundEvent events[SFX_MAX_EVENTS];  /* the sounds of the tick just seen */
    int count;
} Sfx;

void sfx_init(Sfx *sfx, uint32_t seed);

/*
 * Observes the game after one simulation tick. Replaces `sfx->events` and
 * `sfx->count` with the sounds that tick brought about (usually none).
 */
void sfx_update(Sfx *sfx, const Game *game);

/*
 * How a sound at world x position `x` is heard with the camera where it is:
 * panned toward the side it is on and, once off screen, quieter, fading out
 * over one screen width past the edge. Written to `gain` and `pan`.
 */
void sfx_place(const Game *game, float x, float *gain, float *pan);

#endif /* BERNIE_SFX_H */
