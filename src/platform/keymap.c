#include "platform/keymap.h"

#include <stdbool.h>
#include <stddef.h>

#include "core/input.h"

#define MAX_KEYS_PER_BUTTON 8   /* unused slots are SDL_SCANCODE_UNKNOWN (0) */

typedef struct Binding {
    Button button;
    SDL_Scancode keys[MAX_KEYS_PER_BUTTON];
} Binding;

/* Any key listed for a button presses it. */
static const Binding k_bindings[] = {
    { BUTTON_LEFT,  { SDL_SCANCODE_LEFT, SDL_SCANCODE_A } },
    { BUTTON_RIGHT, { SDL_SCANCODE_RIGHT, SDL_SCANCODE_D } },
    { BUTTON_UP,    { SDL_SCANCODE_UP, SDL_SCANCODE_W } },
    { BUTTON_DOWN,  { SDL_SCANCODE_DOWN, SDL_SCANCODE_S } },
    { BUTTON_JUMP,  { SDL_SCANCODE_Z, SDL_SCANCODE_SPACE, SDL_SCANCODE_UP,
                      SDL_SCANCODE_W } },
    { BUTTON_PUNCH, { SDL_SCANCODE_X, SDL_SCANCODE_J,
                      SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL,
                      SDL_SCANCODE_LALT, SDL_SCANCODE_RALT } },
    { BUTTON_SNOW,  { SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT } },
    { BUTTON_FIRE,  { SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL,
                      SDL_SCANCODE_LALT, SDL_SCANCODE_RALT } },
    { BUTTON_CONFIRM, { SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER } },
};

static bool any_key_down(const uint8_t *keys, const Binding *binding)
{
    for (int i = 0; i < MAX_KEYS_PER_BUTTON; i++) {
        const SDL_Scancode code = binding->keys[i];
        if (code != SDL_SCANCODE_UNKNOWN && keys[code] != 0) {
            return true;
        }
    }
    return false;
}

uint32_t keymap_buttons(const uint8_t *keys)
{
    uint32_t held = 0;

    for (size_t i = 0; i < sizeof k_bindings / sizeof k_bindings[0]; i++) {
        if (any_key_down(keys, &k_bindings[i])) {
            held |= (uint32_t)k_bindings[i].button;
        }
    }
    return held;
}
