/*
 * sfx_slide.[ch] - What is heard on Glacier Slide (see sfx_slide.h).
 */
#include "sound/sfx_slide.h"

#include "core/mathutil.h"
#include "sound/sfx_emit.h"
#include "world/game_slide.h"

static const SoundId k_event_sound[SLIDE_EVENT_KIND_COUNT] = {
    [SLIDE_EVENT_HOP] = SOUND_SLIDE_HOP,
    [SLIDE_EVENT_LAUNCH] = SOUND_SLIDE_LAUNCH,
    [SLIDE_EVENT_LAND_SOFT] = SOUND_SLIDE_LAND_SOFT,
    [SLIDE_EVENT_LAND_CLEAN] = SOUND_SLIDE_LAND_CLEAN,
    [SLIDE_EVENT_LAND_ROUGH] = SOUND_SLIDE_LAND_ROUGH,
    [SLIDE_EVENT_LAND_HARD] = SOUND_SLIDE_LAND_HARD,
    [SLIDE_EVENT_HIT_STONE] = SOUND_SLIDE_HIT_STONE,
    [SLIDE_EVENT_HIT_ROCK] = SOUND_SLIDE_HIT_ROCK,
    [SLIDE_EVENT_ICE_SHATTER] = SOUND_SLIDE_ICE_SHATTER,
    [SLIDE_EVENT_SNOWMAN_BURST] = SOUND_SLIDE_SNOWMAN_BURST,
    [SLIDE_EVENT_SNOWMAN_POPPED] = SOUND_SLIDE_SNOWMAN_POPPED,
    [SLIDE_EVENT_THROW] = SOUND_SLIDE_THROW,
    [SLIDE_EVENT_BALL_SPLAT] = SOUND_SLIDE_SPLAT,
    [SLIDE_EVENT_COIN] = SOUND_COUNT,                       /* (the coin's chime is his money rising) */
    [SLIDE_EVENT_GIFT] = SOUND_SLIDE_GIFT,
    [SLIDE_EVENT_SURFACE] = SOUND_COUNT,                    /* (by the surface: below) */
    [SLIDE_EVENT_BANNER] = SOUND_SLIDE_BANNER,
    [SLIDE_EVENT_RUMBLE] = SOUND_SLIDE_RUMBLE,
    [SLIDE_EVENT_CRASH] = SOUND_SLIDE_CRASH,
    [SLIDE_EVENT_FINISH] = SOUND_SLIDE_FINISH,
};

static void give_back_the_sky_loops(Sfx *sfx)
{
    if (sfx->engine.sound == SOUND_SLIDE_RUNNER) {
        sfx->engine.sound = SOUND_PLANE_ENGINE;
        sfx->engine.gain = 0.0f;
    }
    if (sfx->wind.sound == SOUND_SLIDE_RUMBLE_LOOP) {
        sfx->wind.sound = SOUND_PLANE_WIND;
        sfx->wind.gain = 0.0f;
    }
}

void sfx_observe_slide(Sfx *sfx, const Game *game)
{
    if (!game_sliding(game)) {
        give_back_the_sky_loops(sfx);
        return;
    }
    const Slide *slide = &game->slide;
    const float pace = clampf(slide->sledge.speed / SFX_SLIDE_TOP_SPEED, 0.0f, 1.0f);
    const bool grounded = slide->sledge.mode == SLEDGE_GROUND;
    sfx->engine.sound = SOUND_SLIDE_RUNNER;
    sfx->engine.gain = SFX_SLIDE_RUNNER_GAIN * pace * (grounded ? 1.0f : SFX_SLIDE_RUNNER_AIR);
    sfx->engine.pitch = SFX_SLIDE_RUNNER_PITCH + SFX_SLIDE_RUNNER_PITCH_RANGE * pace;
    sfx->engine.pan = 0.0f;
    const float thin = 1.0f - clampf((float)game->clear_ticks / (float)SFX_SLIDE_CLEAR_FADE_TICKS, 0.0f, 1.0f);
    sfx->wind.sound = SOUND_SLIDE_RUMBLE_LOOP;
    sfx->wind.gain = slide->avalanche_on ? SFX_SLIDE_RUMBLE_GAIN * (0.25f + 0.75f * slide->avalanche_dust) * thin : 0.0f;
    sfx->wind.pitch = 0.9f + 0.2f * slide->avalanche_dust;
    sfx->wind.pan = 0.0f;

    for (int i = 0; i < slide->event_count; i++) {
        const SlideEvent *event = &slide->events[i];
        if (event->kind == SLIDE_EVENT_SURFACE) {
            if (event->arg == SURFACE_ICE || event->arg == SURFACE_CHUTE) {
                sfx_emit(sfx, game, SOUND_SLIDE_SURFACE_ICE, event->at.x, SFX_SLIDE_SPREAD);
            } else if (event->arg == SURFACE_POWDER) {
                sfx_emit(sfx, game, SOUND_SLIDE_SURFACE_POWDER, event->at.x, SFX_SLIDE_SPREAD);
            }
        } else if (k_event_sound[event->kind] != SOUND_COUNT) {
            sfx_emit(sfx, game, k_event_sound[event->kind], event->at.x, SFX_SLIDE_SPREAD);
        }
    }
}
