/*
 * game_halls_beams.[ch] - See game_halls_beams.h.
 */
#include "world/game_halls_beams.h"

#include <math.h>

#include "core/config.h"
#include "world/game_time_stop.h"

#define FEEL_STEP_PX 3.0f           /* the light is felt every this far along it */

HallsBeamState game_halls_beam_state(const HallsBeam *beam, float clock)
{
    if (!beam->pulsing) {
        return HALLS_BEAM_LIT;
    }
    const float t = fmodf(clock + beam->phase, HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME);
    if (t < HALLS_BEAM_ON_TIME) {
        return HALLS_BEAM_LIT;
    }
    return t >= HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME - HALLS_BEAM_WARN_TIME ? HALLS_BEAM_WARNING : HALLS_BEAM_DARK;
}

/* Does the watch's ring of stopped time reach any of the beam? */
static bool stopped(const Game *game, const HallsBeam *beam)
{
    for (float at = 0.0f; at < (float)beam->length; at += FEEL_STEP_PX) {
        if (game_time_stopped(game, (Rect){ beam->x + cosf(beam->angle) * at - 2.0f, beam->y + sinf(beam->angle) * at - 2.0f, 4.0f, 4.0f })) {
            return true;
        }
    }
    return false;
}

void game_update_halls_beams(Game *game)
{
    Halls *halls = &game->halls;
    const float before = halls->clock;
    halls->clock += TICK_DT;
    for (int i = 0; i < halls->beam_count; i++) {
        HallsBeam *beam = &halls->beams[i];
        if (beam->pulsing && stopped(game, beam)) {
            beam->phase = fmodf(beam->phase + HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME - TICK_DT, HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME);     /* the watch: it stays lit, or dark, as it is */
            continue;
        }
        if (beam->pulsing && game_halls_beam_state(beam, before) != HALLS_BEAM_LIT && game_halls_beam_state(beam, halls->clock) == HALLS_BEAM_LIT) {
            halls_event(halls, HEV_BEAM_ON, (Vec2){ beam->x, beam->y });
        }
    }
}

void game_shove_player_from_halls_beams(Game *game)
{
    const Halls *halls = &game->halls;
    const Rect body = body_rect(&game->player.body);
    for (int i = 0; i < halls->beam_count; i++) {
        const HallsBeam *beam = &halls->beams[i];
        if (!beam->pulsing || game_halls_beam_state(beam, halls->clock) != HALLS_BEAM_LIT) {
            continue;                       /* the steady ones only shine */
        }
        for (float at = 0.0f; at < (float)beam->length; at += FEEL_STEP_PX) {
            const Rect spot = { beam->x + cosf(beam->angle) * at - 2.0f, beam->y + sinf(beam->angle) * at - 2.0f, 4.0f, 4.0f };
            if (rect_overlaps(spot, body)) {
                (void)player_bump(&game->player, body.x + body.w / 2.0f < beam->x ? -1 : 1);
                return;
            }
        }
    }
}
