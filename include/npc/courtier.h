/*
 * courtier.h - The Frost Courtiers of the Snow Queen's Halls: a tall ice figure in a porcelain mask, a powdered wig of icicles, a frosted tailcoat over a gown, white gloves and a glittering cravat.
 *
 * It glides the mirror floor about the place it began (COURTIER_PATROL_PX), turning at ledges and walls, and stops for a small stiff bow every COURTIER_BOW_EVERY_PX. When he is within
 * COURTIER_SIGHT_PX along its floor it turns to him and pauses with a raised arm for COURTIER_RAISE_TIME (the warning), then spins in a fast pirouette that slides a short way (it never leaves its floor).
 * Touching it shoves him like a penguin. A blow flings it (fling.h); the Icy Sword freezes it. At the end of the stage the courtiers bow and stay bowed. No SDL.
 */
#ifndef BERNIE_COURTIER_H
#define BERNIE_COURTIER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum CourtierState {
    COURTIER_GLIDING,
    COURTIER_BOWING,
    COURTIER_RAISING,       /* the arm goes up: the telegraph */
    COURTIER_PIROUETTE,     /* the spinning slide */
    COURTIER_HURT,          /* the blow just landed */
    COURTIER_FLUNG
} CourtierState;

enum {
    COURTIER_EVENT_GLIDE = 1,       /* one glide step */
    COURTIER_EVENT_BOW = 2,
    COURTIER_EVENT_RAISE = 4,
    COURTIER_EVENT_SPIN = 8,
    COURTIER_EVENT_STRUCK = 16,
    COURTIER_EVENT_FROZEN = 32,
    COURTIER_EVENT_THAWED = 64
};

/* The drawings, in the order of render/courtier_art.c. */
enum {
    COURTIER_FRAME_GLIDE = 0, COURTIER_GLIDE_FRAMES = 6,
    COURTIER_FRAME_BOW = 6, COURTIER_BOW_FRAMES = 3,
    COURTIER_FRAME_RAISE = 9, COURTIER_RAISE_FRAMES = 3,
    COURTIER_FRAME_SPIN = 12, COURTIER_SPIN_FRAMES = 5,
    COURTIER_FRAME_HIT = 17, COURTIER_HIT_FRAMES = 2,
    COURTIER_FRAME_COUNT = 19
};

typedef struct Courtier {
    bool active;
    CourtierState state;
    Body body;
    int facing;             /* -1 or +1 */
    int variant;            /* its coat: 0 .. COURTIER_VARIANT_COUNT - 1, rolled when it is made */
    float walk_distance;    /* px glided: the stride's phase */
    float timer;            /* seconds in the state, or flown (flung) */
    float frozen;           /* seconds of ice left (freeze.h) */
    float home_x;
    float next_bow;         /* the walk_distance of its next bow */
    float next_step;        /* ...and of its next glide sound */
    float rest;             /* seconds before it may raise its arm again */
    bool curtain;           /* the stage is won: it bows and stays bowed */
    uint8_t events;
} Courtier;

typedef struct CourtierField {
    FlingScreen screen;
    Courtier items[MAX_COURTIERS];
} CourtierField;

void courtiers_clear(CourtierField *field);

/* Puts one with its feet at `feet`; its coat is rolled from `seed`. False when the field is full. */
bool courtiers_add(CourtierField *field, Vec2 feet, Facing facing, uint32_t seed);

/* Courtiers along the floor from `first_col` to `last_col`, COURTIER_GAP_MIN_COLS..MAX apart (times `gap_percent`/100), on flat firm floor; from `seed`'s own stream; added to those already there. How many. */
int courtiers_place(CourtierField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent);

/* One tick. `him` is his box. */
void courtiers_update(CourtierField *field, const TileMap *map, Rect him);

Rect courtier_rect(const Courtier *courtier);

/* A blow on every courtier overlapping `area` flings it toward `dir`. How many. */
int courtiers_strike(CourtierField *field, Rect area, int dir);
int courtiers_freeze(CourtierField *field, Rect area);

/* The first unfrozen courtier (not flung, not bowing out) touching `body`, or -1. */
int courtiers_touching(const CourtierField *field, Rect body);
int courtiers_count(const CourtierField *field);

/* The end of the stage: every courtier still on its feet bows, and stays bowed. */
void courtiers_curtain(CourtierField *field);

/* Which drawing it wears now (COURTIER_FRAME_*). */
int courtier_frame(const Courtier *courtier);

#endif /* BERNIE_COURTIER_H */
