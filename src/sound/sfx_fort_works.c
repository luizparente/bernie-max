/*
 * sfx_fort_works.[ch] - What is heard of the Snow Fort's machines (see sfx_fort_works.h).
 */
#include "sound/sfx_fort_works.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SPREAD 0.06f

static void bridges(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        const Drawbridge *bridge = &game->fort.bridges.items[i];
        const float x = (float)((bridge->first_col + bridge->cols / 2) * TILE_SIZE);
        if (bridge->events & BRIDGE_EVENT_LEVER) {
            sfx_emit(sfx, game, SOUND_FORT_LEVER, drawbridge_lever_rect(bridge).x, SPREAD);
            sfx_emit(sfx, game, SOUND_BRIDGE_LOWER, x, SPREAD);
        }
    }
}

static void gates(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        const Portcullis *gate = &game->fort.gates.items[i];
        const float x = (float)(gate->col * TILE_SIZE);
        if (gate->events & PORTCULLIS_EVENT_LEVER) {
            sfx_emit(sfx, game, SOUND_FORT_LEVER, portcullis_lever_rect(gate).x, SPREAD);
        }
        if (gate->events & (PORTCULLIS_EVENT_WARN | PORTCULLIS_EVENT_RISE)) {
            sfx_emit(sfx, game, SOUND_GATE_CHAIN, x, SPREAD);
        }
        if (gate->events & PORTCULLIS_EVENT_SLAM) {
            sfx_emit(sfx, game, SOUND_GATE_SLAM, x, SPREAD);
        }
    }
}

static void catapults(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        const Catapult *c = &game->fort.catapults.items[i];
        if (c->events & CATAPULT_EVENT_CREAK) {
            sfx_emit(sfx, game, SOUND_CATAPULT_CREAK, c->x, SPREAD);
        }
        if (c->events & CATAPULT_EVENT_LAUNCH) {
            sfx_emit(sfx, game, SOUND_CATAPULT_LAUNCH, c->x, SPREAD);
        }
        if (c->events & CATAPULT_EVENT_LAND) {
            sfx_emit(sfx, game, SOUND_CATAPULT_LAND, c->target_x, SPREAD);
        }
        if (c->events & CATAPULT_EVENT_BREAK) {
            sfx_emit(sfx, game, SOUND_GATE_SLAM, c->x, SPREAD);                 /* timber and iron coming apart */
        }
    }
}

void sfx_observe_fort_works(Sfx *sfx, const Game *game)
{
    if (!game->fort.present) {
        return;
    }
    bridges(sfx, game);
    gates(sfx, game);
    catapults(sfx, game);
    if (game->clear_ticks == 1) {                                               /* the Baron's banner on the keep's roof shatters as the pole is touched */
        sfx_emit(sfx, game, SOUND_BANNER_SHATTER, sfx_player_x(game), 0.0f);
    }
}
