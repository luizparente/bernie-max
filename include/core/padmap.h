/*
 * padmap.h - Which controller inputs drive which game buttons.
 *
 * The USB controller has a direction pad and four labelled buttons: B (jump),
 * A (attack), Select (choose in a menu) and Start (pause). It is read the same
 * way whatever USB port it sits in: the platform layer (platform/gamepad.c)
 * hands this file a plain PadReading of every controller it has open and gets
 * a Button bitmask back, so the bindings are data that needs no SDL to test.
 *
 * Start is not a held button but an event (the pause menu opens and closes
 * with it, like Esc): padmap_is_start() says which button number it is.
 * A is BUTTON_ATTACK: what it does depends on what he holds and stands on,
 * which the game knows and this file does not (player/player_attack.h).
 */
#ifndef BERNIE_PADMAP_H
#define BERNIE_PADMAP_H

#include <stdbool.h>
#include <stdint.h>

/* Button numbers as the controller reports them (measured on the pad: B 0, A 1, Select 8, Start 9). */
#define PAD_BUTTON_JUMP     0
#define PAD_BUTTON_ATTACK   1
#define PAD_BUTTON_SELECT   8
#define PAD_BUTTON_START    9

/* Hat directions: the same values as SDL_HAT_UP.. so the platform layer passes them straight through. */
#define PAD_HAT_UP      1
#define PAD_HAT_RIGHT   2
#define PAD_HAT_DOWN    4
#define PAD_HAT_LEFT    8

/* Where each of a controller's inputs is now. Pads that report their direction pad as a hat, and pads that report it as the first two axes, both work. */
typedef struct PadReading {
    int axis_x;             /* -32768 (left) .. 32767 (right) */
    int axis_y;             /* -32768 (up) .. 32767 (down) */
    uint8_t hat;            /* PAD_HAT_* bits */
    uint32_t buttons;       /* bit n set: button n is down (the first 32) */
} PadReading;

/* The Buttons (input.h) this controller holds down; BUTTON_ATTACK is A. */
uint32_t padmap_buttons(const PadReading *reading);

/* True for the number of the Start button. */
bool padmap_is_start(int button);

#endif /* BERNIE_PADMAP_H */
