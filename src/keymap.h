/*
 * keymap.h - Which keyboard keys drive which game buttons.
 *
 * Kept apart from the SDL event code so the bindings are plain data that can
 * be unit-tested: it needs only SDL's scancode constants (a header), never the
 * library itself.
 */
#ifndef BERNIE_KEYMAP_H
#define BERNIE_KEYMAP_H

#include <SDL_scancode.h>
#include <stdint.h>

/*
 * Turns a keyboard snapshot into a bitmask of held Buttons (see input.h).
 * `keys` is indexed by SDL_Scancode and must hold SDL_NUM_SCANCODES entries,
 * as returned by SDL_GetKeyboardState().
 */
uint32_t keymap_buttons(const uint8_t *keys);

#endif /* BERNIE_KEYMAP_H */
