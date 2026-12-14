/*
 * input.h - Platform-independent controller state.
 *
 * The platform layer samples the physical devices into a bitmask of held
 * buttons once per simulation tick; input_update() derives the edges.
 */
#ifndef BERNIE_INPUT_H
#define BERNIE_INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum Button {
    BUTTON_LEFT  = 1u << 0,
    BUTTON_RIGHT = 1u << 1,
    BUTTON_DOWN  = 1u << 2,
    BUTTON_JUMP  = 1u << 3,
    BUTTON_PUNCH = 1u << 4,
    BUTTON_SNOW  = 1u << 5,     /* hold: scoop up snow and throw it, repeatedly */
    BUTTON_UP    = 1u << 6,     /* climbs a ladder (the same keys also jump) */
    BUTTON_CONFIRM = 1u << 7,   /* Enter: chooses in the menu (jump and punch do too); the game ignores it */
    BUTTON_FIRE  = 1u << 8,     /* Shift, Ctrl, Alt (also snow / punch): with the Fire Lantern in his hand, casts a fireball, and Ctrl/Alt then do not punch */
    BUTTON_ATTACK = 1u << 9     /* a controller's one attack button (core/padmap.h): never seen by the game, player/player_attack.h turns it into
                                 * the item's button, snow or a punch, so the controller needs only two action buttons */
} Button;

typedef struct Input {
    uint32_t held;      /* buttons down this tick */
    uint32_t pressed;   /* went down this tick */
    uint32_t released;  /* went up this tick */
} Input;

/* Advances one tick given the buttons currently held. */
void input_update(Input *input, uint32_t held_now);

bool input_is_held(const Input *input, Button button);
bool input_was_pressed(const Input *input, Button button);
bool input_was_released(const Input *input, Button button);

/* Horizontal axis: -1 (left), 0 (none or both) or +1 (right). */
int input_axis_x(const Input *input);

#endif /* BERNIE_INPUT_H */
