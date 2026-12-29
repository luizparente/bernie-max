/*
 * sdl_harness.h - Runs the real game headlessly, with a script for a player and
 * failures on demand.
 *
 * The SDL tests are linked with --wrap on the SDL calls the game makes (Makefile),
 * so that they can (1) press the keys, close the window and run the clock by
 * script, a frame at a time and as fast as the machine can go, and (2) make any
 * one SDL call, or any of the game's own start-up steps, fail, to run the
 * "could not" paths that a healthy machine never takes. They run on SDL's dummy
 * video and audio drivers (SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy), so no
 * display or sound card is needed.
 */
#ifndef BERNIE_TEST_SDL_HARNESS_H
#define BERNIE_TEST_SDL_HARNESS_H

#include <SDL.h>

#include "world/carry.h"

/* ---- Failures ------------------------------------------------------------------------- */

typedef enum Fault {
    FAULT_SDL_INIT,
    FAULT_SDL_INIT_SUBSYSTEM,
    FAULT_CREATE_WINDOW,
    FAULT_CREATE_RENDERER,
    FAULT_RENDERER_INFO,
    FAULT_SURFACE,
    FAULT_TEXTURE_FROM_SURFACE,
    FAULT_CREATE_TEXTURE,
    FAULT_UPDATE_TEXTURE,
    FAULT_SDL_CALLOC,
    FAULT_MALLOC,
    FAULT_CALLOC,
    FAULT_OPEN_AUDIO,
    FAULT_CREATE_THREAD,
    FAULT_BASE_PATH,
    FAULT_MENU_INIT,
    FAULT_MENU_ART,
    FAULT_WORLDMAP_ART,
    FAULT_WORLDMAP_INIT,
    FAULT_GAME_INIT,
    FAULT_GAME_INIT_STAGE,
    FAULT_GAME_INIT_ROOM,
    FAULT_SPRITES_CREATE,
    FAULT_AUDIO_INIT,
    FAULT_SAVE_STORE,
    FAULT_WORLD_GET,
    FAULT_STAGE_AT,
    FAULT_MINI_PAINT,
    FAULT_COUNT
} Fault;

/* Forgets every arming and every count. */
void fault_reset(void);

/* Makes the nth call (0: the next) of `fault`'s function, from now on, fail, once. */
void fault_arm(Fault fault, long nth);

/* Makes every call of it fail, from the nth on. */
void fault_arm_always(Fault fault, long nth);

/* How many calls of that function have been made since fault_reset(). */
long fault_calls(Fault fault);

/* Whether an armed failure has happened since it was armed. */
int fault_fired(Fault fault);

/* ---- The player ----------------------------------------------------------------------- */

typedef enum StepKind {
    STEP_KEY_DOWN,      /* arg: an SDL_Scancode, held until STEP_KEY_UP */
    STEP_KEY_UP,
    STEP_TAP,           /* arg: a scancode, down for two frames */
    STEP_ESCAPE,        /* Esc pressed (an event, as the platform sees it) */
    STEP_F1,
    STEP_QUIT,          /* the window is closed */
    STEP_KEY_EVENT,     /* arg: a scancode: a key pressed (an event) that the game has no use for */
    STEP_STALL,         /* the game is held up for a second (a window drag, a breakpoint) */
    STEP_TELEPORT,      /* Bernie is put at the goal pole of the level he is in */
    STEP_GIVE_MONEY,    /* arg: dollars he finds in the level he is in */
    STEP_GIVE_CANE,     /* a worn cane (3 hits left) is put in his hand */
    STEP_GIVE_BOOMERANG,/* the golden boomerang is put in his hand, in the air */
    STEP_ENTER_ROOM,    /* arg: a HouseRoom: he is taken into that room of the house (the fade is skipped), at its left */
    STEP_PLACE,         /* arg: x: his feet are put on the floor of the room he is in, at that x */
    STEP_PAD_PLUG,      /* arg: how many buttons: a USB controller (4 axes, 1 hat) is plugged in, in whatever port */
    STEP_PAD_UNPLUG,    /* the controller plugged in last is unplugged */
    STEP_PAD_DOWN,      /* arg: a button number on the controller plugged in last, held until STEP_PAD_UP */
    STEP_PAD_UP,
    STEP_PAD_TAP,       /* arg: a button number: down for two frames */
    STEP_PAD_AXIS,      /* arg: axis * 4 + 0 (full negative), 1 (centre) or 2 (full positive) */
    STEP_PAD_HAT        /* arg: PAD_HAT_* bits held on its hat (0: centred) */
} StepKind;

typedef struct Step {
    int frame;          /* presented frames since the script began */
    StepKind kind;
    int arg;
} Step;

/*
 * Installs a script (steps in order of frame) and starts counting frames at 0.
 * Every frame the game presents is one 60th of a second of its clock. After
 * `limit` frames the window is closed whatever the script says, so that a script
 * that goes astray ends (script_overran() says it did).
 */
void script_set(const Step *steps, int count, int limit);
int script_frame(void);
int script_overran(void);

/*
 * What main.c gave Bernie, one entry per time it did (game.c's next-level included), since
 * script_set(): the money, cane and boomerang he started the level with.
 */
int carry_log_count(void);
Carry carry_log_at(int index);

/*
 * What the game has been given since script_set(): every button (core/input.h) that was ever held in a
 * tick the game ran, and how many ticks it ran (it stands still while the pause menu is open).
 */
unsigned script_buttons_seen(void);
long script_game_ticks(void);

/* Where Bernie's left edge was after the last tick the game ran. */
float script_player_x(void);

/* How many controllers the game has open now. */
int script_pads_open(void);

/* A real wait (the game's own SDL_Delay is a no-op here): for the audio thread to run. */
void real_delay(unsigned ms);

/* True: the next audio_init gives no sound card (the game plays in silence, quickly). */
void silence_audio(int on);

/* The save file the game keeps beside the executable (removed by remove_save_file()). */
const char *save_file_path(void);
void remove_save_file(void);

/* Runs the whole game, as `main` does, with this command line. */
int app_main(int argc, char **argv);

#endif /* BERNIE_TEST_SDL_HARNESS_H */
