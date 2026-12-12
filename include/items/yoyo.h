/*
 * yoyo.[ch] - The Clockwork Yo-Yo: the brass wind-up toy in the gift box at the end of the Paint and Packing Hall.
 *
 * In his hand it takes the lantern's place (Shift, Ctrl and Alt use it; fireball.h's lantern and the cannon are the same hand). A TAP throws it forward on its tether, YOYO_RANGE_PX
 * (about four tiles) at YOYO_OUT_SPEED, and it snaps back at YOYO_BACK_SPEED; keep FIRE HELD for YOYO_SPIN_HOLD after the throw and it spins round him in a circle instead
 * (YOYO_SPIN_RADIUS_PX, YOYO_SPIN_SPEED) for as long as it is held, at most YOYO_SPIN_MAX_TIME. It is unlimited, with a short cooldown (YOYO_COOLDOWN) after it is back in his hand.
 * While it is out it strikes whatever its box meets, every tick (every creature handles it like the fist: game_yoyo.h), and it is the only thing that turns the valves
 * and levers (valve.h). Its tether is drawn from his hand to it. A fall puts it back where he fell, and it goes with him to the next stage (carry.h). No SDL.
 */
#ifndef BERNIE_YOYO_H
#define BERNIE_YOYO_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"

typedef enum YoyoState {
    YOYO_HELD,          /* in his hand */
    YOYO_OUT,           /* thrown, going out on its tether */
    YOYO_BACK,          /* snapping back */
    YOYO_SPIN           /* spinning round him */
} YoyoState;

enum {
    YOYO_EVENT_THROW = 1,       /* it has just been thrown */
    YOYO_EVENT_SPIN = 2,        /* it has just begun to spin */
    YOYO_EVENT_CATCH = 4,       /* it is back in his hand */
    YOYO_EVENT_HIT = 8          /* it has struck something this tick */
};

typedef struct Yoyo {
    YoyoState state;
    Vec2 hand;          /* where his fist is (the tether's end) */
    Vec2 pos;           /* the middle of the yo-yo */
    int dir;            /* -1 or +1: the way it was thrown */
    float reach;        /* px out from the hand along the tether (thrown) or the radius (spinning) */
    float held;         /* seconds fire has been held since the throw */
    float spin_time;    /* seconds spinning */
    float angle;        /* radians round him while it spins */
    float cooldown;     /* seconds before it may be thrown again */
    uint8_t events;
} Yoyo;

void yoyo_clear(Yoyo *yoyo);

/* Throws it from `hand` toward `dir`. False when it is not in his hand or is cooling down. */
bool yoyo_throw(Yoyo *yoyo, Vec2 hand, int dir);

/* One tick, with his fist now at `hand` and whether fire is `held` down (the caller clears `events` first: a throw in the same tick sets one). */
void yoyo_update(Yoyo *yoyo, Vec2 hand, bool held);

/* Is it out and striking, and the box it strikes with? */
bool yoyo_striking(const Yoyo *yoyo);
Rect yoyo_rect(const Yoyo *yoyo);

/* The way it moves now, -1 or +1 (what a creature struck by it is flung toward). */
int yoyo_direction(const Yoyo *yoyo);

#endif /* BERNIE_YOYO_H */
