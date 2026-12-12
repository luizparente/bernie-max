/*
 * test_village_presentation.c - What Gingerbread Village looks and sounds like (presentation/fx_syrup, fx_grunts, fx_snipers, fx_crushers and
 * sound/sfx_syrup, sfx_grunts, sfx_snipers, sfx_crushers, sfx_ice for the freeze): each event of a creature or of the syrup is answered by
 * particles and by its own sound, and nothing is answered when nothing happened.
 */
#include <string.h>

#include "core/config.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/stage.h"
#include "world/game_syrup.h"
#include "test.h"

#define VIEW_W 480

static void village_game(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    game->lantern_item.active = false;                                  /* (its box's sparkles are not the syrup's) */
    for (int col = 0; col < game->map.cols; col++) {                    /* no pit to bubble: a quiet scene */
        for (int row = 0; row < game->map.rows; row++) {
            if (tilemap_get(&game->map, col, row) == TILE_PRESENT) {
                tilemap_set(&game->map, col, row, TILE_EMPTY);             /* (a present's sparkle is not the syrup's) */
            }
        }
        for (int row = game->map.rows - 2; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, TILE_GROUND);
        }
    }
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

static int made(Fx *fx, const Game *game)
{
    memset(fx->particles, 0, sizeof fx->particles);
    fx_update(fx, game);
    return live(fx);
}

static void test_a_fall_into_the_syrup_splashes_plops_and_the_pits_bubble(void)
{
    Game game;
    Fx fx;
    Sfx sfx;
    village_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    game.camera.x = 0.0f;
    CHECK(made(&fx, &game) == 0);                                       /* no pit in view, nothing happened: nothing is thrown */
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    game.syrup_falls = 1;
    game.syrup_x = 120.0f;
    CHECK(made(&fx, &game) > 20 && fx.last_syrup_falls == 1);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_SYRUP_PLOP) == 1);
    CHECK(made(&fx, &game) == 0);                                       /* only the rise is a splash, not the count */
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_SYRUP_PLOP) == 0);
    /* A pit in view: it bubbles now and then, and is heard doing it. */
    const int first = (int)(game.camera.x / (float)TILE_SIZE);
    for (int col = first + 2; col < first + 12; col++) {
        tilemap_set(&game.map, col, game.map.rows - 1, TILE_EMPTY);
        tilemap_set(&game.map, col, game.map.rows - 2, TILE_EMPTY);
    }
    CHECK(syrup_in_column(&game.map, first + 5));
    int seen = 0;
    int bubbles = 0;
    for (int tick = 0; tick < 1500; tick++) {
        seen += made(&fx, &game) > 0;
        sfx_update(&sfx, &game);
        bubbles += heard(&sfx, SOUND_SYRUP_BUBBLE);
    }
    CHECK(seen > 5 && bubbles > 5);
    /* Another stage's pits do not bubble syrup. */
    game.params.theme = LEVEL_THEME_FOREST;
    seen = 0;
    bubbles = 0;
    for (int tick = 0; tick < 600; tick++) {
        seen += made(&fx, &game) > 0;
        sfx_update(&sfx, &game);
        bubbles += heard(&sfx, SOUND_SYRUP_BUBBLE);
    }
    CHECK(seen == 0 && bubbles == 0);
    game_free(&game);
}

static void test_a_grunt_answers_each_of_its_events_with_a_look_and_a_sound(void)
{
    static const struct { unsigned event; SoundId sound; bool looks; } k_events[] = {
        { GRUNT_EVENT_STEP, SOUND_GRUNT_WOBBLE, false },    { GRUNT_EVENT_STOMPED, SOUND_GRUNT_SQUISH, true },
        { GRUNT_EVENT_STRUCK, SOUND_GRUNT_POP, true },      { GRUNT_EVENT_FROZEN, SOUND_ICE_FREEZE, true },
        { GRUNT_EVENT_THAWED, SOUND_ICE_THAW, true },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    village_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(grunts_add(&game.grunts, (Vec2){ 100.0f, 160.0f }, FACING_RIGHT, 3u));
    Grunt *grunt = &game.grunts.items[0];
    grunt->events = 0;
    CHECK(made(&fx, &game) == 0);
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        grunt->events = (uint8_t)k_events[i].event;
        CHECK((made(&fx, &game) > 0) == k_events[i].looks);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    game_free(&game);
}

static void test_a_sniper_and_its_blobs_answer_each_event_with_a_look_and_a_sound(void)
{
    static const struct { unsigned event; SoundId sound; bool looks; } k_events[] = {
        { SNIPER_EVENT_FIRE, SOUND_SNIPER_FIRE, true },     { SNIPER_EVENT_CRUMBLED, SOUND_SNIPER_CRUMBLE, true },
        { SNIPER_EVENT_FROZEN, SOUND_ICE_FREEZE, true },    { SNIPER_EVENT_THAWED, SOUND_ICE_THAW, true },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    village_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(snipers_add(&game.snipers, (Vec2){ 100.0f, 120.0f }, FACING_LEFT, 5u));
    Sniper *sniper = &game.snipers.items[0];
    sniper->events = 0;
    CHECK(made(&fx, &game) == 0);
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        sniper->events = (uint8_t)k_events[i].event;
        CHECK((made(&fx, &game) > 0) == k_events[i].looks);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    sniper->events = 0;
    IcingBlob *blob = &game.snipers.blobs[0];
    blob->pos = (Vec2){ 140.0f, 150.0f };
    blob->events = BLOB_EVENT_SPLAT;
    CHECK(made(&fx, &game) > 0);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_BLOB_SPLAT) == 1 && heard(&sfx, SOUND_BLOB_STICK) == 0);
    blob->events = BLOB_EVENT_STUCK;
    CHECK(made(&fx, &game) > 0);
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_BLOB_STICK) == 1 && heard(&sfx, SOUND_BLOB_SPLAT) == 0);
    game_free(&game);
}

static void test_a_crusher_answers_each_event_with_a_look_and_a_sound(void)
{
    static const struct { unsigned event; SoundId sound; bool looks; } k_events[] = {
        { CRUSHER_EVENT_HOP, SOUND_CRUSHER_HOP, false },    { CRUSHER_EVENT_LAND, SOUND_CRUSHER_LAND, true },
        { CRUSHER_EVENT_HIT, SOUND_CRUSHER_HIT, true },     { CRUSHER_EVENT_BROKEN, SOUND_CRUSHER_BREAK, true },
        { CRUSHER_EVENT_FROZEN, SOUND_ICE_FREEZE, true },   { CRUSHER_EVENT_THAWED, SOUND_ICE_THAW, true },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    village_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(crushers_add(&game.crushers, (Vec2){ 100.0f, 160.0f }, FACING_RIGHT));
    Crusher *crusher = &game.crushers.items[0];
    CHECK(made(&fx, &game) == 0);
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);
    int broken = 0;
    int hit = 0;
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        crusher->events = (uint8_t)k_events[i].event;
        const int looks = made(&fx, &game);
        CHECK((looks > 0) == k_events[i].looks);
        broken = k_events[i].event == CRUSHER_EVENT_BROKEN ? looks : broken;
        hit = k_events[i].event == CRUSHER_EVENT_HIT ? looks : hit;
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    CHECK(broken > hit);                                                /* breaking is the biggest of them */
    game_free(&game);
}

void test_village_presentation(void)
{
    test_a_fall_into_the_syrup_splashes_plops_and_the_pits_bubble();
    test_a_grunt_answers_each_of_its_events_with_a_look_and_a_sound();
    test_a_sniper_and_its_blobs_answer_each_event_with_a_look_and_a_sound();
    test_a_crusher_answers_each_event_with_a_look_and_a_sound();
}
