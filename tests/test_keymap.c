#include <string.h>

#include "core/input.h"
#include "platform/keymap.h"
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

/* Ctrl and Alt, on either side of the keyboard, punch. */
static void test_modifiers_punch(void)
{
    static const SDL_Scancode k_punch_keys[] = {
        SDL_SCANCODE_X, SDL_SCANCODE_J,
        SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL,
        SDL_SCANCODE_LALT, SDL_SCANCODE_RALT,
    };
    for (size_t i = 0; i < sizeof k_punch_keys / sizeof k_punch_keys[0]; i++) {
        const bool fires = i >= 2;                  /* X and J only punch; Ctrl and Alt also cast with the lantern */
        CHECK(buttons_for(k_punch_keys[i]) == (uint32_t)(fires ? BUTTON_PUNCH | BUTTON_FIRE : BUTTON_PUNCH));
    }
}

/* Enter, either one, is the menu's confirm button and nothing in the game. */
static void test_enter_confirms(void)
{
    CHECK(buttons_for(SDL_SCANCODE_RETURN) == (uint32_t)BUTTON_CONFIRM);
    CHECK(buttons_for(SDL_SCANCODE_KP_ENTER) == (uint32_t)BUTTON_CONFIRM);
}

/* Holding several punch keys is still just one punch button. */
static void test_several_punch_keys_are_one_button(void)
{
    const SDL_Scancode both[] = { SDL_SCANCODE_LCTRL, SDL_SCANCODE_X,
                                  SDL_SCANCODE_RALT };
    CHECK(buttons_with(both, 3) == (uint32_t)(BUTTON_PUNCH | BUTTON_FIRE));
}

/* Shift, either one, is the hold-to-scoop-snow button and does not punch. */
static void test_shift_is_the_snow_button(void)
{
    CHECK(buttons_for(SDL_SCANCODE_LSHIFT) == (uint32_t)(BUTTON_SNOW | BUTTON_FIRE));
    CHECK(buttons_for(SDL_SCANCODE_RSHIFT) == (uint32_t)(BUTTON_SNOW | BUTTON_FIRE));
    const SDL_Scancode punch_and_snow[] = { SDL_SCANCODE_LSHIFT,
                                            SDL_SCANCODE_LCTRL };
    CHECK(buttons_with(punch_and_snow, 2) ==
          (uint32_t)(BUTTON_SNOW | BUTTON_PUNCH | BUTTON_FIRE));
}

/* A modifier held while moving or jumping must not disturb those buttons. */
static void test_modifiers_combine_with_other_buttons(void)
{
    const SDL_Scancode run_jump_punch[] = {
        SDL_SCANCODE_RIGHT, SDL_SCANCODE_SPACE, SDL_SCANCODE_LCTRL };
    CHECK(buttons_with(run_jump_punch, 3) ==
          (uint32_t)(BUTTON_RIGHT | BUTTON_JUMP | BUTTON_PUNCH | BUTTON_FIRE));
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
    /* Up and W jump as ever, and also climb a ladder if one is there. */
    CHECK(buttons_for(SDL_SCANCODE_UP) == (uint32_t)(BUTTON_JUMP | BUTTON_UP));
    CHECK(buttons_for(SDL_SCANCODE_W) == (uint32_t)(BUTTON_JUMP | BUTTON_UP));
    CHECK(buttons_for(SDL_SCANCODE_C) == 0u);       /* the old throw keys */
    CHECK(buttons_for(SDL_SCANCODE_K) == 0u);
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
    test_enter_confirms();
    test_several_punch_keys_are_one_button();
    test_shift_is_the_snow_button();
    test_modifiers_combine_with_other_buttons();
    test_other_bindings_unchanged();
    test_unbound_keys_do_nothing();
}
