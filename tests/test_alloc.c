/*
 * test_alloc.c - Every allocation of the game's engine, failed in turn.
 *
 * A game that cannot get memory must say so (false, an empty result) and leave
 * nothing behind: each function that allocates is run under alloc_sweep()
 * (alloc_fault.h), once per allocation it makes, and the sanitizer run proves
 * that nothing leaks. Where a failure has a visible effect it is checked here;
 * the places that fall back on something else (the next level) are tested where
 * they live.
 */
#include <stdint.h>
#include <string.h>

#include "alloc_fault.h"
#include "core/config.h"
#include "sound/music.h"
#include "sound/music_tracks.h"
#include "sound/synth.h"
#include "test.h"
#include "ui/menu.h"
#include "ui/title.h"
#include "ui/worldmap.h"
#include "world/game.h"
#include "world/levels.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/tilemap.h"
#include "world/worlds.h"

#define VIEW_W 480

static void tilemap_body(void *arg, int failed)
{
    const int from_ascii = *(const int *)arg;
    static const char *const rows[] = { "....", "....", "####" };
    TileMap map;
    const bool ok = from_ascii ? tilemap_load_ascii(&map, rows, 3, NULL)
                               : tilemap_init(&map, 40, 14);
    CHECK(ok == !failed);
    if (ok) {
        tilemap_free(&map);
    } else {
        CHECK(map.tiles == NULL);
    }
}

static void test_a_map_that_cannot_be_allocated_is_refused(void)
{
    for (int from_ascii = 0; from_ascii < 2; from_ascii++) {
        CHECK(alloc_sweep(tilemap_body, &from_ascii, 0) == 1);
    }
}

static void room_body(void *arg, int failed)
{
    (void)arg;
    TileMap map;
    Vec2 spawn;
    const bool ok = levels_load_test_room(&map, &spawn, 40);
    CHECK(ok == !failed);
    if (ok) {
        tilemap_free(&map);
    }
}

static void test_the_test_room_gives_up_cleanly(void)
{
    CHECK(alloc_sweep(room_body, NULL, 0) >= 2);
}

static void game_body(void *arg, int failed)
{
    const int kind = *(const int *)arg;
    Game game;
    bool ok = false;
    const LevelParams params = level_params_for_difficulty(0.5f);
    if (kind == 0) {
        ok = game_init(&game, VIEW_W, 5, &params);
    } else if (kind == 1) {
        ok = game_init_test_room(&game, VIEW_W);
    } else if (kind == 3) {
        ok = game_init_room(&game, VIEW_W, HOUSE_LIVING_ROOM);
    } else if (kind == 4) {                                         /* Glacier Slide: the whole course is one allocation */
        const StageList list = stage_list();
        ok = game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "glacier-slide")), 5);
    } else {
        const StageList list = stage_list();
        ok = game_init_stage(&game, VIEW_W, stage_at(&list, 0), 5);
    }
    CHECK(ok == !failed);
    if (ok) {
        game_free(&game);
    }
}

static void test_a_game_that_cannot_be_built_is_refused_whole(void)
{
    for (int kind = 0; kind < 5; kind++) {
        CHECK(alloc_sweep(game_body, &kind, 0) >= 1);
    }
    Game game;
    game_init_blank(&game, VIEW_W, NULL, (Vec2){ 0.0f, 0.0f });    /* no map: a world with no tiles */
    CHECK(game.map.tiles == NULL);
    game_free(&game);
    game_init_blank(NULL, VIEW_W, NULL, (Vec2){ 0.0f, 0.0f });     /* and no game: nothing happens */
}

static void menu_body(void *arg, int failed)
{
    (void)arg;
    Menu menu;
    const bool ok = menu_init(&menu, VIEW_W, 3);
    CHECK(ok == !failed);
    if (ok) {
        menu_free(&menu);
    }
}

static void test_a_menu_that_cannot_be_built_is_refused(void)
{
    CHECK(alloc_sweep(menu_body, NULL, 0) >= 1);
}

static void worldmap_body(void *arg, int failed)
{
    (void)arg;
    const StageList list = stage_list();
    Progress progress;
    progress_init(&progress);
    WorldMap map;
    const bool ok = worldmap_init(&map, world_get(0), &list, &progress, VIEW_W);
    CHECK(ok == !failed);
    if (ok) {
        worldmap_free(&map);
    }
}

static void test_a_map_screen_that_cannot_be_built_is_refused(void)
{
    CHECK(alloc_sweep(worldmap_body, NULL, 0) >= 1);
}

static void title_body(void *arg, int failed)
{
    (void)arg;
    Title title;
    const bool ok = title_build(&title, 60);
    CHECK(ok == !failed);
    if (ok) {
        title_free(&title);
    }
}

static void test_a_title_that_cannot_be_painted_is_refused(void)
{
    CHECK(alloc_sweep(title_body, NULL, 0) >= 1);
}

static void synth_body(void *arg, int failed)
{
    const SoundId id = *(const SoundId *)arg;
    Sample sample;
    const bool ok = synth_render(id, &sample);
    CHECK(ok == !failed);
    if (ok) {
        sample_free(&sample);
    }
}

static void test_a_sound_that_cannot_be_rendered_is_refused(void)
{
    SoundId id = (SoundId)0;
    CHECK(alloc_sweep(synth_body, &id, 0) == 2);
}

static void music_body(void *arg, int failed)
{
    const unsigned layers = *(const unsigned *)arg;
    Music music;
    const bool ok = music_render_layers(layers, &music);
    CHECK(ok || failed);                                /* only a failure may refuse (a reverb that cannot be had is left out) */
    if (ok) {
        music_free(&music);
    }
}

static void test_a_soundtrack_that_cannot_be_rendered_is_refused(void)
{
    unsigned layers = 0;                                /* silence: the plumbing alone */
    CHECK(alloc_sweep(music_body, &layers, 0) >= 5);
    layers = MUSIC_LAYER_PERCUSSION;                    /* drum, shakers, sleigh bells: the tones */
    CHECK(alloc_sweep(music_body, &layers, 0) >= 10);
}

static void track_body(void *arg, int failed)
{
    const MusicTrack track = *(const MusicTrack *)arg;
    Music music;
    const bool ok = music_track_render(track, &music);
    CHECK(ok || failed);
    CHECK(ok || (music.data == NULL && music.frames == 0));
    if (ok) {
        music_free(&music);
    }
}

static void test_a_new_soundtrack_that_cannot_be_rendered_is_refused(void)
{
    /* the bus, the buffers and the first tones of each track (each failure renders the track's score once more) */
    for (MusicTrack track = MUSIC_TRACK_MAP; track < MUSIC_TRACK_COUNT; track++) {
        CHECK(alloc_sweep(track_body, &track, 16) >= 10);       /* (the mine's sparse tracks make 15: every one of them is failed in turn) */
    }
}

void test_alloc(void)
{
    test_a_map_that_cannot_be_allocated_is_refused();
    test_the_test_room_gives_up_cleanly();
    test_a_game_that_cannot_be_built_is_refused_whole();
    test_a_menu_that_cannot_be_built_is_refused();
    test_a_map_screen_that_cannot_be_built_is_refused();
    test_a_title_that_cannot_be_painted_is_refused();
    test_a_sound_that_cannot_be_rendered_is_refused();
    test_a_soundtrack_that_cannot_be_rendered_is_refused();
    test_a_new_soundtrack_that_cannot_be_rendered_is_refused();
}
