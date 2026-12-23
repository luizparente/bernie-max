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
 *   penguin hit       a penguin is struck the first time: it tumbles and comes back
 *   penguin banish    ...and struck again while dazed: it is sent off for good
 *   hurt            Bernie is shoved by a penguin or hit by a snowman's ball
 *   boomerang throw the throw cycle begins (the charge rises for the wind-up,
 *                   the snap lands as it leaves his hand)
 *   boomerang catch it lands in his hand
 *   stage clear     Bernie touches the goal pole of a stage chosen from the map
 *   boomerang whirr (a loop, not an event: Sfx.loop) its spin, for as long as
 *                   it is in the air: louder near him and on screen, higher in
 *                   pitch while it flies towards him and lower going away
 *   (taking the boomerang off the snow is the pickup chime)
 *   plane engine    (loops: Sfx.engine, Sfx.wind) the red biplane of Aurora Ridge, following its throttle and speed
 *   plane start / climb / dive / backfire   the engine catching; the nose lifting; the nose dropping; the throttle cut
 */
#ifndef BERNIE_SFX_H
#define BERNIE_SFX_H

#include <stdbool.h>
#include <stdint.h>

#include "world/game.h"
#include "world/game_lanterns.h"
#include "player/projectile.h"
#include "core/rng.h"
#include "sound/synth.h"

enum {
    SFX_MAX_EVENTS = 16     /* most sounds reported for one tick */
};

typedef struct SoundEvent {
    SoundId sound;
    float gain;     /* 0 .. 1 */
    float pan;      /* -1 (left) .. +1 (right) */
    float pitch;    /* playback speed: 1 as rendered, a little more is higher */
} SoundEvent;

/* A sound that runs for as long as something lasts, set afresh every tick. */
typedef struct SoundLoop {
    SoundId sound;
    float gain;     /* 0 is silent: nothing is sounding */
    float pan;
    float pitch;
} SoundLoop;

typedef struct Sfx {
    SoundLoop loop;                     /* what is sounding on and on, this tick */
    SoundLoop engine;                   /* the biplane's engine and... */
    SoundLoop wind;                     /* ...the wind past it (sfx_plane.h) */
    bool was_flying;                    /* the sky stage was being flown last tick */
    int plane_gap;                      /* ticks until the next flight sound may be heard */
    int last_cmd_x;                     /* what the plane was asked last tick */
    int last_cmd_y;
    bool was_boom_active;               /* the throw cycle was running */
    bool boom_standing;                 /* the boomerang stood in the snow */
    float boom_distance;                /* how far it was from him last tick, or -1 */
    Rng rng;                            /* the small pitch variations */
    bool was_jumping;                   /* what the last tick showed... */
    bool was_somersault;
    bool was_punching;
    bool claire_was_jumping;            /* the same three, for his sister (sfx_claire.h) */
    bool claire_was_somersault;
    bool claire_was_punching;
    bool was_released;                  /* a snow or cane throw has let go of its missile */
    bool was_scooping;                  /* his hand is in the snow */
    int scoop_idle[MAX_SNOWMEN];        /* ticks since each snowman last dug in */
    ProjectileState ball_state[2 * MAX_PROJECTILES];    /* Bernie's balls, then the snowmen's */
    float ball_age[2 * MAX_PROJECTILES];                /* seconds each had flown, last tick */
    bool was_hurt;                      /* ...and in the grace period after a shove */
    bool cane_standing[MAX_CANES];      /* which canes stood */
    int8_t penguin_state[MAX_PENGUINS];    /* each penguin's PenguinState, -1 if none */
    int last_lava_falls;                /* the falls into lava so far: a rise is a plunge */
    int last_water_falls;               /* the falls into the lake's water so far: a rise is a splash */
    int last_syrup_falls;               /* the falls into the village's syrup so far: a rise is a plop */
    int last_lava_spits;                /* the spits thrown so far: a rise is a "fwoomp" */
    bool bell_charged;                     /* the bell's charge was full (sfx_pass.h: one shimmer as it fills) */
    bool floe_riding;                      /* he was riding a floe last tick (its creak sounds once as he steps on)... */
    bool watch_charged;                    /* the watch's charge was full (sfx_watch.h) */
    bool cannon_charged;                   /* the cannon's charge was full (the 'ting' is sounded once as it fills)... */
    bool mirror_charged;                   /* ...and the Sunlight Hand Mirror's */
    bool lantern_standing[GAME_LANTERNS];  /* the Fire Lantern lay on the floor (the stage's own, and one he brought: game_lanterns.h) */
    int mine_drip_gap;                  /* Abandoned Mine: ticks until the next drip (sfx_mine.h) */
    int mine_cart_col;                  /* ...and the column the cart was over last tick */
    int last_room_entries;              /* the rooms he had come into last tick: a rise is a new room */
    int last_countdown;                 /* the number counted down last tick (0: none) */
    int last_money;                     /* what he had last tick: a rise is a coin taken */
    int coin_side;                      /* -1 or +1: the ear the next bling is heard in */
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
