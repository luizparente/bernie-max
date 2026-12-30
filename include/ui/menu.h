/*
 * menu.h - The start menu: a little world of its own, built from the game's own
 * parts, with a text overlay (drawn by render_menu.c) on top.
 *
 * The world is a real Game (game.h), so everything in it is the game's own art
 * and behaviour: the backdrop, the brick tiles, a friendly snowman, trees, a
 * candy cane, presents, and Bernie himself, jumping, landing and scarf-flapping
 * as he does in play. The menu entries are a staircase of four brick slabs
 * climbing to the right, each carrying its label; Bernie stands on the chosen
 * one and hops between them by himself as the choice changes (an autopilot
 * that presses his buttons: nothing is faked).
 *
 *                 +---------+   START GAME
 *            +---------+          OPTIONS
 *       +---------+               HOW TO PLAY
 *   +---------+                   QUIT        (not to scale: the first is the highest)
 *
 * Choosing START GAME makes Bernie cheer (a jump), the screen fades, and the
 * outcome becomes MENU_OUTCOME_START; QUIT fades to MENU_OUTCOME_QUIT. HOW TO
 * PLAY opens a page of the controls over the scene, and OPTIONS the options menu
 * (options.h), which the pause menu opens too. No SDL.
 */
#ifndef BERNIE_MENU_H
#define BERNIE_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "world/game.h"
#include "core/geometry.h"
#include "core/input.h"
#include "ui/options.h"

typedef enum MenuItem {
    MENU_ITEM_START,
    MENU_ITEM_OPTIONS,
    MENU_ITEM_HOW_TO_PLAY,
    MENU_ITEM_QUIT,
    MENU_ITEM_COUNT
} MenuItem;

typedef enum MenuScreen {
    MENU_SCREEN_MAIN,
    MENU_SCREEN_HOW_TO_PLAY,
    MENU_SCREEN_OPTIONS         /* `options` is open */
} MenuScreen;

typedef enum MenuOutcome {
    MENU_OUTCOME_NONE,      /* still choosing */
    MENU_OUTCOME_START,
    MENU_OUTCOME_QUIT
} MenuOutcome;

/* What happened in the last update (bits of Menu.events), for the sounds. */
enum {
    MENU_EVENT_MOVE = 1,    /* the choice moved to another entry */
    MENU_EVENT_CHOOSE = 2,  /* an entry was chosen */
    MENU_EVENT_BACK = 4,    /* a page was closed */
    MENU_EVENT_REFUSE = 8   /* what was chosen cannot be had yet */
};

enum {
    MENU_SLAB_COLS = 6,         /* each slab is this many bricks wide */
    MENU_STEP_COLS = 3,         /* ...and the next one is this far to the left */
    MENU_FIRST_SLAB_ROW = 7,    /* the tile row of the top slab, clear of the title; the others are */
    MENU_SLAB_ROW_STEP = 2,     /* ...this many rows lower each: the last is set into the ground */
    MENU_LEAVE_TICKS = 54,      /* from choosing START or QUIT to the outcome */
    MENU_FADE_TICKS = 24,       /* ...the last of them, fading to black */
    MENU_HELP_LINES = 8,        /* rows of the controls page */
    MENU_NODE_GROUND = MENU_ITEM_COUNT  /* where he is when on the ground below */
};

typedef struct Menu {
    Game world;
    int view_w;
    float camera_x;             /* the view is fixed: the world does not scroll */
    int first_col;              /* the tile column of the lowest slab's left end */
    int selected;               /* a MenuItem */
    MenuScreen screen;
    OptionsMenu options;        /* set `options.outfit` to what he wears after menu_init() */
    int ticks;                  /* since the menu opened */
    int page_ticks;             /* since the controls page opened */
    int leaving_ticks;          /* since START or QUIT was chosen (0: not yet) */
    MenuOutcome leaving;        /* what it is leaving for */
    MenuOutcome outcome;        /* what it ended in: NONE until the fade is over */
    unsigned events;            /* MENU_EVENT_* of the last update */

    /* The autopilot: what Bernie's buttons did, and where he is heading. */
    Input bot;
    int node;                   /* the slab (or the ground) he last stood on */
    int hop_to;                 /* the one he is in the air toward, or -1 */
    bool cheer;                 /* jumping for joy where he stands */
} Menu;

/* Builds the menu for a screen `view_w` pixels wide. False on failure (nothing owned). */
bool menu_init(Menu *menu, int view_w, uint32_t seed);
void menu_free(Menu *menu);

/*
 * Advances the menu one tick. Up and down move the choice (wrapping); Enter,
 * jump and punch choose; `escape` (Esc went down) closes the controls page, goes
 * back a page in the options, or quits from the main page. Nothing is heard once START or QUIT is chosen.
 */
void menu_update(Menu *menu, const Input *input, bool escape);

/* The slab of `item` in world pixels (its top face is where Bernie stands). */
Rect menu_slab(const Menu *menu, int item);

/* Where Bernie waits (his feet) on a slab, or on the ground for MENU_NODE_GROUND. */
Vec2 menu_stand(const Menu *menu, int node);

/*
 * The sounds of the last update, besides the jumps and landings of Bernie's
 * hops (sfx.h hears those from the world): a bleep for each move of the choice,
 * the "got it" chime for choosing and a lower bleep for going back. Writes at
 * most `capacity` of them to `out` and returns how many.
 */
struct SoundEvent;
int menu_sounds(const Menu *menu, struct SoundEvent *out, int capacity);

/* The same sounds for any menu's events (MENU_EVENT_* bits): see menu_sounds(). */
int menu_event_sounds(unsigned events, struct SoundEvent *out, int capacity);

/* True when this tick's presses choose the entry: Enter, punch, or jump (but not
 * Up or W, which also jump and only move the choice). */
bool menu_input_chooses(const Input *input);

const char *menu_label(int item);
/* Row `line` of the controls page: the keys and what they do. */
void menu_help_line(int line, const char **keys, const char **action);

/* 0 (clear) .. 1 (black): the fade as the menu is left. */
float menu_fade(const Menu *menu);

#endif /* BERNIE_MENU_H */
