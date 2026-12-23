/*
 * witch_boss.h - The Evil Witch as a foe: the fight in the secret chamber (SEMI_ROUNDS rounds) and the last one in the Cold Cemetery (FINAL_ROUNDS rounds, in which she also raises the dead).
 *
 * A round is a string of her tricks, then she sinks low and DIZZY: BOSS_ROUND_HITS blows end the round (if the dizzy time runs out first she does the round's tricks again, the hits kept).
 * Her tricks, each with its warning:
 *   HEX     the wand up with its orb swelling, then a ball of green fire that drops to the floor and rolls along it: jump it;
 *   SWOOP   she draws back to one side and glares, then crosses the ground low on her broom: duck under it (or leap over);
 *   SKULLS  dust falls from the roof over a spot, then a skull drops there;
 *   SUMMON  (the last fight only) BOSS_EVENT_SUMMON: the rules raise a Grave Crawler and a skeleton (world/game_showdown.c).
 * Each round is faster than the one before. Outside her dizzy spell a blow only rings off her magic (BOSS_EVENT_SHIELD): he still bounces off it. When the last round is won she is DEFEATED.
 * The script's entrances and exits (flying in, falling, fleeing) are moves she is told to make. `pos` is where she sits on her broom. No SDL; the picture is render/draw_witch_rig.h.
 */
#ifndef BERNIE_WITCH_BOSS_H
#define BERNIE_WITCH_BOSS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"

typedef enum BossMove {
    BOSS_ABSENT,
    BOSS_ENTER,         /* flying in, cackling */
    BOSS_HOVER,         /* between tricks */
    BOSS_CAST,          /* the warning before a hex */
    BOSS_HURL,
    BOSS_AIM,           /* drawn back to one side, glaring: a swoop is coming */
    BOSS_SWOOP,
    BOSS_SHAKE,         /* calling the skulls down */
    BOSS_SUMMON,
    BOSS_SINKING,       /* down into her dizzy spell */
    BOSS_DIZZY,
    BOSS_HURT,          /* just struck */
    BOSS_RISE,          /* up again, cackling: the next round */
    BOSS_GLARE,         /* beaten and furious (the chamber) */
    BOSS_FALL,          /* beaten: down she comes (the cemetery) */
    BOSS_FALLEN,
    BOSS_FLEE,
    BOSS_GONE
} BossMove;

enum {
    BOSS_EVENT_ENTER = 1,
    BOSS_EVENT_LAUGH = 2,
    BOSS_EVENT_CAST = 4,
    BOSS_EVENT_HEX = 8,             /* a hex leaves her wand */
    BOSS_EVENT_HEX_BURST = 16,      /* one has ended */
    BOSS_EVENT_SWOOP = 32,
    BOSS_EVENT_SHAKE = 64,
    BOSS_EVENT_SKULL_FALL = 128,
    BOSS_EVENT_SKULL_BREAK = 256,
    BOSS_EVENT_SUMMON = 512,
    BOSS_EVENT_DIZZY = 1024,
    BOSS_EVENT_HIT = 2048,
    BOSS_EVENT_SHIELD = 4096,
    BOSS_EVENT_ROUND_WON = 8192,
    BOSS_EVENT_DEFEATED = 16384,
    BOSS_EVENT_FELL = 32768,        /* she has hit the ground */
    BOSS_EVENT_FLEE = 65536,
    BOSS_EVENT_FROZEN = 131072,
    BOSS_EVENT_THAWED = 262144
};

typedef struct Hex {
    bool active;
    Vec2 pos;               /* its middle */
    Vec2 vel;
    float age;
    bool rolling;           /* down on the floor */
} Hex;

typedef struct BossSkull {
    bool active;
    float x, y;             /* its middle */
    float vy;
    float warn;             /* seconds of warning left: it has not begun to fall */
} BossSkull;

typedef struct WitchBoss {
    BossMove move;
    float ward;             /* seconds until her ward will ring again (one sound a blow) */
    float t;                /* seconds in the move */
    float clock;            /* never stops */
    Vec2 pos, from, to;
    int facing;             /* -1 or +1 */
    float left, right, floor_y;     /* the ground of the fight */
    int rounds, round;
    int step;               /* the trick of the round's list she is on */
    int volley;             /* hexes still to hurl in this cast */
    int hits;               /* blows taken in this round */
    float dizzy_left;
    bool can_summon;
    float frozen;           /* the Icy Sword, the watch (freeze.h) */
    Hex hexes[MAX_BOSS_HEXES];
    BossSkull skulls[MAX_BOSS_SKULLS];
    Rng rng;
    uint32_t events;
} WitchBoss;

/* Ready for a fight of `rounds` on the ground [left, right] x floor_y; absent until she enters. */
void witch_boss_init(WitchBoss *boss, uint32_t seed, float left, float right, float floor_y, int rounds, bool can_summon);

/* She flies in from beyond the right. */
void witch_boss_enter(WitchBoss *boss);

/* The fight starts (she is hovering). */
void witch_boss_fight(WitchBoss *boss);

/* Beaten (she is left glaring where she was, BOSS_GLARE): in the cemetery, down she falls to the ground. */
void witch_boss_fall(WitchBoss *boss);

/* Off she goes, up and away. */
void witch_boss_flee(WitchBoss *boss);

/* One tick; `him` is his body. */
void witch_boss_update(WitchBoss *boss, Rect him);

/* Is the fight on (between witch_boss_fight and her defeat)? */
bool witch_boss_fighting(const WitchBoss *boss);
bool witch_boss_defeated(const WitchBoss *boss);
bool witch_boss_present(const WitchBoss *boss);
bool witch_boss_open(const WitchBoss *boss);        /* dizzy (or reeling from a blow in her dizzy spell): her magic is down and a blow counts */
int witch_boss_hits_left(const WitchBoss *boss);    /* the blows it will still take to beat her, all rounds together */

Rect witch_boss_rect(const WitchBoss *boss);        /* her and her broom */
Rect witch_boss_swoop_rect(const WitchBoss *boss);  /* what a swoop sweeps */
Rect witch_boss_hex_rect(const Hex *hex);
Rect witch_boss_skull_rect(const BossSkull *skull);

/* A blow at `area`: 0 if it misses her, else 1 (a hit while she is dizzy, the ring of her magic otherwise). */
int witch_boss_strike(WitchBoss *boss, Rect area);

/* The Icy Sword: she is held as ice a while (and if dizzy it counts as a hit). */
int witch_boss_freeze(WitchBoss *boss, Rect area);

/* Does anything of hers catch `him` this tick? A hex bursts and a skull breaks on him. `from_x` is where it came from. */
bool witch_boss_catches(WitchBoss *boss, Rect him, float *from_x);

#endif /* BERNIE_WITCH_BOSS_H */
