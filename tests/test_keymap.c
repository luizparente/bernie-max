#include <string.h>

#include "input.h"
#include "keymap.h"
#include "test.h"

/* A keyboard with exactly the listed scancodes held down. */
static uint32_t buttons_with(const SDL_Scancode *down, int count)
{
    uint8_t keys[SDL_NUM_SCANCODES];
    memset(keys, 0, sizeof keys);
    for (int i = 0; i < count; i++) {
        keys[down[i]] = 1;
    }
    return keymap_buttons(keys);
}

static uint32_t buttons_for(SDL_Scancode key)
{
    return buttons_with(&key, 1);
}

static void test_nothing_pressed(void)
{
    CHECK(buttons_with(NULL, 0) == 0u);
}

/* Ctrl, Alt and Shift, on either side of the keyboard, all punch. */
static void test_modifiers_punch(void)
{
    static const SDL_Scancode k_punch_keys[] = {
        SDL_SCANCODE_X, SDL_SCANCODE_J,
        SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL,
        SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT,
        SDL_SCANCODE_LALT, SDL_SCANCODE_RALT,
    };
    for (size_t i = 0; i < sizeof k_punch_keys / sizeof k_punch_keys[0]; i++) {
        CHECK(buttons_for(k_punch_keys[i]) == (uint32_t)BUTTON_PUNCH);
    }
}

/* Holding several punch keys is still just one punch button. */
static void test_several_punch_keys_are_one_button(void)
{
    const SDL_Scancode both[] = { SDL_SCANCODE_LCTRL, SDL_SCANCODE_LSHIFT,
                                  SDL_SCANCODE_RALT };
    CHECK(buttons_with(both, 3) == (uint32_t)BUTTON_PUNCH);
}

/* A modifier held while moving or jumping must not disturb those buttons. */
static void test_modifiers_combine_with_other_buttons(void)
{
    const SDL_Scancode run_jump_punch[] = {
        SDL_SCANCODE_RIGHT, SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT };
    CHECK(buttons_with(run_jump_punch, 3) ==
          (uint32_t)(BUTTON_RIGHT | BUTTON_JUMP | BUTTON_PUNCH));
}

static void test_other_bindings_unchanged(void)
{
    CHECK(buttons_for(SDL_SCANCODE_LEFT) == (uint32_t)BUTTON_LEFT);
    CHECK(buttons_for(SDL_SCANCODE_A) == (uint32_t)BUTTON_LEFT);
    CHECK(buttons_for(SDL_SCANCODE_RIGHT) == (uint32_t)BUTTON_RIGHT);
    CHECK(buttons_for(SDL_SCANCODE_D) == (uint32_t)BUTTON_RIGHT);
    CHECK(buttons_for(SDL_SCANCODE_DOWN) == (uint32_t)BUTTON_DOWN);
    CHECK(buttons_for(SDL_SCANCODE_S) == (uint32_t)BUTTON_DOWN);
    CHECK(buttons_for(SDL_SCANCODE_Z) == (uint32_t)BUTTON_JUMP);
    CHECK(buttons_for(SDL_SCANCODE_SPACE) == (uint32_t)BUTTON_JUMP);
    CHECK(buttons_for(SDL_SCANCODE_UP) == (uint32_t)BUTTON_JUMP);
    CHECK(buttons_for(SDL_SCANCODE_W) == (uint32_t)BUTTON_JUMP);
    CHECK(buttons_for(SDL_SCANCODE_C) == (uint32_t)BUTTON_THROW);
    CHECK(buttons_for(SDL_SCANCODE_K) == (uint32_t)BUTTON_THROW);
}

/* Keys with no binding do nothing (including the F-key toggles). */
static void test_unbound_keys_do_nothing(void)
{
    CHECK(buttons_for(SDL_SCANCODE_Q) == 0u);
    CHECK(buttons_for(SDL_SCANCODE_F1) == 0u);
    CHECK(buttons_for(SDL_SCANCODE_ESCAPE) == 0u);
    CHECK(buttons_for(SDL_SCANCODE_LGUI) == 0u);
}

void test_keymap(void)
{
    test_nothing_pressed();
    test_modifiers_punch();
    test_several_punch_keys_are_one_button();
    test_modifiers_combine_with_other_buttons();
    test_other_bindings_unchanged();
    test_unbound_keys_do_nothing();
}
