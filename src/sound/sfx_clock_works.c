/*
 * sfx_clock_works.[ch] - The tower's works: a great pendulum's tock, a pawl's click and snap, a counterweight's chain and thud, the levers and keys, the brass panels, the mail tubes and the clank when the works catch him.
 */
#include "sound/sfx_clock_works.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f
void sfx_observe_clock_works(Sfx *sfx, const Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        const ClockMachine *machine = &game->clocktower.machines.items[i];
        const float x = machine->x;
        if (machine->events & CMACH_EVENT_TICK) {
            sfx_emit(sfx, game, SOUND_PENDULUM_TOCK, x, SPREAD);
        }
        if (machine->events & CMACH_EVENT_WARN) {
            sfx_emit(sfx, game, SOUND_PAWL_CLICK, x, SPREAD);
        }
        if (machine->events & CMACH_EVENT_SNAP) {
            sfx_emit(sfx, game, SOUND_PAWL_SNAP, x, SPREAD);
        }
        if (machine->events & CMACH_EVENT_DROP) {
            sfx_emit(sfx, game, SOUND_WEIGHT_DROP, x, SPREAD);
        }
        if (machine->events & CMACH_EVENT_THUD) {
            sfx_emit(sfx, game, SOUND_WEIGHT_THUD, x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        const ClockSwitch *thing = &game->clocktower.switches.items[i];
        if (thing->events & CSWITCH_EVENT_LEVER) {
            sfx_emit(sfx, game, SOUND_CLOCK_LEVER, thing->base.x, SPREAD);
        }
        if (thing->events & CSWITCH_EVENT_WIND) {
            sfx_emit(sfx, game, SOUND_CLOCK_WIND, thing->base.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        const ClockPanel *panel = &game->clocktower.panels.items[i];
        if (panel->events & CPANEL_EVENT_SLIDE) {
            sfx_emit(sfx, game, SOUND_BRASS_PANEL, clock_panel_rect(panel).x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_WARPS; i++) {                                  /* the pneumatic mail tubes */
        const Warp *tube = &game->workshop.warps.items[i];
        if (tube->events & WARP_EVENT_ENTER) {
            sfx_emit(sfx, game, SOUND_TUBE_IN, tube->in.x, SPREAD);
        }
        if (tube->events & WARP_EVENT_EXIT) {
            sfx_emit(sfx, game, SOUND_TUBE_OUT, tube->out.x, SPREAD);
        }
    }
    if (game->clocktower.events & CLOCK_EVENT_CLANK) {
        sfx_emit(sfx, game, SOUND_TEETH_CLANK, sfx_player_x(game), SPREAD);
    }
}
