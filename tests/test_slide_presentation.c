/*
 * test_slide_presentation.c - What Glacier Slide looks and sounds like to the engine's observers: sfx_observe_slide (a sound for every event, the runners' and
 * the avalanche's loops, the sky's loops given back) and fx_observe_slide (what each event and each state throws: spray by speed, sparkles on ice, the flight trail,
 * the avalanche's dust, the coins' flyers). Nothing here feeds back into the simulation.
 */
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "presentation/fx_coins.h"
#include "presentation/fx_slide.h"
#include "sound/sfx.h"
#include "sound/sfx_slide.h"
#include "world/game.h"
#include "world/game_slide.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
} Rig;

static void rig_init(Rig *rig)
{
    StageList list = stage_list();
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, stage_at(&list, stage_find(&list, "glacier-slide")), 5u));
    sfx_init(&rig->sfx, 1u);
    fx_init(&rig->fx, VIEW_W, 1u);
}

static void put(Rig *rig, float x, float speed)
{
    Sledge *sledge = &rig->game.slide.sledge;
    sledge->pos = (Vec2){ x, slide_ground_y(rig->game.slide.course, x) };
    sledge->speed = speed;
    sledge->mode = SLEDGE_GROUND;
}

static void event(Rig *rig, SlideEventKind kind, int arg)
{
    Slide *slide = &rig->game.slide;
    slide->events[0] = (SlideEvent){ (uint8_t)kind, arg, slide->sledge.pos, { 20.0f, 10.0f } };
    slide->event_count = 1;
}

static bool heard(const Rig *rig, SoundId sound)
{
    for (int i = 0; i < rig->sfx.count; i++) {
        if (rig->sfx.events[i].sound == sound) {
            return true;
        }
    }
    return false;
}

static void test_every_event_is_heard_as_its_own_sound(void)
{
    static const struct { SlideEventKind kind; SoundId sound; } k_rows[] = {
        { SLIDE_EVENT_HOP, SOUND_SLIDE_HOP }, { SLIDE_EVENT_LAUNCH, SOUND_SLIDE_LAUNCH }, { SLIDE_EVENT_LAND_SOFT, SOUND_SLIDE_LAND_SOFT },
        { SLIDE_EVENT_LAND_CLEAN, SOUND_SLIDE_LAND_CLEAN }, { SLIDE_EVENT_LAND_ROUGH, SOUND_SLIDE_LAND_ROUGH },
        { SLIDE_EVENT_LAND_HARD, SOUND_SLIDE_LAND_HARD }, { SLIDE_EVENT_HIT_STONE, SOUND_SLIDE_HIT_STONE },
        { SLIDE_EVENT_HIT_ROCK, SOUND_SLIDE_HIT_ROCK }, { SLIDE_EVENT_ICE_SHATTER, SOUND_SLIDE_ICE_SHATTER },
        { SLIDE_EVENT_SNOWMAN_BURST, SOUND_SLIDE_SNOWMAN_BURST }, { SLIDE_EVENT_SNOWMAN_POPPED, SOUND_SLIDE_SNOWMAN_POPPED },
        { SLIDE_EVENT_THROW, SOUND_SLIDE_THROW }, { SLIDE_EVENT_BALL_SPLAT, SOUND_SLIDE_SPLAT }, { SLIDE_EVENT_GIFT, SOUND_SLIDE_GIFT },
        { SLIDE_EVENT_BANNER, SOUND_SLIDE_BANNER }, { SLIDE_EVENT_RUMBLE, SOUND_SLIDE_RUMBLE }, { SLIDE_EVENT_CRASH, SOUND_SLIDE_CRASH },
        { SLIDE_EVENT_FINISH, SOUND_SLIDE_FINISH },
    };
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; i++) {
        Rig rig;
        rig_init(&rig);
        event(&rig, k_rows[i].kind, 0);
        sfx_update(&rig.sfx, &rig.game);
        CHECK(heard(&rig, k_rows[i].sound));
        for (size_t j = 0; j < sizeof k_rows / sizeof k_rows[0]; j++) {
            CHECK(j == i || k_rows[j].sound != k_rows[i].sound);                           /* each event its own voice */
        }
        game_free(&rig.game);
    }
}

static void test_a_coin_is_silent_and_a_surface_picks_its_voice(void)
{
    Rig rig;
    rig_init(&rig);
    event(&rig, SLIDE_EVENT_COIN, 1);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);                                                          /* (the chime is the money rising) */
    static const struct { SlideSurface surface; SoundId sound; } k_rows[] = {
        { SURFACE_ICE, SOUND_SLIDE_SURFACE_ICE }, { SURFACE_CHUTE, SOUND_SLIDE_SURFACE_ICE }, { SURFACE_POWDER, SOUND_SLIDE_SURFACE_POWDER },
    };
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; i++) {
        event(&rig, SLIDE_EVENT_SURFACE, (int)k_rows[i].surface);
        sfx_update(&rig.sfx, &rig.game);
        CHECK(heard(&rig, k_rows[i].sound));
    }
    event(&rig, SLIDE_EVENT_SURFACE, (int)SURFACE_SNOW);                                  /* back on plain snow: no sound of its own */
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count == 0);
    game_free(&rig.game);
}

static void test_the_runners_and_the_roar_are_loops_that_follow_the_ride(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    game->slide.event_count = 0;
    put(&rig, game->slide.course->start_x + 100.0f, 0.0f);
    sfx_update(&rig.sfx, game);
    CHECK(rig.sfx.engine.sound == SOUND_SLIDE_RUNNER && rig.sfx.engine.gain == 0.0f);
    CHECK(rig.sfx.wind.sound == SOUND_SLIDE_RUMBLE_LOOP && rig.sfx.wind.gain == 0.0f);
    put(&rig, game->slide.course->start_x + 100.0f, 20.0f);
    sfx_update(&rig.sfx, game);
    const float fast_gain = rig.sfx.engine.gain;
    const float fast_pitch = rig.sfx.engine.pitch;
    CHECK(fast_gain > 0.3f && fast_pitch > SFX_SLIDE_RUNNER_PITCH + 0.3f);
    put(&rig, game->slide.course->start_x + 100.0f, 10.0f);
    sfx_update(&rig.sfx, game);
    CHECK(rig.sfx.engine.gain < fast_gain && rig.sfx.engine.pitch < fast_pitch);          /* slower: quieter and lower */
    game->slide.sledge.mode = SLEDGE_FLIGHT;
    sfx_update(&rig.sfx, game);
    CHECK(rig.sfx.engine.gain < 0.1f * SFX_SLIDE_RUNNER_GAIN);                            /* nearly silent in the air */
    game->slide.sledge.mode = SLEDGE_GROUND;
    put(&rig, game->slide.course->start_x + 100.0f, 400.0f);                              /* the pace is capped */
    sfx_update(&rig.sfx, game);
    CHECK(rig.sfx.engine.gain <= SFX_SLIDE_RUNNER_GAIN + 0.001f);

    game->slide.avalanche_on = true;
    game->slide.avalanche_dust = 0.0f;
    sfx_update(&rig.sfx, game);
    const float faint = rig.sfx.wind.gain;
    game->slide.avalanche_dust = 1.0f;
    sfx_update(&rig.sfx, game);
    CHECK(faint > 0.0f && rig.sfx.wind.gain > faint && rig.sfx.wind.gain <= SFX_SLIDE_RUMBLE_GAIN + 0.001f);
    game->clear_ticks = SFX_SLIDE_CLEAR_FADE_TICKS;                                         /* the clear takes the roar away */
    sfx_update(&rig.sfx, game);
    CHECK(rig.sfx.wind.gain == 0.0f);
    game_free(game);
}

static void test_outside_the_slide_the_loops_are_the_skys_again(void)
{
    Rig rig;
    rig_init(&rig);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.engine.sound == SOUND_SLIDE_RUNNER);
    game_free(&rig.game);
    Game forest;
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&forest, VIEW_W, 3u, &params));
    sfx_observe_slide(&rig.sfx, &forest);
    CHECK(rig.sfx.engine.sound == SOUND_PLANE_ENGINE && rig.sfx.engine.gain == 0.0f);
    CHECK(rig.sfx.wind.sound == SOUND_PLANE_WIND && rig.sfx.wind.gain == 0.0f);
    sfx_observe_slide(&rig.sfx, &forest);                                                   /* and a second time leaves them alone */
    CHECK(rig.sfx.engine.sound == SOUND_PLANE_ENGINE);
    sfx_observe_slide(&rig.sfx, NULL);
    game_free(&forest);
}

static int count_kind(const Fx *fx, ParticleKind kind)
{
    int n = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        n += fx->particles[i].active && fx->particles[i].kind == kind ? 1 : 0;
    }
    return n;
}

static int flyers(const Fx *fx)
{
    int n = 0;
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        n += fx->flyers[i].active ? 1 : 0;
    }
    return n;
}

static void test_each_event_throws_its_own_kind_of_particles(void)
{
    static const struct { SlideEventKind kind; ParticleKind particle; int at_least; } k_rows[] = {
        { SLIDE_EVENT_HOP, PARTICLE_PUFF, 3 }, { SLIDE_EVENT_LAUNCH, PARTICLE_SPARKLE, 3 }, { SLIDE_EVENT_LAND_SOFT, PARTICLE_PUFF, 3 },
        { SLIDE_EVENT_LAND_CLEAN, PARTICLE_FLECK, 20 }, { SLIDE_EVENT_LAND_CLEAN, PARTICLE_SPARKLE, 8 },
        { SLIDE_EVENT_LAND_ROUGH, PARTICLE_FLECK, 5 }, { SLIDE_EVENT_LAND_HARD, PARTICLE_PUFF, 5 },
        { SLIDE_EVENT_HIT_STONE, PARTICLE_FLECK, 5 }, { SLIDE_EVENT_HIT_ROCK, PARTICLE_PUFF, 3 }, { SLIDE_EVENT_ICE_SHATTER, PARTICLE_SPARKLE, 5 },
        { SLIDE_EVENT_SNOWMAN_BURST, PARTICLE_SPARKLE, 4 }, { SLIDE_EVENT_SNOWMAN_POPPED, PARTICLE_SPARKLE, 4 },
        { SLIDE_EVENT_THROW, PARTICLE_PUFF, 1 }, { SLIDE_EVENT_BALL_SPLAT, PARTICLE_PUFF, 1 }, { SLIDE_EVENT_COIN, PARTICLE_SPARKLE, 3 },
        { SLIDE_EVENT_GIFT, PARTICLE_SPARKLE, 8 }, { SLIDE_EVENT_CRASH, PARTICLE_FLECK, 30 },
    };
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; i++) {
        Rig rig;
        rig_init(&rig);
        rig.game.slide.sledge.speed = 0.0f;                                                 /* (no spray of its own) */
        rig.game.slide.avalanche_on = false;
        event(&rig, k_rows[i].kind, 0);
        const int before = count_kind(&rig.fx, k_rows[i].particle);
        fx_observe_slide(&rig.fx, &rig.game);
        CHECK(count_kind(&rig.fx, k_rows[i].particle) >= before + k_rows[i].at_least);
        game_free(&rig.game);
    }
}

static void test_the_events_that_throw_nothing_throw_nothing_and_a_bad_kind_is_ignored(void)
{
    static const SlideEventKind k_quiet[] = { SLIDE_EVENT_SURFACE, SLIDE_EVENT_BANNER, SLIDE_EVENT_RUMBLE, SLIDE_EVENT_FINISH, SLIDE_EVENT_KIND_COUNT };
    for (size_t i = 0; i < sizeof k_quiet / sizeof k_quiet[0]; i++) {
        Rig rig;
        rig_init(&rig);
        rig.game.slide.sledge.speed = 0.0f;
        event(&rig, k_quiet[i], 0);
        fx_observe_slide(&rig.fx, &rig.game);
        CHECK(fx_particle_count(&rig.fx) == 0 && flyers(&rig.fx) == 0);
        game_free(&rig.game);
    }
    Rig rig;
    rig_init(&rig);
    rig.game.slide.sledge.speed = 0.0f;
    event(&rig, (SlideEventKind)200, 0);
    fx_observe_slide(&rig.fx, &rig.game);
    CHECK(fx_particle_count(&rig.fx) == 0);
    game_free(&rig.game);
}

static void test_a_coin_flies_to_the_counter_and_a_gift_sends_three(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.slide.sledge.speed = 0.0f;
    event(&rig, SLIDE_EVENT_COIN, 1);
    fx_observe_slide(&rig.fx, &rig.game);
    CHECK(flyers(&rig.fx) == 1);
    event(&rig, SLIDE_EVENT_GIFT, SLIDE_GIFT_COINS);
    fx_observe_slide(&rig.fx, &rig.game);
    CHECK(flyers(&rig.fx) == 4);
    game_free(&rig.game);
}

static void test_spray_grows_with_speed_and_ice_sparkles(void)
{
    int puffs[3] = { 0 };
    for (int level = 0; level < 3; level++) {
        Rig rig;
        rig_init(&rig);
        put(&rig, rig.game.slide.course->start_x + 300.0f, level == 0 ? 6.0f : level == 1 ? 13.0f : 19.0f);
        rig.game.slide.event_count = 0;
        for (int t = 0; t < 60; t++) {
            rig.game.slide.time += TICK_DT;
            fx_observe_slide(&rig.fx, &rig.game);
        }
        puffs[level] = fx_particle_count(&rig.fx);
        if (level == 2) {
            CHECK(count_kind(&rig.fx, PARTICLE_FLECK) > 0);                                 /* the rooster tail */
        } else {
            CHECK(count_kind(&rig.fx, PARTICLE_FLECK) == 0);
        }
        game_free(&rig.game);
    }
    CHECK(puffs[0] > 0 && puffs[1] > puffs[0] && puffs[2] > puffs[1]);
    Rig slow;
    rig_init(&slow);
    put(&slow, slow.game.slide.course->start_x + 300.0f, 2.0f);                                /* a crawl throws nothing */
    slow.game.slide.event_count = 0;
    fx_observe_slide(&slow.fx, &slow.game);
    CHECK(fx_particle_count(&slow.fx) == 0);
    game_free(&slow.game);

    Rig ice;
    rig_init(&ice);
    SlideCourse *course = ice.game.slide.course;
    const float x = course->start_x + 300.0f;
    put(&ice, x, 15.0f);
    for (int i = 0; i < course->samples; i++) {
        course->surface[i] = SURFACE_ICE;
    }
    ice.game.slide.event_count = 0;
    for (int t = 0; t < 30; t++) {
        ice.game.slide.time += TICK_DT;
        fx_observe_slide(&ice.fx, &ice.game);
    }
    CHECK(count_kind(&ice.fx, PARTICLE_SPARKLE) > 0);
    game_free(&ice.game);
}

static void test_powder_throws_more_snow_than_snow_does(void)
{
    int counts[2];
    for (int powder = 0; powder < 2; powder++) {
        Rig rig;
        rig_init(&rig);
        SlideCourse *course = rig.game.slide.course;
        put(&rig, course->start_x + 300.0f, 12.0f);
        for (int i = 0; i < course->samples; i++) {
            course->surface[i] = powder ? SURFACE_POWDER : SURFACE_SNOW;
        }
        rig.game.slide.event_count = 0;
        for (int t = 0; t < 30; t++) {
            rig.game.slide.time += TICK_DT;
            fx_observe_slide(&rig.fx, &rig.game);
        }
        counts[powder] = fx_particle_count(&rig.fx);
        game_free(&rig.game);
    }
    CHECK(counts[1] > counts[0]);
}

static void test_a_flight_leaves_a_trail_and_the_avalanche_throws_dust(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.slide.sledge.mode = SLEDGE_FLIGHT;
    rig.game.slide.event_count = 0;
    for (int t = 0; t < 30; t++) {
        rig.game.slide.time = (float)t * TICK_DT;
        fx_observe_slide(&rig.fx, &rig.game);
    }
    CHECK(count_kind(&rig.fx, PARTICLE_SPARKLE) >= 10);
    CHECK(count_kind(&rig.fx, PARTICLE_PUFF) == 0);
    rig.game.slide.sledge.mode = SLEDGE_GROUND;
    rig.game.slide.sledge.speed = 0.0f;
    rig.game.slide.avalanche_on = true;
    rig.game.slide.avalanche_front = rig.game.slide.sledge.pos.x - 300.0f;
    for (int t = 0; t < 30; t++) {
        rig.game.slide.time = (float)t * TICK_DT;
        fx_observe_slide(&rig.fx, &rig.game);
    }
    CHECK(count_kind(&rig.fx, PARTICLE_PUFF) >= 10);
    game_free(&rig.game);
}

static void test_a_game_that_is_not_sliding_throws_nothing(void)
{
    Game forest;
    Fx fx;
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&forest, VIEW_W, 3u, &params));
    fx_init(&fx, VIEW_W, 1u);
    fx_observe_slide(&fx, &forest);
    CHECK(fx_particle_count(&fx) == 0);
    fx_observe_slide(&fx, NULL);
    game_free(&forest);
}

static void test_launching_a_flyer_when_all_are_busy_is_refused(void)
{
    Fx fx;
    fx_init(&fx, VIEW_W, 1u);
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        CHECK(fx_launch_flyer(&fx, (Vec2){ 10.0f, 10.0f }, i));
    }
    CHECK(!fx_launch_flyer(&fx, (Vec2){ 10.0f, 10.0f }, 0));
    CHECK(flyers(&fx) == FX_MAX_FLYERS);
}

void test_slide_presentation(void)
{
    test_every_event_is_heard_as_its_own_sound();
    test_a_coin_is_silent_and_a_surface_picks_its_voice();
    test_the_runners_and_the_roar_are_loops_that_follow_the_ride();
    test_outside_the_slide_the_loops_are_the_skys_again();
    test_each_event_throws_its_own_kind_of_particles();
    test_the_events_that_throw_nothing_throw_nothing_and_a_bad_kind_is_ignored();
    test_a_coin_flies_to_the_counter_and_a_gift_sends_three();
    test_spray_grows_with_speed_and_ice_sparkles();
    test_powder_throws_more_snow_than_snow_does();
    test_a_flight_leaves_a_trail_and_the_avalanche_throws_dust();
    test_a_game_that_is_not_sliding_throws_nothing();
    test_launching_a_flyer_when_all_are_busy_is_refused();
}
