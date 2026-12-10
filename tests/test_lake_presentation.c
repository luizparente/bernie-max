/*
 * test_lake_presentation.c - What the lake looks and sounds like (presentation/fx_thin_ice, fx_water, fx_sealions, fx_gulls, fx_frozen and
 * sound/sfx_ice, sfx_gulls, sfx_sealions): each event of the game is answered by particles and by the sound that goes with it, and
 * nothing is answered when nothing happened.
 */
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/gull.h"
#include "npc/penguin.h"
#include "items/icy_sword.h"
#include "npc/sealion.h"
#include "presentation/fx.h"
#include "presentation/fx_flakes.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/stage.h"
#include "world/thin_ice.h"
#include "test.h"

#define VIEW_W 480

static void lake_game(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "glimmer-lake")), 11u));
    gulls_clear(&game->gulls);
    sealions_clear(&game->sealions);
    bats_clear(&game->bats);
    burrowers_clear(&game->burrowers);
    penguins_clear(&game->penguins);
    game->thin_ice.count = 0;
}

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

/* Particles made by one look at the game as it is now. */
static int made(Fx *fx, const Game *game)
{
    memset(fx->particles, 0, sizeof fx->particles);
    fx_update(fx, game);
    return live(fx);
}

static void test_thin_ice_answers_a_step_a_crack_and_the_break(void)
{
    Game game;
    Fx fx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    game.thin_ice.count = 1;
    game.thin_ice.items[0] = (ThinPatch){ .col = 10, .cols = 3, .clock = -1.0f };
    CHECK(made(&fx, &game) == 0);                                       /* nothing happened: nothing is thrown */
    game.thin_ice.items[0].events = THIN_ICE_EVENT_STEP;
    CHECK(made(&fx, &game) > 0);
    game.thin_ice.items[0].events = THIN_ICE_EVENT_CRACK;
    const int crack = made(&fx, &game);
    CHECK(crack > 3);
    game.thin_ice.items[0].events = THIN_ICE_EVENT_BREAK;
    CHECK(made(&fx, &game) > crack);                                    /* the break is the biggest: shards and a fountain of water */
    game_free(&game);
}

static void test_a_fall_into_the_water_splashes_and_the_holes_bubble(void)
{
    Game game;
    Fx fx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    CHECK(made(&fx, &game) == 0);
    game.water_falls = 1;
    game.water_x = 120.0f;
    CHECK(made(&fx, &game) > 10);
    CHECK(fx.last_water_falls == 1);
    CHECK(made(&fx, &game) == 0);                                       /* only the rise is a splash, not the count */
    /* A hole in view: bubbles rise from it now and then (with none in view nothing does: the checks above). */
    const int first = (int)(game.camera.x / (float)TILE_SIZE);
    for (int col = first; col < first + 10; col++) {
        tilemap_set(&game.map, col, game.map.rows - 1, TILE_EMPTY);
        tilemap_set(&game.map, col, game.map.rows - 2, TILE_EMPTY);
    }
    int bubbles = 0;
    for (int tick = 0; tick < 400; tick++) {
        memset(fx.particles, 0, sizeof fx.particles);
        fx_update(&fx, &game);
        bubbles += live(&fx) > 0;
    }
    CHECK(bubbles > 5);
    game_free(&game);
}

static void test_every_sealion_event_is_answered_by_a_look_and_a_sound(void)
{
    static const struct { unsigned event; SoundId sound; } k_events[] = {
        { SEALION_EVENT_SNORE, SOUND_SEALION_SNORE },       { SEALION_EVENT_ROAR, SOUND_SEALION_ROAR },
        { SEALION_EVENT_STEP, SOUND_SEALION_STEP },         { SEALION_EVENT_STRUCK, SOUND_SEALION_HIT },
        { SEALION_EVENT_WARN, SOUND_SEALION_WARN },         { SEALION_EVENT_BURST, SOUND_ICE_BREAKTHROUGH },
        { SEALION_EVENT_SPLASH, SOUND_WATER_SPLASH },       { SEALION_EVENT_LAND, SOUND_SEALION_STEP },
        { SEALION_EVENT_FROZEN, SOUND_ICE_FREEZE },         { SEALION_EVENT_THAWED, SOUND_ICE_THAW },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    const float floor_y = (float)((game.map.rows - 2) * TILE_SIZE);
    CHECK(sealions_add_sleeper(&game.sealions, (Vec2){ 100.0f, floor_y - 34.0f }, 5u) == 0);
    Sealion *s = &game.sealions.items[0];
    s->home = (Vec2){ 110.0f, floor_y };
    CHECK(made(&fx, &game) == 0);
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        s->events = k_events[i].event;
        CHECK(made(&fx, &game) > 0);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    game_free(&game);
}

static void test_gulls_answer_notice_flap_peck_blow_freeze_and_thaw(void)
{
    static const struct { unsigned event; SoundId sound; bool looks; } k_events[] = {
        { GULL_EVENT_NOTICE, SOUND_GULL_SCREECH, true }, { GULL_EVENT_FLAP, SOUND_GULL_FLAP, false },
        { GULL_EVENT_PECK, SOUND_GULL_PECK, false },     { GULL_EVENT_STRUCK, SOUND_GULL_HIT, true },
        { GULL_EVENT_FROZEN, SOUND_ICE_FREEZE, true },   { GULL_EVENT_THAWED, SOUND_ICE_THAW, true },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(gulls_add(&game.gulls, (Vec2){ 100.0f, 60.0f }, 3u));
    Gull *gull = &game.gulls.items[0];
    CHECK(made(&fx, &game) == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        gull->events = (uint8_t)k_events[i].event;
        CHECK((made(&fx, &game) > 0) == k_events[i].looks);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    game_free(&game);
}

static void test_frozen_and_thawed_foes_of_every_kind_sparkle_and_drip(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    const float floor_y = (float)((game.map.rows - 2) * TILE_SIZE);
    const int p = penguins_add(&game.penguins, (Vec2){ 100.0f, floor_y }, 1, FACING_LEFT);
    CHECK(p >= 0 && bats_add(&game.bats, (Vec2){ 120.0f, 40.0f }, 3u) && burrowers_add(&game.burrowers, (Vec2){ 140.0f, floor_y }, 4u));
    for (int pass = 0; pass < 2; pass++) {
        const bool frozen = pass == 0;
        game.penguins.items[p].events = frozen ? PENGUIN_EVENT_FROZEN : PENGUIN_EVENT_THAWED;
        game.bats.items[0].events = frozen ? BAT_EVENT_FROZEN : BAT_EVENT_THAWED;
        game.burrowers.items[0].events = frozen ? BURROWER_EVENT_FROZEN : BURROWER_EVENT_THAWED;
        CHECK(made(&fx, &game) >= 30);                              /* three creatures' worth */
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, frozen ? SOUND_ICE_FREEZE : SOUND_ICE_THAW) >= 3);
    }
    game_free(&game);
}

static void test_the_thin_ice_and_the_water_are_heard(void)
{
    Game game;
    Sfx sfx;
    lake_game(&game);
    sfx_init(&sfx, 1);
    game.thin_ice.count = 1;
    game.thin_ice.items[0] = (ThinPatch){ .col = 5, .cols = 3, .clock = -1.0f };
    game.thin_ice.items[0].events = THIN_ICE_EVENT_CRACK;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ICE_CRACK) == 1);
    game.thin_ice.items[0].events = THIN_ICE_EVENT_BREAK;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ICE_BREAK) == 1);
    game.thin_ice.items[0].events = THIN_ICE_EVENT_BREAK | THIN_ICE_EVENT_SHATTER;           /* from below: the breach's own crash covers it */
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ICE_BREAK) == 0);
    game.thin_ice.items[0].events = 0;
    game.water_falls = 1;
    game.water_x = 90.0f;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_WATER_SPLASH) == 1);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_WATER_SPLASH) == 0);                    /* once for the fall */
    game_free(&game);
}

static void test_taking_the_icy_sword_has_its_own_chime(void)
{
    Game game;
    Sfx sfx;
    lake_game(&game);
    sfx_init(&sfx, 1);
    canes_clear(&game.canes);                                       /* (the level has its own sword) */
    CHECK(canes_plant(&game.canes, (Vec2){ 100.0f, 100.0f }, true, 0.0f, ICY_SWORD_HITS, -1) >= 0);
    CHECK(canes_plant(&game.canes, (Vec2){ 140.0f, 100.0f }, true, 0.0f, 0, -1) >= 0);
    sfx_update(&sfx, &game);
    game.canes.items[0].active = false;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ICY_SWORD_PICKUP) == 1 && heard(&sfx, SOUND_PICKUP) == 0);
    game.canes.items[1].active = false;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_PICKUP) == 1 && heard(&sfx, SOUND_ICY_SWORD_PICKUP) == 0);
    game_free(&game);
}

static void test_the_lake_has_a_snowstorm_and_other_places_a_calm_sky(void)
{
    Game game;
    Fx fx;
    lake_game(&game);
    fx_init(&fx, VIEW_W, 3);
    const int calm = fx.flake_count;
    CHECK(calm > 0 && fx.storm == 0.0f);
    for (int tick = 0; tick < 4 * TICKS_PER_SECOND; tick++) {
        fx_update(&fx, &game);
    }
    CHECK(fx.storm == 1.0f);
    CHECK(fx.flake_count == calm * FLAKE_STORM_GAIN);                   /* six times the flakes... */
    CHECK(fx.flake_count <= FX_MAX_FLAKES);
    const float x0 = fx.flakes[0].x;
    fx_update(&fx, &game);
    CHECK(fx.flakes[0].x - x0 > 0.0f || fx.flakes[0].x < x0);           /* ...and they move */
    game.params.theme = LEVEL_THEME_FOREST;                             /* leaving the lake: the storm dies down */
    for (int tick = 0; tick < 4 * TICKS_PER_SECOND; tick++) {
        fx_update(&fx, &game);
    }
    CHECK(fx.storm == 0.0f && fx.flake_count == calm);
    game_free(&game);
}

static void test_the_icy_sword_has_its_own_swing_sound(void)
{
    Game game;
    Sfx sfx;
    Input input = { 0, 0, 0 };
    lake_game(&game);
    sfx_init(&sfx, 1);
    for (int tick = 0; tick < 30; tick++) {                         /* land */
        input_update(&input, 0);
        game_update(&game, &input);
        sfx_update(&sfx, &game);
    }
    int punch = 0;
    int swing = 0;
    for (int pass = 0; pass < 2; pass++) {
        game.player.sword_hits = pass == 0 ? 0 : ICY_SWORD_HITS;
        for (int tick = 0; tick < 40; tick++) {
            input_update(&input, tick == 0 ? BUTTON_PUNCH : 0);
            game_update(&game, &input);
            sfx_update(&sfx, &game);
            punch += heard(&sfx, SOUND_PUNCH);
            swing += heard(&sfx, SOUND_ICY_SWORD_SWING);
        }
        CHECK(pass == 0 ? (punch == 1 && swing == 0) : (punch == 1 && swing == 1));
    }
    game_free(&game);
}

void test_lake_presentation(void)
{
    test_the_icy_sword_has_its_own_swing_sound();
    test_the_lake_has_a_snowstorm_and_other_places_a_calm_sky();
    test_thin_ice_answers_a_step_a_crack_and_the_break();
    test_a_fall_into_the_water_splashes_and_the_holes_bubble();
    test_every_sealion_event_is_answered_by_a_look_and_a_sound();
    test_gulls_answer_notice_flap_peck_blow_freeze_and_thaw();
    test_frozen_and_thawed_foes_of_every_kind_sparkle_and_drip();
    test_the_thin_ice_and_the_water_are_heard();
    test_taking_the_icy_sword_has_its_own_chime();
}
