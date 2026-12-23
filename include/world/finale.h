/*
 * finale.h - All that the game's ending adds to a game (Game.finale): the two last stages, the Secret Catacombs and the Cold Cemetery (the user, 2026-12-22; docs/stages/finale.md).
 * Empty (FINALE_NONE) in every other stage.
 *
 * The whole ending is one line of phases, walked through in order; `t` counts the seconds in the one that is on:
 *   catacombs: WALK -> FOUND (he sees Santa) -> STORY (the talk) -> CAGE (strike it) -> ARRIVE (she flies in) -> THREAT -> FIGHT -> BEATEN -> WARNING -> LEAVE ->
 *              FREE (strike the cage again) -> BREAK -> THANKS -> RUNS (he goes for his elves) -> PASSAGE (it opens; walk in) -> ENTER (stage won);
 *   cemetery:  WALK -> ARRIVE -> THREAT -> FIGHT -> COLLAPSE -> CONCEDE -> DEPART -> SLEIGH_IN -> PRAISE -> BOARD -> AWAY ->
 *              GIFT_TALK -> RIDE (the presents) -> FLY_OFF -> THE_END -> FADE -> DEDICATION -> DONE.
 * From GIFT_TALK on the screen is a scene of its own (finale_scene): the sleigh ride, then the last words.
 *
 * The rules are world/game_finale.h and the files it names; the talk's words world/finale_script.h; the levels world/level_catacombs.h and level_cemetery.h. No SDL.
 */
#ifndef BERNIE_FINALE_H
#define BERNIE_FINALE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "npc/crow.h"
#include "npc/ghost.h"
#include "npc/wanderer.h"
#include "npc/witch_boss.h"
#include "npc/zombie.h"
#include "world/santa_act.h"

#define MAX_FINALE_PROPS 128
#define MAX_GIFT_LANDINGS 8

typedef enum FinaleKind {
    FINALE_NONE,
    FINALE_CATACOMBS,
    FINALE_CEMETERY
} FinaleKind;

typedef enum FinalePhase {
    FIN_WALK,
    FIN_FOUND,
    FIN_STORY,
    FIN_CAGE,
    FIN_ARRIVE,
    FIN_THREAT,
    FIN_FIGHT,
    FIN_BEATEN,
    FIN_WARNING,
    FIN_LEAVE,
    FIN_FREE,
    FIN_BREAK,
    FIN_THANKS,
    FIN_RUNS,
    FIN_PASSAGE,
    FIN_ENTER,
    FIN_COLLAPSE,
    FIN_CONCEDE,
    FIN_DEPART,         /* she is off for good */
    FIN_SLEIGH_IN,
    FIN_PRAISE,
    FIN_BOARD,
    FIN_AWAY,
    FIN_GIFT_TALK,
    FIN_RIDE,
    FIN_FLY_OFF,
    FIN_THE_END,
    FIN_FADE,
    FIN_DEDICATION,
    FIN_DONE
} FinalePhase;

/* What the screen is: the level, the sleigh ride, or the last words. */
typedef enum FinaleScene {
    SCENE_LEVEL,
    SCENE_SLEIGH,
    SCENE_END
} FinaleScene;

typedef enum FinalePropKind {
    FPROP_TORCH,        /* on the wall, lights the dark */
    FPROP_SKULL,        /* lying on the floor */
    FPROP_TOMB,         /* `look`: a TombKind (render/draw_tombs.h) */
    FPROP_MAUSOLEUM,
    FPROP_TREE,
    FPROP_RAILING       /* `w` px long */
} FinalePropKind;

typedef struct FinaleProp {
    uint8_t kind;
    uint8_t look;
    float x, y;         /* the middle of its foot */
    int w;
} FinaleProp;

typedef struct Gift {
    bool active;
    Vec2 pos, vel;      /* on the screen */
    float spin, turning;
    int look;
} Gift;

enum {
    FINEV_CAGE_HIT = 1,
    FINEV_CAGE_BREAK = 2,
    FINEV_SANTA = 4,            /* his voice: found, freed, arrived */
    FINEV_SANTA_RUNS = 8,
    FINEV_PASSAGE = 16,
    FINEV_ENTER = 32,
    FINEV_CAUGHT = 64,          /* she has caught him: a hex, a skull or her broom */
    FINEV_THROW = 256,          /* a present leaves a hand */
    FINEV_LAND = 512,           /* one has landed (landing[]) */
    FINEV_SLEIGH = 1024,        /* the sleigh comes in */
    FINEV_TAKE_OFF = 2048,
    FINEV_THE_END = 4096,
    FINEV_DEDICATION = 8192,
    FINEV_WARNING_HOP = 16384
};

typedef struct Finale {
    FinaleKind kind;
    FinalePhase phase;
    float t;                    /* seconds in the phase */
    float clock;

    int chamber_col;            /* the ground of the fight: its first column... */
    float left, right, floor_y; /* ...and its world edges */
    bool locked;                /* he is in it: the screen does not go back */
    float camera_floor;

    WitchBoss witch;

    float santa_x;
    int santa_dir;
    SantaAct santa_act;
    float santa_t;
    bool santa_gone;
    float cage_x, cage_broken, cage_shake;
    float passage_x, passage_open;

    ZombieField zombies;
    GhostField ghosts;
    CrowField crows;
    WandererField skeletons;
    Rng rng;                    /* where the dead come up */
    int stretch_reached;        /* the furthest stretch of ground he has walked */

    FinaleProp props[MAX_FINALE_PROPS];
    int prop_count;

    Vec2 sleigh;                /* world px while it comes for them, screen px on the ride */
    Vec2 board_from, board_from_claire;

    Gift gifts[MAX_GIFTS];
    int gift_next, thrown;
    float throw_bernie, throw_claire;       /* seconds into a throw, or less than 0 when idle */
    float claire_next;
    bool talk_opened;           /* the ride's talk has begun */
    float scroll;               /* the sky going by */
    Vec2 landing[MAX_GIFT_LANDINGS];
    int landing_count;

    uint32_t events;            /* FINEV_* of the last tick */
} Finale;

/* Adds a prop (a full list drops it). */
void finale_add_prop(Finale *finale, FinalePropKind kind, int look, float x, float y, int w);

/* Which screen it is. */
FinaleScene finale_scene(const Finale *finale);

/* Sets the phase and starts its clock. */
void finale_go(Finale *finale, FinalePhase phase);

#endif /* BERNIE_FINALE_H */
