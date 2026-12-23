#include <stdio.h>
#include <string.h>

#include "ui/font.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/worlds.h"
#include "test.h"

/*
 * A small world with a crossing in the middle of four ways out:
 *
 *            5
 *            |
 *     4 ---- 2 ---- 3
 *            |
 *     0 ---- 1
 */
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

static int open_count(const bool *open)
{
    int count = 0;
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        count += open[i] ? 1 : 0;
    }
    return count;
}

static void test_the_stage_table_is_well_formed(void)
{
    const StageList list = stage_list();
    CHECK(list.count >= 1 && list.count <= PROGRESS_MAX_STAGES);
    for (int i = 0; i < list.count; i++) {
        const Stage *stage = stage_at(&list, i);
        CHECK(stage != NULL);
        CHECK(stage->key[0] != '\0' && stage->name[0] != '\0');
        CHECK(font_can_write(stage->name));                  /* the map can print it */
        CHECK(stage->difficulty >= 0.0f && stage->difficulty <= 1.0f);
        CHECK(stage_find(&list, stage->key) == i);           /* keys are unique */
        const LevelParams params = stage_params(stage);
        CHECK(params.length_cols > 0);
    }
    CHECK(stage_at(&list, -1) == NULL && stage_at(&list, list.count) == NULL);
    CHECK(stage_find(&list, "no-such-stage") == -1);
}

static void test_every_real_world_is_valid_and_carries_every_stage_once(void)
{
    const StageList list = stage_list();
    int carried[PROGRESS_MAX_STAGES] = { 0 };
    CHECK(worlds_count() >= 1);
    for (int w = 0; w < worlds_count(); w++) {
        const WorldDef *world = world_get(w);
        CHECK(world != NULL && font_can_write(world->name));
        CHECK(world_valid(world, &list));
        for (int n = 0; n < world->node_count; n++) {
            if (world->nodes[n].stage != MAP_NO_STAGE) {
                carried[world->nodes[n].stage]++;
            }
        }
        /* With everything cleared, every node can be walked to. */
        Progress all;
        progress_init(&all);
        for (int s = 0; s < list.count; s++) {
            progress_clear_stage(&all, s);
        }
        bool open[MAP_MAX_NODES];
        CHECK(world_open_nodes(world, &all, open) == world->node_count);
        /* ...and from the start, the first can be played. */
        progress_init(&all);
        CHECK(world_open_nodes(world, &all, open) >= 1 && open[world->start]);
    }
    for (int s = 0; s < list.count; s++) {
        CHECK(carried[s] == 1);                             /* no stage is left off the map */
    }
    CHECK(world_get(-1) == NULL && world_get(worlds_count()) == NULL);
}

static void test_directions_follow_the_longer_way(void)
{
    CHECK(map_dir_between(0, 0, 10, 3) == MAP_DIR_RIGHT);
    CHECK(map_dir_between(0, 0, -10, 3) == MAP_DIR_LEFT);
    CHECK(map_dir_between(0, 0, 3, -10) == MAP_DIR_UP);
    CHECK(map_dir_between(0, 0, 3, 10) == MAP_DIR_DOWN);
    CHECK(map_dir_between(0, 0, 5, 5) == MAP_DIR_RIGHT);        /* a tie goes across */
    CHECK(map_dir_between(0, 0, -5, -5) == MAP_DIR_LEFT);
    for (int d = 0; d < MAP_DIR_COUNT; d++) {
        CHECK(map_dir_opposite(map_dir_opposite((MapDir)d)) == (MapDir)d);
        CHECK(map_dir_opposite((MapDir)d) != (MapDir)d);
    }
}

static void test_neighbours_are_found_both_ways(void)
{
    CHECK(world_valid(&k_world, &k_list));
    CHECK(world_neighbour(&k_world, 0, MAP_DIR_RIGHT) == 1);
    CHECK(world_neighbour(&k_world, 1, MAP_DIR_LEFT) == 0);
    CHECK(world_neighbour(&k_world, 1, MAP_DIR_UP) == 2);
    CHECK(world_neighbour(&k_world, 2, MAP_DIR_DOWN) == 1);
    CHECK(world_neighbour(&k_world, 2, MAP_DIR_UP) == 5);
    CHECK(world_neighbour(&k_world, 2, MAP_DIR_LEFT) == 4);
    CHECK(world_neighbour(&k_world, 2, MAP_DIR_RIGHT) == 3);
    CHECK(world_neighbour(&k_world, 0, MAP_DIR_UP) == MAP_NO_NODE);
    CHECK(world_neighbour(&k_world, 0, MAP_DIR_LEFT) == MAP_NO_NODE);
    CHECK(world_neighbour(&k_world, -1, MAP_DIR_UP) == MAP_NO_NODE);
    CHECK(world_neighbour(&k_world, 99, MAP_DIR_UP) == MAP_NO_NODE);
    /* Every path can be walked back the way it came. */
    for (int p = 0; p < k_world.path_count; p++) {
        const MapNode *a = &k_nodes[k_paths[p].a];
        const MapNode *b = &k_nodes[k_paths[p].b];
        const MapDir there = map_dir_between(a->x, a->y, b->x, b->y);
        CHECK(world_neighbour(&k_world, k_paths[p].a, there) == k_paths[p].b);
        CHECK(world_neighbour(&k_world, k_paths[p].b,
                              map_dir_between(b->x, b->y, a->x, a->y)) == k_paths[p].a);
    }
}

static void test_clearing_stages_opens_the_way_on(void)
{
    Progress progress;
    bool open[MAP_MAX_NODES];
    progress_init(&progress);

    /* At the start only the first node is open. */
    CHECK(world_open_nodes(&k_world, &progress, open) == 1);
    CHECK(open[0] && !open[1]);
    CHECK(!world_node_done(&k_world, &progress, 0));
    CHECK(!world_path_open(&k_world, &progress, open, 0, 1));

    /* Clearing it opens the next stage, and the path to it. */
    progress_clear_stage(&progress, 0);
    CHECK(world_open_nodes(&k_world, &progress, open) == 2);
    CHECK(open[0] && open[1] && !open[2]);
    CHECK(world_path_open(&k_world, &progress, open, 0, 1));
    CHECK(world_path_open(&k_world, &progress, open, 1, 0));    /* either way */
    CHECK(!world_path_open(&k_world, &progress, open, 1, 2));

    /* Clearing that opens the crossing, which is passed through: all of its ways open. */
    progress_clear_stage(&progress, 1);
    CHECK(world_open_nodes(&k_world, &progress, open) == 6);
    CHECK(world_node_done(&k_world, &progress, 2));             /* a crossing is always done */
    CHECK(world_path_open(&k_world, &progress, open, 1, 2));
    CHECK(world_path_open(&k_world, &progress, open, 2, 3));
    CHECK(world_path_open(&k_world, &progress, open, 2, 5));
    /* Two stages not yet cleared are not joined to each other by anything but the crossing. */
    CHECK(!world_path_open(&k_world, &progress, open, 3, 4));
}

static void test_a_stage_cleared_out_of_reach_opens_nothing(void)
{
    Progress progress;
    bool open[MAP_MAX_NODES];
    progress_init(&progress);
    progress_clear_stage(&progress, 3);                         /* a hand-edited file, say */
    CHECK(world_open_nodes(&k_world, &progress, open) == 1);
    CHECK(!open[5] && !open[3]);
}

static void test_a_branching_world_opens_each_branch_on_its_own(void)
{
    /* 0 - 1 and 0 - 2: clearing the start opens both. */
    static const MapNode nodes[] = { { 0, 100, 100 }, { 1, 160, 100 }, { 2, 100, 60 } };
    static const MapPath paths[] = { { 0, 1 }, { 0, 2 } };
    static const WorldDef world = { "fork", "FORK", nodes, 3, paths, 2, 0, NULL, 0 };
    Progress progress;
    bool open[MAP_MAX_NODES];
    progress_init(&progress);
    CHECK(world_valid(&world, &k_list));
    progress_clear_stage(&progress, 0);
    CHECK(world_open_nodes(&world, &progress, open) == 3);
    CHECK(world_node_of_stage(&world, 2) == 2);
    CHECK(world_node_of_stage(&world, 4) == MAP_NO_NODE);
    CHECK(world_node_of_stage(&world, MAP_NO_STAGE) == MAP_NO_NODE);
}

static void test_a_badly_made_world_is_refused(void)
{
    {   /* Two paths leave node 0 to the right. */
        static const MapNode nodes[] = { { 0, 40, 100 }, { 1, 100, 100 }, { 2, 100, 104 } };
        static const MapPath paths[] = { { 0, 1 }, { 0, 2 } };
        const WorldDef world = { "w", "W", nodes, 3, paths, 2, 0, NULL, 0 };
        CHECK(!world_valid(&world, &k_list));
    }
    {   /* The same path listed twice. */
        static const MapNode nodes[] = { { 0, 40, 100 }, { 1, 100, 100 } };
        static const MapPath paths[] = { { 0, 1 }, { 1, 0 } };
        const WorldDef world = { "w", "W", nodes, 2, paths, 2, 0, NULL, 0 };
        CHECK(!world_valid(&world, &k_list));
    }
    {   /* One stage on two nodes. */
        static const MapNode nodes[] = { { 1, 40, 100 }, { 1, 100, 100 } };
        const WorldDef world = { "w", "W", nodes, 2, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&world, &k_list));
    }
    {   /* A stage the list does not have. */
        static const MapNode nodes[] = { { 7, 40, 100 } };
        const WorldDef world = { "w", "W", nodes, 1, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&world, &k_list));
        CHECK(world_valid(&world, NULL));                       /* (no list to check against) */
    }
    {   /* Off the board. */
        static const MapNode nodes[] = { { 0, 4, 100 } };
        const WorldDef world = { "w", "W", nodes, 1, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&world, &k_list));
        static const MapNode low[] = { { 0, 100, MAP_NODE_BOTTOM + 1 } };
        const WorldDef world_low = { "w", "W", low, 1, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&world_low, &k_list));
        static const MapNode high[] = { { 0, 100, MAP_NODE_TOP - 1 } };
        const WorldDef world_high = { "w", "W", high, 1, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&world_high, &k_list));
    }
    {   /* A path to a node that is not there; a path to itself; a start that is not there. */
        static const MapNode nodes[] = { { 0, 40, 100 }, { 1, 100, 100 } };
        static const MapPath to_nowhere[] = { { 0, 5 } };
        static const MapPath to_self[] = { { 1, 1 } };
        const WorldDef nowhere = { "w", "W", nodes, 2, to_nowhere, 1, 0, NULL, 0 };
        const WorldDef itself = { "w", "W", nodes, 2, to_self, 1, 0, NULL, 0 };
        const WorldDef no_start = { "w", "W", nodes, 2, NULL, 0, 2, NULL, 0 };
        const WorldDef empty = { "w", "W", nodes, 0, NULL, 0, 0, NULL, 0 };
        CHECK(!world_valid(&nowhere, &k_list));
        CHECK(!world_valid(&itself, &k_list));
        CHECK(!world_valid(&no_start, &k_list));
        CHECK(!world_valid(&empty, &k_list));
    }
}

/* Twenty stages in four rows of five, walked as a snake: the fullest board there is. */
static void test_a_board_holds_twenty_stages(void)
{
    static Stage stages[20];
    static char keys[20][8];
    static MapNode nodes[20];
    static MapPath paths[19];
    for (int i = 0; i < 20; i++) {
        (void)snprintf(keys[i], sizeof keys[i], "s%d", i);
        stages[i] = (Stage){ keys[i], "S", 0.5f, false, LEVEL_THEME_FOREST };
        const int row = i / 5;
        const int col = row % 2 == 0 ? i % 5 : 4 - i % 5;
        nodes[i] = (MapNode){ i, 28 + col * 48, MAP_NODE_BOTTOM - row * 38 };
        if (i > 0) {
            paths[i - 1] = (MapPath){ i - 1, i };
        }
    }
    const StageList list = { stages, 20 };
    const WorldDef world = { "full", "FULL", nodes, 20, paths, 19, 0, NULL, 0 };
    CHECK(world_valid(&world, &list));

    /* A slab is 32 wide and a node's stand is a tile thick: no two overlap. */
    for (int a = 0; a < 20; a++) {
        for (int b = a + 1; b < 20; b++) {
            const bool apart = nodes[a].x + 32 <= nodes[b].x || nodes[b].x + 32 <= nodes[a].x ||
                               nodes[a].y + 16 <= nodes[b].y || nodes[b].y + 16 <= nodes[a].y;
            CHECK(apart);
        }
    }
    /* ...and clearing them in turn opens one more each time. */
    Progress progress;
    bool open[MAP_MAX_NODES];
    progress_init(&progress);
    for (int i = 0; i < 20; i++) {
        CHECK(world_open_nodes(&world, &progress, open) == i + 1);
        progress_clear_stage(&progress, i);
    }
    CHECK(world_open_nodes(&world, &progress, open) == open_count(open));
    CHECK(open_count(open) == 20);
}

static void test_progress_counts_and_remembers(void)
{
    Progress progress;
    progress_init(&progress);
    CHECK(progress.cleared == 0 && progress.last_stage == -1);
    CHECK(!progress_cleared(&progress, 0));
    progress_clear_stage(&progress, 3);
    progress_clear_stage(&progress, 3);                         /* twice is once */
    progress_clear_stage(&progress, 0);
    CHECK(progress_cleared(&progress, 3) && progress_cleared(&progress, 0));
    CHECK(!progress_cleared(&progress, 1));
    CHECK(progress_cleared_count(&progress) == 2);
    CHECK(progress.last_stage == 0);                            /* the one played last */
    /* Out of range is ignored, not wrapped. */
    progress_clear_stage(&progress, -1);
    progress_clear_stage(&progress, PROGRESS_MAX_STAGES);
    CHECK(progress_cleared_count(&progress) == 2);
    CHECK(!progress_cleared(&progress, -1) && !progress_cleared(&progress, PROGRESS_MAX_STAGES));
    progress_clear_stage(&progress, PROGRESS_MAX_STAGES - 1);
    CHECK(progress_cleared(&progress, PROGRESS_MAX_STAGES - 1));
}

static void test_asking_about_nodes_that_are_not_there_is_safe(void)
{
    Progress progress;
    progress_init(&progress);
    CHECK(!world_node_done(&k_world, &progress, -1));
    CHECK(!world_node_done(&k_world, &progress, k_world.node_count));

    WorldDef broken = k_world;
    bool open[MAP_MAX_NODES];
    broken.start = -1;                                  /* no start */
    CHECK(world_open_nodes(&broken, &progress, open) == 0);
    broken.start = broken.node_count;
    CHECK(world_open_nodes(&broken, &progress, open) == 0);
    broken = k_world;
    broken.node_count = MAP_MAX_NODES + 1;              /* more than the map can hold */
    CHECK(world_open_nodes(&broken, &progress, open) == 0);
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        CHECK(!open[i]);
    }
}

/* The user, 2026-12-11: finishing a stage starts the next one at once; only the last built stage has none (the map shows then). */
static void test_the_stage_after_a_cleared_one_is_the_next_built_stage(void)
{
    const StageList list = stage_list();
    const char *const order[] = { "frozen-forest", "ember-caverns", "glimmer-lake", "aurora-ridge", "gingerbread-village", "elf-workshop", "blizzard-pass", "abandoned-mine", "icebound-wreck", "glacier-slide", "reindeer-stables", "snow-fort", "arctic-falls", "clocktower", "hot-springs", "snow-queens-halls", "catacombs", "cold-cemetery" };
    for (int i = 0; i + 1 < (int)(sizeof order / sizeof order[0]); i++) {
        const Stage *next = stage_next(&list, stage_at(&list, stage_find(&list, order[i])));
        CHECK(next != NULL && strcmp(next->key, order[i + 1]) == 0 && !next->coming_soon);
    }
    CHECK(stage_next(&list, stage_at(&list, stage_find(&list, "cold-cemetery"))) == NULL);       /* the Cold Cemetery is the last (the user, 2026-12-22) */
    CHECK(stage_next(&list, stage_at(&list, list.count - 1)) == NULL);                              /* the last row has no next */
    const Stage *slide = stage_at(&list, stage_find(&list, "glacier-slide"));                       /* Glacier Slide: built, on its own theme */
    CHECK(slide != NULL && !slide->coming_soon && slide->theme == LEVEL_THEME_SLIDE);
    const Stage *stables = stage_at(&list, stage_find(&list, "reindeer-stables"));                   /* Reindeer Stables: hooked to the end of Glacier Slide (the user, 2026-12-20) */
    CHECK(stables != NULL && !stables->coming_soon && stables->theme == LEVEL_THEME_STABLES);
    CHECK(stage_next(&list, NULL) == NULL);
    const Stage stranger = { .key = "no-such-stage", .name = "X" };
    CHECK(stage_next(&list, &stranger) == NULL);
}

static void test_a_gated_node_opens_only_when_every_gate_stage_is_cleared(void)
{
    /* k_world: node 3 (stage 2) lies past the crossing; gate it on stages 3 AND 4 (nodes 4 and 5, the crossing's other two ways). */
    static const MapGate gates[] = { { 3, 3 }, { 3, 4 } };
    const WorldDef world = { "gated", "GATED", k_nodes, 6, k_paths, 5, 0, gates, 2 };
    CHECK(world_valid(&world, &k_list));
    Progress progress;
    bool open[MAP_MAX_NODES];
    progress_init(&progress);
    progress_clear_stage(&progress, 0);
    progress_clear_stage(&progress, 1);
    CHECK(world_open_nodes(&world, &progress, open) == 5 && !open[3] && open[4] && open[5]);      /* the road is there; the gate is shut */
    progress_clear_stage(&progress, 3);
    CHECK(world_open_nodes(&world, &progress, open) == 5 && !open[3]);                             /* one of the two is not enough */
    CHECK(!world_path_open(&world, &progress, open, 2, 3));
    progress_clear_stage(&progress, 4);
    CHECK(world_open_nodes(&world, &progress, open) == 6 && open[3]);                              /* both: it opens */
    CHECK(world_path_open(&world, &progress, open, 2, 3));
    /* The real world: Blizzard Pass needs the village AND the workshop, whichever road leads to it. */
    const WorldDef *north = world_get(0);
    const StageList stages = stage_list();
    const int village = stage_find(&stages, "gingerbread-village");
    const int workshop = stage_find(&stages, "elf-workshop");
    const int pass = stage_find(&stages, "blizzard-pass");
    int pass_node = -1;
    for (int i = 0; i < north->node_count; i++) {
        pass_node = north->nodes[i].stage == pass ? i : pass_node;
    }
    CHECK(pass_node >= 0);
    progress_init(&progress);
    for (int i = 0; i < stages.count; i++) {
        progress_clear_stage(&progress, i);
    }
    CHECK(world_open_nodes(north, &progress, open) >= 1 && open[pass_node]);                       /* everything cleared: open */
    progress_init(&progress);
    for (int i = 0; i < stages.count; i++) {
        if (i != workshop && i != pass) {
            progress_clear_stage(&progress, i);
        }
    }
    CHECK(world_open_nodes(north, &progress, open) >= 1 && !open[pass_node]);                      /* the village without the workshop */
    progress_init(&progress);
    for (int i = 0; i < stages.count; i++) {
        if (i != village && i != pass) {
            progress_clear_stage(&progress, i);
        }
    }
    CHECK(world_open_nodes(north, &progress, open) >= 1 && !open[pass_node]);                      /* the workshop without the village */
    /* A gate on a node or a stage that is not there is refused. */
    static const MapGate no_node[] = { { 9, 0 } };
    static const MapGate no_stage[] = { { 0, 9 } };
    static const MapGate negative[] = { { 0, -1 } };
    const WorldDef a = { "w", "W", k_nodes, 6, k_paths, 5, 0, no_node, 1 };
    const WorldDef b = { "w", "W", k_nodes, 6, k_paths, 5, 0, no_stage, 1 };
    const WorldDef c = { "w", "W", k_nodes, 6, k_paths, 5, 0, negative, 1 };
    CHECK(!world_valid(&a, &k_list) && !world_valid(&b, &k_list) && !world_valid(&c, &k_list));
    CHECK(world_valid(&b, NULL));                                                                  /* (no list to check the stage against) */
}

void test_worlds(void)
{
    test_the_stage_after_a_cleared_one_is_the_next_built_stage();
    test_the_stage_table_is_well_formed();
    test_every_real_world_is_valid_and_carries_every_stage_once();
    test_directions_follow_the_longer_way();
    test_neighbours_are_found_both_ways();
    test_clearing_stages_opens_the_way_on();
    test_a_stage_cleared_out_of_reach_opens_nothing();
    test_a_branching_world_opens_each_branch_on_its_own();
    test_a_badly_made_world_is_refused();
    test_a_gated_node_opens_only_when_every_gate_stage_is_cleared();
    test_a_board_holds_twenty_stages();
    test_progress_counts_and_remembers();
    test_asking_about_nodes_that_are_not_there_is_safe();
}
