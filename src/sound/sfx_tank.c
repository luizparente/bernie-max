/*
 * sfx_tank.[ch] - The Cannon Tank (see sfx_tank.h).
 */
#include "sound/sfx_tank.h"

#include <stddef.h>

#include "sound/sfx_emit.h"
#include "world/game_tank.h"

#define SFX_TANK_PITCH_SPREAD 0.05f

void sfx_observe_tank(Sfx *sfx, const Game *game)
{
    const Tank *tank = &game->tank;
    if (!tank->present) {
        return;
    }
    static const struct { unsigned event; SoundId sound; } k_events[] = {
        { TANK_EVENT_LOB, SOUND_TANK_LOB },       { TANK_EVENT_CHARGE, SOUND_TANK_CHARGE }, { TANK_EVENT_CRASH, SOUND_TANK_CRASH },
        { TANK_EVENT_VENT, SOUND_TANK_VENT },     { TANK_EVENT_CLANG, SOUND_TANK_CLANG },   { TANK_EVENT_HIT, SOUND_TANK_HIT },
        { TANK_EVENT_BOOM, SOUND_TANK_EXPLODE },
    };
    const float x = tank->pos.x + TANK_WIDTH / 2.0f;
    const float door_x = game_arena_door_dust_at(game).x;
    if (game->arena_door_events & ARENA_DOOR_EVENT_BEGIN) {
        sfx_emit(sfx, game, SOUND_ARENA_DOOR_RISE, door_x, 0.0f);
    }
    if (game->arena_door_events & ARENA_DOOR_EVENT_SHUT) {
        sfx_emit(sfx, game, SOUND_ARENA_DOOR_SHUT, door_x, 0.0f);
    }
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        if (tank->events & k_events[i].event) {
            sfx_emit(sfx, game, k_events[i].sound, x, SFX_TANK_PITCH_SPREAD);
        }
    }
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        if (tank->shells[i].events & TANK_SHELL_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_TANK_BURST, tank->shells[i].pos.x, SFX_TANK_PITCH_SPREAD);
        }
    }
}
