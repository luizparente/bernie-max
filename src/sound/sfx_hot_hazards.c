/*
 * sfx_hot_hazards.[ch] - The springs' geysers, vent grates, snowmelt icicles, volcanic spikes and levers.
 */
#include "sound/sfx_hot_hazards.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_hot_hazards(Sfx *sfx, const Game *game)
{
    const Hotsprings *hot = &game->hotsprings;
    if (!hot->present) {
        return;
    }
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &hot->geysers.items[i];
        if (geyser->events & GEYSER_EVENT_BUBBLE) {
            sfx_emit(sfx, game, SOUND_SPRING_BUBBLE, geyser->x, SPREAD);
        }
        if (geyser->events & GEYSER_EVENT_ERUPT) {
            sfx_emit(sfx, game, SOUND_SPRING_ERUPT, geyser->x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *vent = &hot->vents.items[i];
        if (vent->events & STEAM_EVENT_HISS) {
            sfx_emit(sfx, game, SOUND_VENT_HISS, vent->base.x, SPREAD);
        }
        if (vent->events & STEAM_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_VENT_PUFF, vent->base.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_ICICLES; i++) {
        const Icicle *drip = &hot->drips.items[i];
        if (drip->events & ICICLE_EVENT_SHAKE) {
            sfx_emit(sfx, game, SOUND_DRIP_SHAKE, drip->x, SPREAD);
        }
        if (drip->events & ICICLE_EVENT_SHATTER) {
            sfx_emit(sfx, game, SOUND_DRIP_SHATTER, drip->x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_SPIKES; i++) {
        if (hot->spikes.items[i].events & SPIKE_EVENT_HIT) {
            sfx_emit(sfx, game, SOUND_ROCK_SPIKE, sfx_player_x(game), SPREAD);
        }
    }
    for (int i = 0; i < MAX_VALVES; i++) {
        const Valve *lever = &hot->levers.items[i];
        if (lever->events & VALVE_EVENT_TURN) {
            sfx_emit(sfx, game, SOUND_SPRING_LEVER, lever->pos.x, SPREAD);
        }
    }
}
