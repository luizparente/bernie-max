/*
 * gamepad.h - USB controllers, found and read with no setup.
 *
 * Every controller that appears is opened and read, whichever USB port it is in,
 * whenever it is plugged in (before the game starts or in the middle of it), and
 * forgotten when it is unplugged. Nothing about a port, a device path or a
 * controller number is kept: SDL reports each arrival as an event, and this file
 * listens. What each input means is core/padmap.h's business, not this file's.
 */
#ifndef BERNIE_GAMEPAD_H
#define BERNIE_GAMEPAD_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

/* Starts listening for controllers (their arrival is reported as events). A machine with no joystick support just has none. */
void gamepad_init(void);

/* Lets go of every controller. */
void gamepad_shutdown(void);

/*
 * Looks at one SDL event: a controller arriving is opened, one leaving is closed.
 * Returns true when it was the Start button going down (the pause toggle).
 */
bool gamepad_event(const SDL_Event *event);

/* The Buttons (core/input.h) that every open controller holds down, together. */
uint32_t gamepad_read(void);

/* How many controllers are open (for the tests). */
int gamepad_count(void);

#endif /* BERNIE_GAMEPAD_H */
