/*
 * quake.[ch] - The earthquake that shakes Abandoned Mine every MINE_QUAKE_INTERVAL seconds (the user, 2026-12-18: "a surprise element... make it a big one"). A quake is not a thing in the
 * level but a clock: it begins on its own, grows over QUAKE_ATTACK_TIME, rages, and dies away over QUAKE_RELEASE_TIME. Everything that feels it asks for a pure function of how far into it
 * we are: `quake_strength` (0..1), `quake_sway` (the sideways heave, signed and never the same twice, strength included) and `quake_shake` (how far the picture is thrown). The game turns the
 * sway into a push on him and Claire and the heaves into hops (game_quake.h); the screen, the lamps, the dust and the rumble only read. A stage without one has interval 0. No SDL.
 */
#ifndef BERNIE_QUAKE_H
#define BERNIE_QUAKE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    QUAKE_EVENT_BEGIN = 1,      /* the first tremor, this tick */
    QUAKE_EVENT_END = 2,        /* it has died away (or was cut short by the stage's end) */
    QUAKE_EVENT_RUMBLE = 4,     /* time for another rumble of sound: at the start and then every QUAKE_RUMBLE_GAP */
    QUAKE_EVENT_HEAVE = 8       /* the ground heaves, this tick (strong enough to bounce whoever stands on it) */
};

typedef struct Quake {
    float interval;             /* seconds between onsets; 0 = this stage has no quakes */
    float clock;                /* seconds since the last onset (or the level began) */
    bool shaking;
    float t;                    /* seconds into the quake while it shakes */
    int count;                  /* quakes so far on this level */
    uint32_t events;            /* QUAKE_EVENT_* of the last tick */
} Quake;

/* A fresh clock: the first quake comes `interval` seconds on (0 = none ever). */
void quake_init(Quake *quake, float interval);

/* One tick. `calm` (the stage is won) lets none begin and ends one that is going. */
void quake_update(Quake *quake, bool calm);

/* 0 when still, rising smoothly to 1 and falling smoothly back to 0 at the end. */
float quake_strength(const Quake *quake);

/* The sideways heave, -1..1, the strength folded in: three rhythms that never line up. */
float quake_sway(const Quake *quake);

/* How far the whole picture is thrown this tick, in whole pixels (0, 0 when still). */
void quake_shake(const Quake *quake, int *dx, int *dy);

#endif /* BERNIE_QUAKE_H */
