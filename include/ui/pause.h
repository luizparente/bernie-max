/*
 * pause.h - The in-game pause menu: Esc stops the game and offers CONTINUE, OPTIONS
 * (the start menu's own, options.h) or MAIN MENU (and, when the game has a world map,
 * MAP after CONTINUE: leave this stage and choose another). It is just a choice and a counter; the game is simply not advanced while
 * it is open (main.c), and render_menu.c draws it over the frozen frame. Sounds
 * and keys are the start menu's (menu.h). No SDL.
 */
#ifndef BERNIE_PAUSE_H
#define BERNIE_PAUSE_H

#include "core/input.h"
#include "ui/options.h"

typedef enum PauseItem {
    PAUSE_ITEM_CONTINUE,
    PAUSE_ITEM_MAIN_MENU,
    PAUSE_ITEM_MAP,             /* only on the list when the game has a map */
    PAUSE_ITEM_OPTIONS,
    PAUSE_ITEM_COUNT
} PauseItem;

typedef enum PauseOutcome {
    PAUSE_OUTCOME_NONE,         /* still open */
    PAUSE_OUTCOME_CONTINUE,
    PAUSE_OUTCOME_MAIN_MENU,
    PAUSE_OUTCOME_MAP           /* leave the stage for the world map */
} PauseOutcome;

typedef struct Pause {
    PauseItem items[PAUSE_ITEM_COUNT];  /* what is offered, top to bottom */
    int count;
    int selected;               /* a PauseItem (one of `items`) */
    int ticks;                  /* since it opened */
    PauseOutcome outcome;
    OptionsMenu options;        /* open over the list unless its screen is OPTIONS_CLOSED; set `options.outfit` to what he wears after opening */
    unsigned events;            /* MENU_EVENT_* of the last update */
} Pause;

/* Opens it, on CONTINUE: CONTINUE, OPTIONS and MAIN MENU. */
void pause_open(Pause *pause);

/* ...with MAP under CONTINUE, for a game that was started from the map. */
void pause_open_with_map(Pause *pause);

/*
 * One tick while open. Up and down move the choice (wrapping); Enter, jump and
 * punch choose; `escape` (Esc went down) is CONTINUE at once, or goes back a page
 * while the options are open.
 */
void pause_update(Pause *pause, const Input *input, bool escape);

const char *pause_label(int item);

#endif /* BERNIE_PAUSE_H */
