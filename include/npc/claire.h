/*
 * claire.h - Claire, Bernie's little sister (the user, 2026-12-13): she joins him at the start of the Elf Workshop and goes along, helping him against what he meets.
 *
 * She looks like him but is 20% shorter (CLAIRE_STATURE), in a pink dress and red shoes, with bangs and two short pigtails (render/sprite_claire.c). She is a PLAYER, not a
 * special creature: the same `Player` body with the same physics, poses and punch, only shorter, and her buttons are an `Input` like his. Who presses them is `ClaireControl`:
 * for now the CPU (claire_think), but handing her a controller later is one switch (CLAIRE_PLAYER: game_update_claire is given her pad), nothing else changes.
 *
 * What the CPU does: it follows him at a short distance (never right on top of him), jumps a wall or a gap in its way and a ledge he has climbed, turns on and punches a
 * creature in reach, and when she is left behind, stuck, or has fallen out of the world, she hops back in beside him (CLAIRE_EVENT_REJOIN). Nothing hurts her and she cannot
 * She also runs after the coins lying near her (not far from him) and takes them for him: they go into his money, as if he had. A coin she cannot get to is given up after a few seconds.
 * She cannot be hurt or die: there are no lives, and a helper who needs rescuing every minute is a chore. No SDL.
 */
#ifndef BERNIE_CLAIRE_H
#define BERNIE_CLAIRE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/input.h"
#include "player/player.h"
#include "world/tilemap.h"

typedef enum ClaireControl {
    CLAIRE_CPU,         /* the game plays her (claire_think) */
    CLAIRE_PLAYER       /* a person plays her: game_update_claire is given her pad */
} ClaireControl;

enum {
    CLAIRE_EVENT_REJOIN = 1     /* she has just hopped back in beside him (the puff and the chime listen) */
};

typedef struct Claire {
    bool present;               /* the level has her */
    ClaireControl control;
    Player player;              /* her body: a Player 20% shorter */
    Input pad;                  /* her buttons this tick, from the CPU or from a person */
    uint32_t held;              /* what the CPU holds down this tick */
    bool following;             /* walking after him (it starts at CLAIRE_FOLLOW_START_PX and stops at CLAIRE_FOLLOW_STOP_PX) */
    float jump_hold;            /* seconds the CPU keeps the jump button down (a long jump) */
    float punch_gap;            /* seconds before the CPU may punch again */
    float stuck_timer;          /* seconds she has wanted to move and not moved */
    float away_timer;           /* seconds she has been far from him */
    bool dashing;               /* she is running in from the edge of the screen after being left behind (CLAIRE_DASH_SCALE) */
    float dash_time;            /* seconds she has been at it */
    float coin_chase;           /* seconds she has been running after the coin she sees */
    float coin_rest;            /* seconds she leaves coins alone after one she could not reach */
    Vec2 from;                  /* where her middle was when she last hopped in (for the puff where she left) */
    uint32_t events;            /* CLAIRE_EVENT_* of the last tick */
} Claire;

/* What the CPU needs to know to decide (the game fills it in). */
typedef struct ClaireSenses {
    Vec2 leader_feet;           /* bottom-middle of Bernie */
    int leader_facing;          /* -1 or +1 */
    bool leader_grounded;       /* standing on something (she only hops in beside him when he is) */
    bool leader_out;            /* he is out of the game for now (a fall): she waits */
    float view_left;            /* the screen's left and right edges in the world (view_right <= view_left: no screen is known, she hops in beside him)... */
    float view_right;           /* ...she runs in from the one she is off, if she is off the screen and there is floor to run from */
    bool cart;                  /* she is in her minecart on the Rail Run (game_cart.h): she runs right, jumping what is in the way, whatever he does... */
    int foe_dir;                /* -1 / +1: a creature is within her reach on that side; 0 = none */
    bool coin;                  /* a coin she may run after is near (claire_coin_wanted)... */
    Vec2 coin_at;               /* ...and its middle */
} ClaireSenses;

/* Puts her standing with her feet at `feet`, facing right, controlled by `control`. */
void claire_init(Claire *claire, Vec2 feet, ClaireControl control);

/* What the CPU presses this tick (sets claire->held); a person's pad is given to game_update_claire instead. */
void claire_think(Claire *claire, const TileMap *map, const ClaireSenses *senses);

/* Takes her pad for this tick: `held` is a mask of BUTTON_* (what the CPU decided, or what a person holds). */
void claire_press(Claire *claire, uint32_t held);

/*
 * Brings her back to him. Off the screen (the user, 2026-12-14: "she doesnt just appear out of nowhere next to Bernie"): she starts just beyond the edge of the screen she is off,
 * on the floor nearest his, and runs in fast (`dashing`), no puff and no chime. In sight, or with no floor out there, she hops in beside him, on the side he is not facing when there
 * is room (else on top of him), and sets CLAIRE_EVENT_REJOIN.
 */
void claire_rejoin(Claire *claire, const TileMap *map, const ClaireSenses *senses);

/* Her middle's x and the bottom of her box. */
float claire_center_x(const Claire *claire);
float claire_feet_y(const Claire *claire);

#endif /* BERNIE_CLAIRE_H */
