#include "platform/gamepad.h"

#include "core/padmap.h"

#define MAX_PADS 16         /* more than anyone plugs in; one more is ignored */
#define PAD_MAX_BUTTONS 32  /* PadReading.buttons is a 32-bit mask */

static SDL_Joystick *g_pads[MAX_PADS];
static int g_count;

void gamepad_init(void)
{
    /* The game is played fullscreen, but a controller must not go deaf if focus wanders. */
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    /* A controller is optional: if this fails there are simply no arrival events. */
    (void)SDL_InitSubSystem(SDL_INIT_JOYSTICK);
    g_count = 0;
}

void gamepad_shutdown(void)
{
    for (int i = 0; i < g_count; i++) {
        SDL_JoystickClose(g_pads[i]);
        g_pads[i] = NULL;
    }
    g_count = 0;
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
}

static void pad_added(int device_index)
{
    SDL_Joystick *pad = SDL_JoystickOpen(device_index);
    if (pad != NULL && g_count < MAX_PADS) {
        g_pads[g_count++] = pad;
    } else if (pad != NULL) {
        SDL_JoystickClose(pad);
    }
}

static void pad_removed(SDL_JoystickID instance)
{
    for (int i = 0; i < g_count; i++) {
        if (SDL_JoystickInstanceID(g_pads[i]) == instance) {
            SDL_JoystickClose(g_pads[i]);
            g_pads[i] = g_pads[--g_count];
            g_pads[g_count] = NULL;
            return;
        }
    }
}

bool gamepad_event(const SDL_Event *event)
{
    switch (event->type) {
    case SDL_JOYDEVICEADDED:
        pad_added(event->jdevice.which);
        break;
    case SDL_JOYDEVICEREMOVED:
        pad_removed(event->jdevice.which);
        break;
    case SDL_JOYBUTTONDOWN:
        return padmap_is_start(event->jbutton.button);
    default:
        break;
    }
    return false;
}

static PadReading read_pad(SDL_Joystick *pad)
{
    /* (An input the pad does not have reads as 0.) */
    PadReading reading = { SDL_JoystickGetAxis(pad, 0), SDL_JoystickGetAxis(pad, 1),
                           SDL_JoystickGetHat(pad, 0), 0u };
    const int number = SDL_JoystickNumButtons(pad);
    const int buttons = number > PAD_MAX_BUTTONS ? PAD_MAX_BUTTONS : number;
    for (int b = 0; b < buttons; b++) {
        if (SDL_JoystickGetButton(pad, b) != 0) {
            reading.buttons |= 1u << b;
        }
    }
    return reading;
}

uint32_t gamepad_read(void)
{
    uint32_t held = 0;
    for (int i = 0; i < g_count; i++) {
        const PadReading reading = read_pad(g_pads[i]);
        held |= padmap_buttons(&reading);
    }
    return held;
}

int gamepad_count(void)
{
    return g_count;
}
