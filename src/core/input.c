#include "core/input.h"

void input_update(Input *input, uint32_t held_now)
{
    input->pressed = held_now & ~input->held;
    input->released = input->held & ~held_now;
    input->held = held_now;
}

bool input_is_held(const Input *input, Button button)
{
    return (input->held & (uint32_t)button) != 0u;
}

bool input_was_pressed(const Input *input, Button button)
{
    return (input->pressed & (uint32_t)button) != 0u;
}

bool input_was_released(const Input *input, Button button)
{
    return (input->released & (uint32_t)button) != 0u;
}

int input_axis_x(const Input *input)
{
    return (int)input_is_held(input, BUTTON_RIGHT) -
           (int)input_is_held(input, BUTTON_LEFT);
}
