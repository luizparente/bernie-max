/*
 * test_workshop_presentation.c - What the Elf Workshop looks and sounds like (presentation/fx_* and sound/sfx_* of the belts, vents, presses, valves, rollers, jumpers, soldiers,
 * locomotives and the Yo-Yo, and the machinery winding down at the end): each event is answered by particles and by its own sound, and nothing is answered when nothing happened.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/yoyo.h"
#include "npc/chugger.h"
#include "npc/jumper.h"
#include "npc/trundler.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_Y (12.0f * (float)TILE_SIZE)
#define NEAR_X 100.0f                  /* in earshot and in view of the player at the start */

static void quiet_workshop(Game *game, Fx *fx, Sfx *sfx)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    Workshop *w = &game->workshop;
    belts_clear(&w->belts);
    movers_clear(&w->movers);
    steams_clear(&w->steams);
    presses_clear(&w->presses);
    valves_clear(&w->valves);
    rollers_clear(&w->rollers);
    trundlers_clear(&w->trundlers);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    penguins_clear(&game->penguins);
    game->lantern_item.active = false;
    game->camera.x = 0.0f;
    fx_init(fx, VIEW_W, 3);
    sfx_init(sfx, 1);
    fx_update(fx, game);                                                              /* (the first look is a cut: it clears the stage) */
    sfx_update(sfx, game);
}

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int made(Fx *fx, const Game *game)
{
    memset(fx->particles, 0, sizeof fx->particles);
    fx_update(fx, game);
    return live(fx);
}

static int heard(Sfx *sfx, const Game *game, SoundId sound)
{
    sfx->count = 0;
    sfx_update(sfx, game);
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_a_quiet_workshop_makes_and_plays_nothing(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    CHECK(made(&fx, &game) == 0);
    sfx.count = 0;
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    game_free(&game);
}

static void test_belts_and_movers_and_valves_are_heard_and_valves_puff(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    Workshop *w = &game.workshop;
    CHECK(belts_lay(&w->belts, &game.map, 12, 4, 8, 1, 40.0f, false));
    Belt *belt = &w->belts.items[0];
    belt->events = BELT_EVENT_HALT;
    CHECK(heard(&sfx, &game, SOUND_BELT_HALT) == 1 && heard(&sfx, &game, SOUND_BELT_FLIP) == 0);
    belt->events = BELT_EVENT_FLIP;
    CHECK(heard(&sfx, &game, SOUND_BELT_FLIP) == 1 && heard(&sfx, &game, SOUND_BELT_HALT) == 0);
    belt->events = 0;
    CHECK(heard(&sfx, &game, SOUND_BELT_FLIP) == 0);

    CHECK(movers_add(&w->movers, MOVER_CATWALK, (Vec2){ NEAR_X, FLOOR_Y - 32.0f }, (Vec2){ NEAR_X + 64.0f, FLOOR_Y - 32.0f }, 48.0f, 0.0f));
    w->movers.items[0].events = MOVER_EVENT_REVERSE;
    CHECK(heard(&sfx, &game, SOUND_MOVER_CLUNK) == 1);
    w->movers.items[0].events = 0;
    CHECK(heard(&sfx, &game, SOUND_MOVER_CLUNK) == 0);

    CHECK(valves_add(&w->valves, (Vec2){ NEAR_X, FLOOR_Y - 16.0f }, 0, false));
    CHECK(made(&fx, &game) == 0);
    w->valves.items[0].events = VALVE_EVENT_TURN;
    CHECK(heard(&sfx, &game, SOUND_VALVE_TURN) == 1);
    CHECK(made(&fx, &game) >= 8);
    w->valves.items[0].events = 0;
    CHECK(heard(&sfx, &game, SOUND_VALVE_TURN) == 0 && made(&fx, &game) == 0);
    game_free(&game);
}

static void test_vents_hiss_burst_and_wisp_by_their_cycle_and_a_clock_cuckoos(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    Workshop *w = &game.workshop;
    CHECK(steams_add(&w->steams, (Vec2){ NEAR_X, FLOOR_Y }, 0.0f, false));
    Steam *steam = &w->steams.items[0];
    bool puffed[STEAM_SHUT + 1] = { false };
    for (int shut = 0; shut < 2; shut++) {
        steam->shut = shut ? 1.0f : 0.0f;
        for (int tick = 0; tick < 600; tick++) {                                      /* round the whole cycle, a tick at a time */
            steam->phase = (float)tick * TICK_DT;
            if (made(&fx, &game) > 0) {
                puffed[steam_state(steam)] = true;
            }
        }
    }
    CHECK(puffed[STEAM_HISS] && puffed[STEAM_BURST] && puffed[STEAM_SHUT]);
    steam->shut = 0.0f;
    steam->phase = 0.0f;
    steam->events = STEAM_EVENT_HISS;
    CHECK(heard(&sfx, &game, SOUND_STEAM_HISS) == 1 && heard(&sfx, &game, SOUND_CUCKOO) == 0);
    steam->clock = true;
    CHECK(heard(&sfx, &game, SOUND_STEAM_HISS) == 1 && heard(&sfx, &game, SOUND_CUCKOO) == 1);
    steam->events = STEAM_EVENT_BURST;
    CHECK(heard(&sfx, &game, SOUND_STEAM_BURST) == 1 && heard(&sfx, &game, SOUND_STEAM_HISS) == 0);
    steam->events = 0;
    CHECK(heard(&sfx, &game, SOUND_STEAM_BURST) == 0);
    game_free(&game);
}

static void test_a_press_warns_slams_and_rises_with_its_own_sounds_and_sparks(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    Workshop *w = &game.workshop;
    CHECK(presses_add(&w->presses, (Vec2){ NEAR_X, FLOOR_Y }, 0.0f));
    Press *press = &w->presses.items[0];
    press->events = PRESS_EVENT_WARN;
    CHECK(heard(&sfx, &game, SOUND_PRESS_WARN) == 1 && made(&fx, &game) >= 3);
    press->events = PRESS_EVENT_SLAM;
    CHECK(heard(&sfx, &game, SOUND_PRESS_SLAM) == 1 && made(&fx, &game) >= 8);        /* sparks and a cloud of dust */
    press->events = PRESS_EVENT_RISE;
    CHECK(heard(&sfx, &game, SOUND_PRESS_RISE) == 1);
    press->events = 0;
    CHECK(heard(&sfx, &game, SOUND_PRESS_RISE) == 0 && made(&fx, &game) == 0);
    game_free(&game);
}

static void test_a_chute_drop_and_a_popped_toy_are_heard_and_thrown_as_plastic(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    RollerField *rollers = &game.workshop.rollers;
    CHECK(rollers_add_chute(rollers, (Vec2){ NEAR_X, 8.0f * (float)TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(rollers, 0, 1u));
    rollers->chutes[0].events = 0;
    rollers->items[0].events = 0;
    rollers->items[0].body.pos = (Vec2){ NEAR_X + 40.0f, FLOOR_Y - 12.0f };
    rollers->chutes[0].events = CHUTE_EVENT_DROP;
    CHECK(heard(&sfx, &game, SOUND_ROLLER_DROP) == 1 && made(&fx, &game) >= 3);
    rollers->chutes[0].events = 0;
    rollers->items[0].events = ROLLER_EVENT_POP;
    CHECK(heard(&sfx, &game, SOUND_ROLLER_POP) == 1 && made(&fx, &game) >= 8);
    rollers->items[0].events = 0;
    CHECK(heard(&sfx, &game, SOUND_ROLLER_POP) == 0 && made(&fx, &game) == 0);
    game_free(&game);
}

static void test_a_soldier_steps_topples_and_clangs_and_freezes_and_thaws(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    TrundlerField *soldiers = &game.workshop.trundlers;
    CHECK(trundlers_add(soldiers, (Vec2){ NEAR_X, FLOOR_Y }, FACING_RIGHT, 1u));
    Trundler *t = &soldiers->items[0];
    t->events = TRUNDLER_EVENT_STEP;
    CHECK(heard(&sfx, &game, SOUND_TRUNDLER_STEP) == 1);
    t->events = TRUNDLER_EVENT_STOMPED;
    CHECK(heard(&sfx, &game, SOUND_TRUNDLER_TOPPLE) == 1 && made(&fx, &game) >= 10);
    t->events = TRUNDLER_EVENT_STRUCK;
    CHECK(heard(&sfx, &game, SOUND_TRUNDLER_CLANG) == 1 && made(&fx, &game) >= 12);
    t->events = TRUNDLER_EVENT_FROZEN;
    CHECK(made(&fx, &game) >= 10);
    t->events = TRUNDLER_EVENT_THAWED;
    CHECK(made(&fx, &game) >= 10);
    for (int coat = 0; coat < TRUNDLER_COATS; coat++) {                               /* every coat has its own flecks (a coat past the table read garbage colours: found by the coverage build) */
        t->coat = coat;
        t->events = TRUNDLER_EVENT_STRUCK | TRUNDLER_EVENT_STOMPED;
        CHECK(made(&fx, &game) >= 12);
        for (int i = 0; i < FX_MAX_PARTICLES; i++) {
            CHECK(!fx.particles[i].active || (int)fx.particles[i].tint >= 0);
            CHECK(!fx.particles[i].active || fx.particles[i].tint < TINT_COUNT);
        }
    }
    t->events = 0;
    CHECK(heard(&sfx, &game, SOUND_TRUNDLER_CLANG) == 0 && made(&fx, &game) == 0);
    game_free(&game);
}

static void test_a_jack_in_the_box_rattles_bursts_is_struck_and_shuts_each_with_a_sound(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    JumperField *jumpers = &game.workshop.jumpers;
    CHECK(jumpers_add(jumpers, (Vec2){ NEAR_X, FLOOR_Y }, 1u));
    Jumper *j = &jumpers->items[0];
    j->events = JUMPER_EVENT_RATTLE;
    CHECK(heard(&sfx, &game, SOUND_JUMPER_RATTLE) == 1);
    j->events = JUMPER_EVENT_BURST;
    CHECK(heard(&sfx, &game, SOUND_JUMPER_BURST) == 1 && made(&fx, &game) >= 10);
    j->events = JUMPER_EVENT_STRUCK;
    CHECK(heard(&sfx, &game, SOUND_JUMPER_HIT) == 1 && made(&fx, &game) >= 14);
    j->events = JUMPER_EVENT_CLOSE;
    CHECK(heard(&sfx, &game, SOUND_JUMPER_CLOSE) == 1);
    j->events = JUMPER_EVENT_FROZEN;
    CHECK(made(&fx, &game) >= 10);
    j->events = JUMPER_EVENT_THAWED;
    CHECK(made(&fx, &game) >= 10);
    j->events = 0;
    CHECK(heard(&sfx, &game, SOUND_JUMPER_CLOSE) == 0 && made(&fx, &game) == 0);
    game_free(&game);
}

static void test_a_locomotive_whistles_charges_sparks_arrives_and_takes_blows(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    ChuggerField *chuggers = &game.workshop.chuggers;
    CHECK(chuggers_add(chuggers, NEAR_X, FLOOR_Y, FACING_RIGHT, 1u));
    Chugger *c = &chuggers->items[0];
    c->events = 0;
    c->state = CHUGGER_WHISTLING;
    c->timer = 0.0f;
    CHECK(made(&fx, &game) >= 1);                                                     /* a puff from the stack as it whistles */
    c->timer = TICK_DT;
    CHECK(made(&fx, &game) == 0);                                                     /* (one tick in four) */
    c->state = CHUGGER_CHARGING;
    c->travelled = 0.0f;
    CHECK(made(&fx, &game) >= 1);
    c->events = CHUGGER_EVENT_SPARK;
    CHECK(made(&fx, &game) >= 3);
    c->state = CHUGGER_IDLE;
    c->events = CHUGGER_EVENT_WHISTLE;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_WHISTLE) == 1);
    c->events = CHUGGER_EVENT_CHARGE;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_CHARGE) == 1);
    c->events = CHUGGER_EVENT_ARRIVE;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_ARRIVE) == 1);
    c->events = CHUGGER_EVENT_HIT;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_HIT) == 1 && heard(&sfx, &game, SOUND_CHUGGER_DOWN) == 0 && made(&fx, &game) >= 18);
    c->state = CHUGGER_DOWN;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_DOWN) == 1 && heard(&sfx, &game, SOUND_CHUGGER_HIT) == 0);
    c->state = CHUGGER_IDLE;
    c->events = CHUGGER_EVENT_CLANK;
    CHECK(heard(&sfx, &game, SOUND_CHUGGER_CLANK) == 1 && made(&fx, &game) >= 3);
    c->events = CHUGGER_EVENT_FROZEN;
    CHECK(made(&fx, &game) >= 10);
    c->events = CHUGGER_EVENT_THAWED;
    CHECK(made(&fx, &game) >= 10);
    c->events = 0;
    CHECK(made(&fx, &game) == 0);
    game_free(&game);
}

static void test_the_yoyo_is_heard_at_each_verb_and_glints_while_it_strikes(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    game.yoyo = (Yoyo){ .state = YOYO_HELD, .pos = { NEAR_X, FLOOR_Y - 20.0f }, .hand = { NEAR_X, FLOOR_Y - 20.0f }, .dir = 1 };
    game.yoyo.events = YOYO_EVENT_THROW;
    CHECK(heard(&sfx, &game, SOUND_YOYO_THROW) == 1);
    game.yoyo.events = YOYO_EVENT_SPIN;
    CHECK(heard(&sfx, &game, SOUND_YOYO_SPIN) == 1);
    game.yoyo.events = YOYO_EVENT_CATCH;
    CHECK(heard(&sfx, &game, SOUND_YOYO_CATCH) == 1);
    game.yoyo.events = YOYO_EVENT_HIT;
    CHECK(heard(&sfx, &game, SOUND_YOYO_HIT) == 1 && made(&fx, &game) >= 6);
    game.yoyo.events = 0;
    CHECK(heard(&sfx, &game, SOUND_YOYO_HIT) == 0 && made(&fx, &game) == 0);
    game.yoyo.state = YOYO_OUT;                                                       /* out, it glints now and then */
    int glints = 0;
    for (int tick = 0; tick < 6; tick++) {
        game.level_ticks = tick;
        glints += made(&fx, &game) > 0 ? 1 : 0;
    }
    CHECK(glints == 2);
    game_free(&game);
}

static void test_the_machinery_winds_down_once_at_the_clear_and_only_in_the_workshop(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    quiet_workshop(&game, &fx, &sfx);
    game.clear_ticks = 0;
    CHECK(heard(&sfx, &game, SOUND_WORKSHOP_WIND_DOWN) == 0);
    game.clear_ticks = 1;
    CHECK(heard(&sfx, &game, SOUND_WORKSHOP_WIND_DOWN) == 1);
    game.clear_ticks = 2;
    CHECK(heard(&sfx, &game, SOUND_WORKSHOP_WIND_DOWN) == 0);
    game.clear_ticks = 1;
    game.params.theme = LEVEL_THEME_FOREST;
    CHECK(heard(&sfx, &game, SOUND_WORKSHOP_WIND_DOWN) == 0);
    game_free(&game);
}

void test_workshop_presentation(void)
{
    test_a_quiet_workshop_makes_and_plays_nothing();
    test_belts_and_movers_and_valves_are_heard_and_valves_puff();
    test_vents_hiss_burst_and_wisp_by_their_cycle_and_a_clock_cuckoos();
    test_a_press_warns_slams_and_rises_with_its_own_sounds_and_sparks();
    test_a_chute_drop_and_a_popped_toy_are_heard_and_thrown_as_plastic();
    test_a_soldier_steps_topples_and_clangs_and_freezes_and_thaws();
    test_a_jack_in_the_box_rattles_bursts_is_struck_and_shuts_each_with_a_sound();
    test_a_locomotive_whistles_charges_sparks_arrives_and_takes_blows();
    test_the_yoyo_is_heard_at_each_verb_and_glints_while_it_strikes();
    test_the_machinery_winds_down_once_at_the_clear_and_only_in_the_workshop();
}
