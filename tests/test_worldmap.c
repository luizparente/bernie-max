#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "player/player.h"
#include "sound/sfx.h"
#include "ui/font.h"
#include "ui/worldmap.h"
#include "test.h"

/* The same little world as test_worlds.c: a crossing with four ways out. */
static const MapNode k_nodes[] = {
    { 0, 40, 150 }, { 1, 96, 150 }, { MAP_NO_STAGE, 96, 110 },
    { 2, 160, 110 }, { 3, 36, 110 }, { 4, 96, 60 },
};
static const MapPath k_paths[] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 2, 4 }, { 2, 5 } };
static const WorldDef k_world = { "test", "TEST", k_nodes, 6, k_paths, 5, 0, NULL, 0 };
static const Stage k_stages[5] = {
    { "a", "ONE", 0.0f, false, LEVEL_THEME_FOREST }, { "b", "TWO", 0.5f, false, LEVEL_THEME_FOREST }, { "c", "THREE", 1.0f, false, LEVEL_THEME_FOREST },
    { "d", "FOUR", 0.5f, false, LEVEL_THEME_FOREST }, { "e", "FIVE", 0.5f, false, LEVEL_THEME_FOREST },
};
static const StageList k_list = { k_stages, 5 };

static const int k_widths[] = { 256, 320, 480, 1024 };

typedef struct Rig {
    WorldMap map;
    Input input;
} Rig;

static void rig_init(Rig *rig, int view_w, const Progress *progress)
{
    memset(rig, 0, sizeof *rig);
    CHECK(worldmap_init(&rig->map, &k_world, &k_list, progress, view_w));
}

static void rig_fresh(Rig *rig)
{
    Progress progress;
    progress_init(&progress);
    rig_init(rig, 480, &progress);
}

static void tick(Rig *rig, uint32_t held, bool escape)
{
    input_update(&rig->input, held);
    worldmap_update(&rig->map, &rig->input, escape);
}

static void wait(Rig *rig, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        tick(rig, 0, false);
    }
}

/* A key press: down for a tick, up for a tick. */
static void tap(Rig *rig, uint32_t button)
{
    tick(rig, button, false);
    tick(rig, 0, false);
}

static bool on_node(const Rig *rig, int node)
{
    const Vec2 spot = worldmap_node_feet(&rig->map, node);
    const Vec2 feet = worldmap_bernie_feet(&rig->map);
    return worldmap_standing(&rig->map) && rig->map.node == node &&
           fabsf(feet.x - spot.x) < 0.01f && fabsf(feet.y - spot.y) < 0.01f;
}

/* Waits until he has arrived (or `limit` ticks); returns the ticks it took. */
static int wait_to_arrive(Rig *rig, int limit)
{
    int ticks = 0;
    while (!worldmap_standing(&rig->map) && ticks < limit) {
        tick(rig, 0, false);
        ticks++;
    }
    return ticks;
}

static Progress cleared(int first, int second)
{
    Progress progress;
    progress_init(&progress);
    if (first >= 0) {
        progress_clear_stage(&progress, first);
    }
    if (second >= 0) {
        progress_clear_stage(&progress, second);
    }
    return progress;
}

static int heard(unsigned events, SoundId sound)
{
    SoundEvent out[SFX_MAX_EVENTS];
    const int count = worldmap_event_sounds(events, out, SFX_MAX_EVENTS);
    int found = 0;
    for (int i = 0; i < count; i++) {
        found += out[i].sound == sound ? 1 : 0;
    }
    return found;
}

/* ---- Building ------------------------------------------------------------------------ */

static void test_it_builds_at_every_screen_width(void)
{
    for (size_t w = 0; w < sizeof k_widths / sizeof k_widths[0]; w++) {
        Rig rig;
        Progress progress;
        progress_init(&progress);
        rig_init(&rig, k_widths[w], &progress);
        const WorldMap *map = &rig.map;
        CHECK(map->world.map.cols * TILE_SIZE >= k_widths[w]);
        CHECK(map->offset_x == (k_widths[w] - MAP_BOARD_W) / 2);          /* centred */
        /* Every node is on the screen, whatever the width. */
        for (int n = 0; n < k_world.node_count; n++) {
            const Vec2 feet = worldmap_node_feet(map, n);
            CHECK(feet.x - 16.0f >= 0.0f && feet.x + 16.0f <= (float)k_widths[w]);
            CHECK(feet.y >= (float)MAP_NODE_TOP && feet.y <= (float)MAP_NODE_BOTTOM);
        }
        CHECK(on_node(&rig, 0));
        CHECK(map->world.camera.x == 0.0f);                               /* it never scrolls */
        CHECK(map->outcome == WORLDMAP_OUTCOME_NONE);
        worldmap_free(&rig.map);
    }
}

static void test_the_map_holds_the_money_he_has_and_it_stays_through_every_walk(void)
{
    Progress progress;
    progress_init(&progress);
    Rig rig;
    rig_init(&rig, 480, &progress);
    CHECK(rig.map.world.money == 0);
    worldmap_set_money(&rig.map, 345);
    CHECK(rig.map.world.money == 345);
    progress_clear_stage(&progress, 0);
    worldmap_stage_cleared(&rig.map, 0);
    for (int i = 0; i < 120; i++) {                           /* a walk along the first road changes nothing */
        input_update(&rig.input, i < 60 ? BUTTON_RIGHT : 0u);
        worldmap_update(&rig.map, &rig.input, false);
    }
    CHECK(rig.map.world.money == 345);
    worldmap_free(&rig.map);
}

static void test_the_cave_is_closed_until_the_forest_is_cleared(void)
{
    const StageList stages = stage_list();
    const int forest = stage_find(&stages, "frozen-forest");
    const int cave = stage_find(&stages, "ember-caverns");
    CHECK(forest == 0 && cave == 1 && !stages.stages[cave].coming_soon);
    CHECK(stages.stages[cave].theme == LEVEL_THEME_CAVE && stages.stages[forest].theme == LEVEL_THEME_FOREST);
    const WorldDef *world = world_get(0);
    bool open[MAP_MAX_NODES];
    Progress progress;
    progress_init(&progress);
    (void)world_open_nodes(world, &progress, open);
    CHECK(open[world_node_of_stage(world, forest)] && !open[world_node_of_stage(world, cave)]);
    progress_clear_stage(&progress, forest);
    (void)world_open_nodes(world, &progress, open);
    CHECK(open[world_node_of_stage(world, cave)]);
}

static void test_he_waits_where_he_last_played(void)
{
    /* Stage 1 cleared and last played: he waits on it, not at the start. */
    Progress progress = cleared(0, 1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    CHECK(on_node(&rig, 1));
    worldmap_free(&rig.map);

    /* A last stage that is not open (a hand-edited file) sends him to the start. */
    progress_init(&progress);
    progress.last_stage = 3;
    rig_init(&rig, 480, &progress);
    CHECK(on_node(&rig, 0));
    worldmap_free(&rig.map);
}

static void test_the_map_needs_no_scenery_of_its_own_at_any_width(void)
{
    /* The sea fills a wide screen, so there is nothing to place: the world stays blank. */
    for (size_t w = 0; w < sizeof k_widths / sizeof k_widths[0]; w++) {
        Rig rig;
        Progress progress;
        progress_init(&progress);
        rig_init(&rig, k_widths[w], &progress);
        for (int i = 0; i < MAX_TREES; i++) {
            CHECK(!rig.map.world.trees.items[i].active);
        }
        CHECK(!rig.map.world.snowmen.items[0].active);
        worldmap_free(&rig.map);
    }
}

/* ---- Walking --------------------------------------------------------------------------- */

static void test_a_closed_path_bumps_him_back_once_per_press(void)
{
    Rig rig;
    rig_fresh(&rig);
    wait(&rig, 5);
    tick(&rig, BUTTON_RIGHT, false);
    CHECK((rig.map.events & WORLDMAP_EVENT_BLOCKED) != 0u);
    CHECK(on_node(&rig, 0));
    CHECK(heard(rig.map.events, SOUND_COUNTDOWN) == 1);
    /* Holding it does not bump again and again. */
    for (int i = 0; i < 30; i++) {
        tick(&rig, BUTTON_RIGHT, false);
        CHECK((rig.map.events & WORLDMAP_EVENT_BLOCKED) == 0u);
    }
    CHECK(on_node(&rig, 0));
    /* A way with no path at all is silent. */
    tick(&rig, 0, false);
    tick(&rig, BUTTON_UP, false);
    CHECK(rig.map.events == 0u);
    tick(&rig, 0, false);
    tick(&rig, BUTTON_LEFT, false);
    CHECK(rig.map.events == 0u);
    worldmap_free(&rig.map);
}

static void test_an_open_path_is_walked_at_the_walking_speed(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    wait(&rig, 5);
    const Vec2 from = worldmap_node_feet(&rig.map, 0);
    const Vec2 to = worldmap_node_feet(&rig.map, 1);
    const float length = hypotf(to.x - from.x, to.y - from.y);

    tick(&rig, BUTTON_RIGHT, false);
    CHECK((rig.map.events & WORLDMAP_EVENT_STEP) != 0u);
    CHECK(!worldmap_standing(&rig.map) && rig.map.to == 1);
    CHECK(worldmap_focus_node(&rig.map) == 1);                   /* the caption is about where he heads */

    /* Part way, he is on the line between the two. */
    for (int i = 0; i < 10; i++) {
        tick(&rig, BUTTON_RIGHT, false);
    }
    const Vec2 feet = worldmap_bernie_feet(&rig.map);
    CHECK(feet.x > from.x + 1.0f && feet.x < to.x);
    CHECK_NEAR((feet.x - from.x) / (to.x - from.x), (feet.y - from.y) / (to.y - from.y) +
               (to.y == from.y ? (feet.x - from.x) / (to.x - from.x) : 0.0f), 0.01);

    unsigned seen = 0;
    int ticks = 11;
    while (!worldmap_standing(&rig.map) && ticks < 1000) {
        tick(&rig, 0, false);
        seen |= rig.map.events;
        ticks++;
    }
    CHECK((seen & WORLDMAP_EVENT_ARRIVE) != 0u);
    CHECK(on_node(&rig, 1));
    CHECK_NEAR((float)ticks, length / (MAP_WALK_SPEED * TICK_DT), 2.0);
    worldmap_free(&rig.map);
}

static void test_he_looks_and_walks_the_way_he_goes(void)
{
    Progress progress = cleared(0, 1);
    Rig rig;
    rig_init(&rig, 480, &progress);                              /* on node 1 */
    wait(&rig, 5);
    CHECK(player_pose(&rig.map.world.player) == PLAYER_POSE_IDLE);

    tick(&rig, BUTTON_LEFT, false);
    for (int i = 0; i < 6; i++) {
        tick(&rig, 0, false);
    }
    const Player *player = &rig.map.world.player;
    CHECK(player->facing == FACING_LEFT);
    CHECK(player_pose(player) == PLAYER_POSE_WALK);              /* the real gait */
    CHECK(player->walk_distance > 0.0f);
    const float walked = player->walk_distance;
    tick(&rig, 0, false);
    CHECK(player->walk_distance > walked);                       /* and it goes on turning */
    wait_to_arrive(&rig, 1000);
    CHECK(on_node(&rig, 0));
    wait(&rig, 3);
    CHECK(player_pose(&rig.map.world.player) == PLAYER_POSE_IDLE);

    /* Going up keeps the way he faces. */
    tick(&rig, BUTTON_RIGHT, false);
    wait_to_arrive(&rig, 1000);
    CHECK(rig.map.world.player.facing == FACING_RIGHT);
    tick(&rig, BUTTON_UP, false);
    wait(&rig, 4);
    CHECK(rig.map.world.player.facing == FACING_RIGHT);
    CHECK(player_pose(&rig.map.world.player) == PLAYER_POSE_WALK);
    worldmap_free(&rig.map);
}

static void test_his_feet_stay_on_the_path_and_his_body_follows(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_RIGHT, false);
    for (int i = 0; i < 12; i++) {
        tick(&rig, 0, false);
        const Vec2 feet = worldmap_bernie_feet(&rig.map);
        const Body *body = &rig.map.world.player.body;
        CHECK_NEAR(body->pos.x + body->size.x / 2.0f, feet.x, 0.001);
        CHECK_NEAR(body->pos.y + body->size.y, feet.y, 0.001);
        CHECK(rig.map.world.player.on_ground);
    }
    worldmap_free(&rig.map);
}

static void test_pressing_the_other_way_turns_him_round_on_the_path(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_RIGHT, false);
    wait(&rig, 12);
    CHECK(rig.map.to == 1 && rig.map.node == 0);
    const float before = rig.map.walked;
    CHECK(before > 5.0f);
    tap(&rig, BUTTON_LEFT);
    CHECK(rig.map.node == 1 && rig.map.to == 0);                 /* now heading back */
    CHECK(rig.map.walked < rig.map.path_length - before + 3.0f);
    wait_to_arrive(&rig, 1000);
    CHECK(on_node(&rig, 0));
    /* A key that is no way back does nothing to a walk in progress. */
    tick(&rig, BUTTON_RIGHT, false);
    wait(&rig, 5);
    tap(&rig, BUTTON_UP);
    CHECK(rig.map.node == 0 && rig.map.to == 1);
    worldmap_free(&rig.map);
}

static void test_he_walks_the_whole_world_by_holding_a_key_at_each_node(void)
{
    Progress progress = cleared(0, 1);
    Rig rig;
    rig_init(&rig, 480, &progress);                              /* node 1, with all of it open */
    int steps = 0;
    const MapDir route[] = { MAP_DIR_UP, MAP_DIR_RIGHT, MAP_DIR_LEFT, MAP_DIR_LEFT,
                             MAP_DIR_RIGHT, MAP_DIR_UP };
    const Button keys[MAP_DIR_COUNT] = { BUTTON_UP, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT };
    const int expect[] = { 2, 3, 2, 4, 2, 5 };
    /* Up to the crossing, right to 3, back and on left to 4, back to the crossing, up to 5. */
    int at = 1;
    for (size_t i = 0; i < sizeof route / sizeof route[0]; i++) {
        CHECK(on_node(&rig, at));
        tap(&rig, keys[route[i]]);
        CHECK(!worldmap_standing(&rig.map));
        wait_to_arrive(&rig, 1000);
        at = expect[i];
        CHECK(on_node(&rig, at));
        steps++;
    }
    CHECK(steps == 6);
    worldmap_free(&rig.map);
}

static void test_clearing_a_stage_opens_a_closed_path(void)
{
    Rig rig;
    rig_fresh(&rig);
    wait(&rig, 5);
    tick(&rig, BUTTON_RIGHT, false);
    CHECK((rig.map.events & WORLDMAP_EVENT_BLOCKED) != 0u);
    worldmap_stage_cleared(&rig.map, 0);
    wait(&rig, 5 * 60);                                          /* the pause is over */
    tick(&rig, 0, false);
    tick(&rig, BUTTON_RIGHT, false);
    CHECK((rig.map.events & WORLDMAP_EVENT_STEP) != 0u);
    worldmap_free(&rig.map);
}

/* ---- Choosing a stage ------------------------------------------------------------------- */

static void test_choosing_a_stage_hops_fades_and_ends_in_enter(void)
{
    Rig rig;
    rig_fresh(&rig);
    wait(&rig, 5);
    CHECK(worldmap_fade(&rig.map) == 0.0f);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK((rig.map.events & WORLDMAP_EVENT_ENTER) != 0u);
    CHECK(heard(rig.map.events, SOUND_PICKUP) == 1);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_NONE);

    bool hopped = false;
    float fade = 0.0f;
    int ticks = 1;
    while (rig.map.outcome == WORLDMAP_OUTCOME_NONE && ticks < 300) {
        tick(&rig, 0, false);
        ticks++;
        hopped = hopped || !rig.map.world.player.on_ground;
        CHECK(worldmap_fade(&rig.map) >= fade);                  /* the fade only grows */
        fade = worldmap_fade(&rig.map);
    }
    CHECK(hopped);                                               /* a jump for joy... */
    CHECK(rig.map.world.player.on_ground);                       /* ...which ends back on his node */
    CHECK(on_node(&rig, 0));
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_ENTER);
    CHECK(worldmap_stage(&rig.map) == 0);
    CHECK(fade == 1.0f);
    CHECK_NEAR((float)ticks, MAP_LEAVE_SECONDS * (float)TICKS_PER_SECOND, 1.0);
    worldmap_free(&rig.map);
}

static void test_every_key_that_chooses_does_and_up_does_not(void)
{
    const uint32_t chooses[] = { BUTTON_CONFIRM, BUTTON_PUNCH, BUTTON_JUMP };
    for (size_t i = 0; i < sizeof chooses / sizeof chooses[0]; i++) {
        Rig rig;
        rig_fresh(&rig);
        tick(&rig, chooses[i], false);
        CHECK(rig.map.leaving == WORLDMAP_OUTCOME_ENTER);
        worldmap_free(&rig.map);
    }
    Rig rig;
    rig_fresh(&rig);
    tick(&rig, BUTTON_UP | BUTTON_JUMP, false);                  /* Up also jumps: it only moves */
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_NONE);
    worldmap_free(&rig.map);
}

static void test_a_key_held_towards_nothing_does_not_stop_him_choosing(void)
{
    Rig rig;
    rig_fresh(&rig);
    wait(&rig, 3);
    tick(&rig, BUTTON_LEFT, false);                              /* no path that way */
    tick(&rig, BUTTON_LEFT | BUTTON_PUNCH, false);
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_ENTER);
    worldmap_free(&rig.map);
}

static void test_a_crossing_cannot_be_entered_and_a_walker_cannot_choose(void)
{
    Progress progress = cleared(0, 1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    tap(&rig, BUTTON_UP);
    wait_to_arrive(&rig, 1000);
    CHECK(on_node(&rig, 2));
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_NONE);             /* nothing to play there */

    tap(&rig, BUTTON_RIGHT);
    CHECK(!worldmap_standing(&rig.map));
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_NONE);             /* not while walking */
    worldmap_free(&rig.map);
}

static void test_he_can_choose_a_stage_he_has_already_cleared(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);                              /* waiting on the cleared stage 0 */
    CHECK(on_node(&rig, 0));
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_ENTER);
    wait(&rig, 60);
    CHECK(worldmap_stage(&rig.map) == 0);
    worldmap_free(&rig.map);
}

static void test_nothing_is_taken_while_leaving(void)
{
    Rig rig;
    Progress progress = cleared(0, -1);
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_CONFIRM, false);
    tick(&rig, 0, false);
    tick(&rig, BUTTON_RIGHT, false);                             /* too late to walk off */
    CHECK(on_node(&rig, 0));
    tick(&rig, 0, true);                                         /* nor can Esc change its mind */
    CHECK(rig.map.leaving == WORLDMAP_OUTCOME_ENTER);
    wait(&rig, 100);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_ENTER);
    worldmap_free(&rig.map);
}

static void test_escape_goes_back_to_the_menu_even_mid_walk(void)
{
    Rig rig;
    rig_fresh(&rig);
    wait(&rig, 3);
    tick(&rig, 0, true);
    CHECK((rig.map.events & WORLDMAP_EVENT_BACK) != 0u);
    CHECK(heard(rig.map.events, SOUND_COUNTDOWN) == 1);
    wait(&rig, 100);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_MENU);
    worldmap_free(&rig.map);

    Progress progress = cleared(0, -1);
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_RIGHT, false);
    wait(&rig, 5);
    CHECK(!worldmap_standing(&rig.map));
    tick(&rig, 0, true);
    wait(&rig, 100);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_MENU);
    worldmap_free(&rig.map);
}

/* ---- Coming back --------------------------------------------------------------------------- */

static void test_coming_back_from_a_cleared_stage_opens_up_after_a_pause(void)
{
    Rig rig;
    rig_fresh(&rig);
    tick(&rig, BUTTON_CONFIRM, false);
    wait(&rig, 100);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_ENTER);

    worldmap_stage_cleared(&rig.map, 0);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_NONE && rig.map.leaving_ticks == 0);
    CHECK(progress_cleared(worldmap_progress(&rig.map), 0));
    CHECK(worldmap_progress(&rig.map)->last_stage == 0);
    CHECK(on_node(&rig, 0));
    CHECK(rig.map.open[0] && rig.map.open[1]);
    CHECK(worldmap_reveal(&rig.map, 1) == 0.0f);                 /* not drawn yet */
    CHECK(worldmap_reveal(&rig.map, 0) == 1.0f);                 /* the one he stands on always is */

    /* Keys are not read during the pause, and the path draws itself afterwards. */
    tick(&rig, BUTTON_RIGHT, false);
    CHECK(worldmap_standing(&rig.map));
    float shown = 0.0f;
    unsigned seen = 0;
    int ticks = 0;
    while (worldmap_reveal(&rig.map, 1) < 1.0f && ticks < 600) {
        tick(&rig, 0, false);
        seen |= rig.map.events;
        CHECK(worldmap_reveal(&rig.map, 1) >= shown);            /* it only grows */
        shown = worldmap_reveal(&rig.map, 1);
        ticks++;
    }
    CHECK(worldmap_reveal(&rig.map, 1) == 1.0f);
    CHECK((seen & WORLDMAP_EVENT_UNLOCK) != 0u);
    CHECK(heard(WORLDMAP_EVENT_UNLOCK, SOUND_COIN) == 1);
    const float expected = (MAP_ARRIVE_PAUSE_SECONDS + MAP_REVEAL_SECONDS) * (float)TICKS_PER_SECOND;
    CHECK_NEAR((float)ticks, expected, 3.0);
    /* The unlock is announced once, not on every tick of the drawing. */
    int unlocks = 0;
    tick(&rig, 0, false);
    CHECK(rig.map.reveal[1] == WORLDMAP_REVEAL_DONE);
    for (int i = 0; i < 100; i++) {
        tick(&rig, 0, false);
        unlocks += (rig.map.events & WORLDMAP_EVENT_UNLOCK) != 0u ? 1 : 0;
    }
    CHECK(unlocks == 0);
    worldmap_free(&rig.map);
}

static void test_the_unlock_sound_comes_once_when_the_path_starts_to_draw(void)
{
    Rig rig;
    rig_fresh(&rig);
    worldmap_stage_cleared(&rig.map, 0);
    int unlocks = 0;
    for (int i = 0; i < 300; i++) {
        tick(&rig, 0, false);
        unlocks += (rig.map.events & WORLDMAP_EVENT_UNLOCK) != 0u ? 1 : 0;
    }
    CHECK(unlocks == 1);
    worldmap_free(&rig.map);
}

static void test_clearing_a_stage_again_opens_nothing_new(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    worldmap_stage_cleared(&rig.map, 0);
    CHECK(rig.map.wait_ticks > 0);
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        CHECK(rig.map.reveal[i] == WORLDMAP_REVEAL_DONE);        /* nothing to draw in */
    }
    worldmap_free(&rig.map);
}

static void test_leaving_a_stage_for_the_map_puts_him_back_where_he_chose_it(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_CONFIRM, false);
    wait(&rig, 100);
    worldmap_resume(&rig.map);
    CHECK(rig.map.outcome == WORLDMAP_OUTCOME_NONE && rig.map.leaving_ticks == 0);
    CHECK(on_node(&rig, 0));
    CHECK(worldmap_fade(&rig.map) == 0.0f);
    wait(&rig, 5);
    tick(&rig, BUTTON_RIGHT, false);                             /* he can walk on at once */
    CHECK(!worldmap_standing(&rig.map));
    worldmap_free(&rig.map);
}

static void test_flying_on_into_another_stage_puts_him_on_its_node_when_he_comes_back(void)
{
    Progress progress = cleared(0, -1);
    Rig rig;
    rig_init(&rig, 480, &progress);
    tick(&rig, BUTTON_CONFIRM, false);                           /* he chose stage 0 (node 0)... */
    wait(&rig, 100);
    worldmap_stage_reached(&rig.map, 1);                         /* ...and a plane carried him on into stage 1 (node 1) */
    worldmap_resume(&rig.map);
    CHECK(on_node(&rig, 1));
    worldmap_stage_reached(&rig.map, MAP_NO_STAGE);              /* not a stage of the map: nothing changes */
    worldmap_stage_reached(&rig.map, 99);
    worldmap_resume(&rig.map);
    CHECK(on_node(&rig, 1));
    worldmap_stage_cleared(&rig.map, 1);                         /* winning it: on its node too, the one it opens drawing in */
    CHECK(on_node(&rig, 1));
    worldmap_free(&rig.map);
}

/* ---- Bends, heading, stages not built yet --------------------------------------------------- */

/* 0 - 1 - bend - bend - 2, with the bends turning the road up and across. */
static const MapNode k_bend_nodes[] = {
    { 0, 40, 150 }, { 1, 90, 150 }, { MAP_NO_STAGE, 130, 150 }, { MAP_NO_STAGE, 130, 100 },
    { 2, 190, 100 },
};
static const MapPath k_bend_paths[] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 } };
static const WorldDef k_bend_world = { "bends", "BENDS", k_bend_nodes, 5, k_bend_paths, 4, 0, NULL, 0 };

static void test_a_bend_is_walked_through_without_stopping(void)
{
    CHECK(world_valid(&k_bend_world, &k_list));
    CHECK(world_bend_onward(&k_bend_world, 2, 1) == 3);
    CHECK(world_bend_onward(&k_bend_world, 2, 3) == 1);
    CHECK(world_bend_onward(&k_bend_world, 3, 2) == 4);
    CHECK(world_bend_onward(&k_bend_world, 1, 0) == MAP_NO_NODE);    /* a stage is no bend */
    CHECK(world_bend_onward(&k_world, 2, 1) == MAP_NO_NODE);         /* a four-way crossing is none */
    CHECK(world_bend_onward(&k_bend_world, 9, 0) == MAP_NO_NODE);

    Progress progress = cleared(0, 1);
    WorldMap map;
    CHECK(worldmap_init(&map, &k_bend_world, &k_list, &progress, 480));
    Input input = { 0, 0, 0 };
    map.node = 1;
    input_update(&input, BUTTON_RIGHT);
    worldmap_update(&map, &input, false);
    CHECK(map.to == 2);
    CHECK(worldmap_focus_node(&map) == 4);                           /* the caption looks through both bends */
    CHECK(worldmap_heading(&map) == MAP_DIR_RIGHT);

    int arrivals = 0;
    bool turned_up = false;
    int ticks = 0;
    while (!worldmap_standing(&map) && ticks < 1000) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
        arrivals += (map.events & WORLDMAP_EVENT_ARRIVE) != 0u ? 1 : 0;
        turned_up = turned_up || worldmap_heading(&map) == MAP_DIR_UP;
        ticks++;
    }
    CHECK(worldmap_standing(&map) && map.node == 4);                 /* one key took him all the way */
    CHECK(arrivals == 1);                                            /* and he arrived only once */
    CHECK(turned_up);
    CHECK(worldmap_heading(&map) == MAP_DIR_RIGHT);
    const Vec2 at = worldmap_bernie_feet(&map);
    const Vec2 spot = worldmap_node_feet(&map, 4);
    CHECK(at.x == spot.x && at.y == spot.y);
    /* The same length of road takes the same time as walking each bit. */
    const float total = 40.0f + 50.0f + 60.0f;
    CHECK_NEAR((float)ticks + 1.0f, total / (MAP_WALK_SPEED * TICK_DT), 3.0);
    worldmap_free(&map);
}

static void test_he_stops_at_a_bend_when_the_road_beyond_is_closed(void)
{
    /* Everything is open, but say the end of the road were shut (an edited save): he stops at the bend. */
    Progress progress = cleared(0, 1);
    WorldMap map;
    CHECK(worldmap_init(&map, &k_bend_world, &k_list, &progress, 480));
    map.open[4] = false;
    Input input = { 0, 0, 0 };
    map.node = 1;
    input_update(&input, BUTTON_RIGHT);
    worldmap_update(&map, &input, false);
    CHECK(map.to == 2);
    for (int i = 0; i < 600 && !worldmap_standing(&map); i++) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
    }
    CHECK(worldmap_standing(&map));
    CHECK(map.node == 3);                                            /* the last bend before the shut road */
    worldmap_free(&map);
}

static void test_he_turns_back_through_a_bend(void)
{
    Progress progress = cleared(0, 1);
    WorldMap map;
    CHECK(worldmap_init(&map, &k_bend_world, &k_list, &progress, 480));
    Input input = { 0, 0, 0 };
    map.node = 1;
    input_update(&input, BUTTON_RIGHT);
    worldmap_update(&map, &input, false);
    for (int i = 0; i < 8; i++) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
    }
    input_update(&input, BUTTON_LEFT);                               /* change of mind on the first road */
    worldmap_update(&map, &input, false);
    CHECK(map.to == 1 && worldmap_heading(&map) == MAP_DIR_LEFT);
    for (int i = 0; i < 400 && !worldmap_standing(&map); i++) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
    }
    CHECK(worldmap_standing(&map) && map.node == 1);
    worldmap_free(&map);
}

static void test_he_faces_the_way_he_last_walked_and_front_when_he_has_not(void)
{
    Rig rig;
    rig_fresh(&rig);
    CHECK(worldmap_heading(&rig.map) == MAP_DIR_DOWN);
    worldmap_free(&rig.map);
    Progress progress = cleared(0, 1);
    rig_init(&rig, 480, &progress);                                  /* on node 1 with everything open */
    wait(&rig, 3);
    tap(&rig, BUTTON_UP);
    CHECK(worldmap_heading(&rig.map) == MAP_DIR_UP);
    wait_to_arrive(&rig, 1000);
    tap(&rig, BUTTON_RIGHT);
    CHECK(worldmap_heading(&rig.map) == MAP_DIR_RIGHT);
    worldmap_free(&rig.map);
}

static void test_a_stage_that_is_not_built_yet_can_be_walked_to_but_not_entered(void)
{
    static const Stage soon[2] = {
        { "a", "ONE", 0.0f, false, LEVEL_THEME_FOREST }, { "b", "TWO", 0.5f, true, LEVEL_THEME_FOREST },
    };
    static const MapNode nodes[] = { { 0, 40, 100 }, { 1, 100, 100 } };
    static const MapPath paths[] = { { 0, 1 } };
    static const WorldDef world = { "soon", "SOON", nodes, 2, paths, 1, 0, NULL, 0 };
    const StageList list = { soon, 2 };
    Progress progress = cleared(0, -1);
    WorldMap map;
    CHECK(worldmap_init(&map, &world, &list, &progress, 480));
    Input input = { 0, 0, 0 };
    input_update(&input, BUTTON_RIGHT);
    worldmap_update(&map, &input, false);
    for (int i = 0; i < 300 && !worldmap_standing(&map); i++) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
    }
    CHECK(worldmap_standing(&map) && map.node == 1);                 /* he can walk to it */

    input_update(&input, 0);
    worldmap_update(&map, &input, false);
    input_update(&input, BUTTON_CONFIRM);
    worldmap_update(&map, &input, false);
    CHECK((map.events & WORLDMAP_EVENT_BLOCKED) != 0u);              /* the "not yet" bleep */
    CHECK((map.events & WORLDMAP_EVENT_ENTER) == 0u);
    CHECK(map.leaving == WORLDMAP_OUTCOME_NONE && map.leaving_ticks == 0);
    for (int i = 0; i < 100; i++) {
        input_update(&input, 0);
        worldmap_update(&map, &input, false);
    }
    CHECK(map.outcome == WORLDMAP_OUTCOME_NONE);
    worldmap_free(&map);
}

static void test_the_map_is_deterministic(void)
{
    Rig a;
    Rig b;
    Progress progress = cleared(0, 1);
    rig_init(&a, 480, &progress);
    rig_init(&b, 480, &progress);
    const uint32_t script[] = { 0, BUTTON_UP, 0, 0, BUTTON_RIGHT, 0, 0, 0, BUTTON_LEFT, 0 };
    for (int i = 0; i < 400; i++) {
        tick(&a, script[(i / 7) % 10], false);
        tick(&b, script[(i / 7) % 10], false);
        CHECK(a.map.node == b.map.node && a.map.to == b.map.to && a.map.walked == b.map.walked);
    }
    worldmap_free(&a.map);
    worldmap_free(&b.map);
}

static void test_the_sounds_are_each_their_own(void)
{
    const unsigned all[] = { WORLDMAP_EVENT_STEP, WORLDMAP_EVENT_ARRIVE, WORLDMAP_EVENT_BLOCKED,
                             WORLDMAP_EVENT_ENTER, WORLDMAP_EVENT_BACK, WORLDMAP_EVENT_UNLOCK };
    SoundEvent first[SFX_MAX_EVENTS];
    SoundEvent second[SFX_MAX_EVENTS];
    for (size_t a = 0; a < sizeof all / sizeof all[0]; a++) {
        CHECK(worldmap_event_sounds(all[a], first, SFX_MAX_EVENTS) == 1);
        CHECK(first[0].gain > 0.0f && first[0].gain <= 1.0f && first[0].pitch > 0.0f);
        for (size_t b = a + 1; b < sizeof all / sizeof all[0]; b++) {
            CHECK(worldmap_event_sounds(all[b], second, SFX_MAX_EVENTS) == 1);
            CHECK(first[0].sound != second[0].sound || first[0].pitch != second[0].pitch ||
                  first[0].gain != second[0].gain);
        }
    }
    CHECK(worldmap_event_sounds(0u, first, SFX_MAX_EVENTS) == 0);
    CHECK(worldmap_event_sounds(~0u, first, 2) == 2);            /* never writes past `capacity` */
}

static void test_every_caption_can_be_written(void)
{
    CHECK(font_can_write(k_world.name));
    for (int i = 0; i < k_list.count; i++) {
        CHECK(font_can_write(k_list.stages[i].name));
    }
}

static void test_the_caption_follows_the_stage_he_stands_on_when_he_stands(void)
{
    Rig rig;
    rig_fresh(&rig);
    CHECK(worldmap_standing(&rig.map));
    CHECK(worldmap_focus_node(&rig.map) == rig.map.node);
    worldmap_free(&rig.map);
}

void test_worldmap(void)
{
    test_it_builds_at_every_screen_width();
    test_the_map_holds_the_money_he_has_and_it_stays_through_every_walk();
    test_the_cave_is_closed_until_the_forest_is_cleared();
    test_he_waits_where_he_last_played();
    test_the_map_needs_no_scenery_of_its_own_at_any_width();
    test_a_closed_path_bumps_him_back_once_per_press();
    test_an_open_path_is_walked_at_the_walking_speed();
    test_he_looks_and_walks_the_way_he_goes();
    test_his_feet_stay_on_the_path_and_his_body_follows();
    test_pressing_the_other_way_turns_him_round_on_the_path();
    test_he_walks_the_whole_world_by_holding_a_key_at_each_node();
    test_clearing_a_stage_opens_a_closed_path();
    test_choosing_a_stage_hops_fades_and_ends_in_enter();
    test_every_key_that_chooses_does_and_up_does_not();
    test_a_key_held_towards_nothing_does_not_stop_him_choosing();
    test_a_crossing_cannot_be_entered_and_a_walker_cannot_choose();
    test_he_can_choose_a_stage_he_has_already_cleared();
    test_nothing_is_taken_while_leaving();
    test_escape_goes_back_to_the_menu_even_mid_walk();
    test_coming_back_from_a_cleared_stage_opens_up_after_a_pause();
    test_the_unlock_sound_comes_once_when_the_path_starts_to_draw();
    test_clearing_a_stage_again_opens_nothing_new();
    test_leaving_a_stage_for_the_map_puts_him_back_where_he_chose_it();
    test_flying_on_into_another_stage_puts_him_on_its_node_when_he_comes_back();
    test_a_bend_is_walked_through_without_stopping();
    test_he_stops_at_a_bend_when_the_road_beyond_is_closed();
    test_he_turns_back_through_a_bend();
    test_he_faces_the_way_he_last_walked_and_front_when_he_has_not();
    test_a_stage_that_is_not_built_yet_can_be_walked_to_but_not_entered();
    test_the_map_is_deterministic();
    test_the_sounds_are_each_their_own();
    test_every_caption_can_be_written();
    test_the_caption_follows_the_stage_he_stands_on_when_he_stands();
}
