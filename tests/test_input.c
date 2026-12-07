#include "core/input.h"
#include "test.h"

void test_input(void)
{
    Input input = { 0, 0, 0 };

    input_update(&input, BUTTON_JUMP | BUTTON_RIGHT);
    CHECK(input_is_held(&input, BUTTON_JUMP));
    CHECK(input_was_pressed(&input, BUTTON_JUMP));
    CHECK(!input_was_released(&input, BUTTON_JUMP));

    /* Holding produces no new edges. */
    input_update(&input, BUTTON_JUMP | BUTTON_RIGHT);
    CHECK(input_is_held(&input, BUTTON_JUMP));
    CHECK(!input_was_pressed(&input, BUTTON_JUMP));

    input_update(&input, BUTTON_RIGHT);
    CHECK(!input_is_held(&input, BUTTON_JUMP));
    CHECK(input_was_released(&input, BUTTON_JUMP));

    CHECK(input_axis_x(&input) == 1);
    input_update(&input, BUTTON_LEFT);
    CHECK(input_axis_x(&input) == -1);
    input_update(&input, BUTTON_LEFT | BUTTON_RIGHT);
    CHECK(input_axis_x(&input) == 0);
}
