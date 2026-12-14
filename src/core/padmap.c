#include "core/padmap.h"

#include "core/input.h"
#include "core/tuning.h"

static bool button_down(const PadReading *reading, int number)
{
    return (reading->buttons & (1u << number)) != 0u;
}

uint32_t padmap_buttons(const PadReading *reading)
{
    uint32_t held = 0;
    if (reading->axis_x <= -PAD_AXIS_THRESHOLD || (reading->hat & PAD_HAT_LEFT) != 0) {
        held |= BUTTON_LEFT;
    }
    if (reading->axis_x >= PAD_AXIS_THRESHOLD || (reading->hat & PAD_HAT_RIGHT) != 0) {
        held |= BUTTON_RIGHT;
    }
    if (reading->axis_y <= -PAD_AXIS_THRESHOLD || (reading->hat & PAD_HAT_UP) != 0) {
        held |= BUTTON_UP | BUTTON_JUMP;    /* as the keyboard's Up: it climbs a ladder and it jumps */
    }
    if (reading->axis_y >= PAD_AXIS_THRESHOLD || (reading->hat & PAD_HAT_DOWN) != 0) {
        held |= BUTTON_DOWN;
    }
    if (button_down(reading, PAD_BUTTON_JUMP)) {
        held |= BUTTON_JUMP;
    }
    if (button_down(reading, PAD_BUTTON_ATTACK)) {
        held |= BUTTON_ATTACK;
    }
    if (button_down(reading, PAD_BUTTON_SELECT)) {
        held |= BUTTON_CONFIRM;
    }
    return held;
}

bool padmap_is_start(int button)
{
    return button == PAD_BUTTON_START;
}
