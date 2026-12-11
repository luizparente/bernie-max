/*
 * sfx_plane.[ch] - What is heard of the red biplane (see sfx_plane.h).
 */
#include "sound/sfx_plane.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"
#include "sound/sfx_emit.h"
#include "world/game_flight.h"
#include "world/game_takeoff.h"
#include "world/plane.h"

void sfx_observe_plane(Sfx *sfx, const Game *game)
{
    if (!game_flying(game) && !game_taking_off(game)) {
        sfx->engine.gain = 0.0f;
        sfx->wind.gain = 0.0f;
        sfx->was_flying = false;
        return;
    }
    const Plane *plane = &game->plane;
    if (plane->events & PLANE_EVENT_KNOCKED) {
        sfx_emit(sfx, game, SOUND_PLANE_CRASH, plane->pos.x, SFX_THROW_PITCH_SPREAD);
    }
    if (plane->state == PLANE_KNOCKED || plane->state == PLANE_AWAY) {
        sfx->engine.gain = 0.0f;                    /* the engine is dead until it comes back in */
        sfx->wind.gain = 0.0f;
        sfx->was_flying = true;
        return;
    }
    if (plane->events & PLANE_EVENT_BACK) {
        sfx_emit(sfx, game, SOUND_PLANE_START, plane->pos.x, 0.0f);       /* the engine catching again */
        sfx->plane_gap = SFX_PLANE_GAP_TICKS;
    }
    const float throttle = plane_throttle(plane);
    const float forward = clampf(throttle, 0.0f, 1.0f);
    const float x = plane->pos.x;

    if (!sfx->was_flying) {
        sfx_emit(sfx, game, SOUND_PLANE_START, x, 0.0f);
        sfx->plane_gap = SFX_PLANE_GAP_TICKS;
    }
    sfx->was_flying = true;

    /* The loops: always at the plane, so always centred. */
    sfx->engine.gain = SFX_PLANE_ENGINE_IDLE_GAIN + SFX_PLANE_ENGINE_THRUST_GAIN * forward;
    sfx->engine.pitch = SFX_PLANE_ENGINE_IDLE_PITCH + SFX_PLANE_ENGINE_THRUST_PITCH * (throttle + 0.5f) / 1.5f;
    sfx->engine.pan = 0.0f;
    const float dive = clampf(plane->vel.y / PLANE_DIVE_SPEED, 0.0f, 1.0f);
    sfx->wind.gain = SFX_PLANE_WIND_GAIN * clampf(0.12f + 0.6f * fabsf(throttle) + 0.4f * dive, 0.0f, 1.0f);
    sfx->wind.pitch = 0.9f + 0.25f * dive + 0.1f * forward;
    sfx->wind.pan = 0.0f;

    /* The events of flying: the first tick a direction is asked for, if it has been quiet for a moment. */
    if (sfx->plane_gap > 0) {
        sfx->plane_gap--;
    }
    if (sfx->plane_gap == 0) {
        if (plane->cmd_y < 0 && sfx->last_cmd_y >= 0) {
            sfx_emit(sfx, game, SOUND_PLANE_CLIMB, x, SFX_THROW_PITCH_SPREAD);
            sfx->plane_gap = SFX_PLANE_GAP_TICKS;
        } else if (plane->cmd_y > 0 && sfx->last_cmd_y <= 0) {
            sfx_emit(sfx, game, SOUND_PLANE_DIVE, x, SFX_THROW_PITCH_SPREAD);
            sfx->plane_gap = SFX_PLANE_GAP_TICKS;
        } else if (sfx->last_cmd_x > 0 && plane->cmd_x <= 0 && throttle > SFX_PLANE_BACKFIRE_MIN_THROTTLE) {
            sfx_emit(sfx, game, SOUND_PLANE_BACKFIRE, x, SFX_THROW_PITCH_SPREAD);
            sfx->plane_gap = SFX_PLANE_GAP_TICKS;
        }
    }
    sfx->last_cmd_x = plane->cmd_x;
    sfx->last_cmd_y = plane->cmd_y;
}
