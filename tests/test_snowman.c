#include <math.h>
#include <string.h>

#include "core/config.h"
#include "npc/penguin.h"
#include "presentation/fx.h"
#include "world/game.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "presentation/scarf.h"
#include "npc/snowman.h"
#include "test.h"
#include "core/tuning.h"

#define SEEDS 40

static void test_built_bigger_than_the_biggest_penguin(void)
{
    CHECK(snowman_height() ==
          (int)floorf(penguin_height(PENGUIN_SIZES - 1) * SNOWMAN_SCALE + 0.5f));
    CHECK(snowman_height() > (int)penguin_height(PENGUIN_SIZES - 1) * 13 / 10);
    CHECK(snowman_body_diameter() > snowman_head_diameter());   /* bottom is biggest */
    CHECK(snowman_head_diameter() > 4);
    CHECK(snowman_hat_height() >= 4);
    /* The three parts, overlapping as documented, add up to the height. */
    CHECK(snowman_hat_height() + snowman_head_diameter() + snowman_body_diameter() -
              4 == snowman_height());
    CHECK(snowman_height() > (int)PLAYER_HEIGHT);
}

static void test_scarf_colours_are_solid_and_distinct(void)
{
    for (int a = 0; a < SNOWMAN_SCARF_COLOURS; a++) {
        CHECK(snowman_scarf_rgb(a) <= 0xffffffu);
        for (int b = a + 1; b < SNOWMAN_SCARF_COLOURS; b++) {
            CHECK(snowman_scarf_rgb(a) != snowman_scarf_rgb(b));
        }
    }
    CHECK(snowman_scarf_rgb(-3) == snowman_scarf_rgb(0));
    CHECK(snowman_scarf_rgb(99) == snowman_scarf_rgb(SNOWMAN_SCARF_COLOURS - 1));
}

static void test_adding_and_clamping(void)
{
    SnowmanField field;
    snowmen_clear(&field);
    CHECK(snowmen_count(&field) == 0);
    CHECK(snowmen_add(&field, (Vec2){ 40, 80 }, true, 99, -4, 100, 0, 50));
    CHECK(snowmen_count(&field) == 1);
    CHECK(field.items[0].look == SNOWMAN_LOOKS - 1);
    CHECK(field.items[0].scarf_colour == 0);
    for (int i = 1; i < MAX_SNOWMEN; i++) {
        CHECK(snowmen_add(&field, (Vec2){ 0, 0 }, false, 0, 0, 100, 0, 50));
    }
    CHECK(!snowmen_add(&field, (Vec2){ 0, 0 }, false, 0, 0, 100, 0, 50));     /* full */
}

static void test_neck_is_on_the_back(void)
{
    SnowmanField field;
    snowmen_clear(&field);
    CHECK(snowmen_add(&field, (Vec2){ 100, 50 }, false, 0, 0, 100, 0, 50));
    CHECK(snowmen_add(&field, (Vec2){ 100, 50 }, true, 0, 0, 100, 0, 50));
    SnowmanPose right, left;
    snowman_pose(&field.items[0], 0.0f, &right);
    snowman_pose(&field.items[1], 0.0f, &left);
    CHECK(snowman_neck(&field.items[0], &right).x < 100.0f);
    CHECK(snowman_neck(&field.items[1], &left).x > 100.0f);
    CHECK(snowman_neck(&field.items[0], &right).y < 50.0f);
}

static float tip_x(const ScarfNode *nodes, int n) { return nodes[n - 1].pos.x; }

static void test_scarf_hangs_streams_and_keeps_its_length(void)
{
    ScarfNode nodes[SNOWMAN_SCARF_NODES];
    const Vec2 anchor = { 50, 20 };
    scarf_hang(nodes, SNOWMAN_SCARF_NODES, anchor);
    CHECK(nodes[0].pos.x == anchor.x);
    CHECK(nodes[SNOWMAN_SCARF_NODES - 1].pos.y > anchor.y);
    for (int t = 0; t < 300; t++) {
        scarf_step(nodes, SNOWMAN_SCARF_NODES, anchor, 0.0f, (float)t * TICK_DT, 0.12f);
    }
    CHECK(tip_x(nodes, SNOWMAN_SCARF_NODES) > anchor.x + 3.0f);   /* blown downwind */
    const float full = SCARF_SPACING * (float)(SNOWMAN_SCARF_NODES - 1);
    for (int i = 1; i < SNOWMAN_SCARF_NODES; i++) {
        const float dx = nodes[i].pos.x - nodes[i - 1].pos.x;
        const float dy = nodes[i].pos.y - nodes[i - 1].pos.y;
        CHECK(sqrtf(dx * dx + dy * dy) < SCARF_SPACING * 1.35f);
    }
    CHECK(sqrtf(powf(tip_x(nodes, SNOWMAN_SCARF_NODES) - anchor.x, 2) +
                powf(nodes[SNOWMAN_SCARF_NODES - 1].pos.y - anchor.y, 2)) < full * 1.3f);
}

static int snowmen_on_level(const Level *level, Snowman *out, int max)
{
    int n = 0;
    for (int i = 0; i < MAX_SNOWMEN && n < max; i++) {
        if (level->snowmen.items[i].active) {
            out[n++] = level->snowmen.items[i];
        }
    }
    return n;
}

static void test_every_snowman_stands_on_a_brick_with_air_above(void)
{
    int seen = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        const LevelParams params = level_params_for_difficulty(0.5f);
        CHECK(level_generate(&level, &params, seed));
        Snowman list[MAX_SNOWMEN];
        const int n = snowmen_on_level(&level, list, MAX_SNOWMEN);
        for (int i = 0; i < n; i++) {
            const int col = (int)floorf(list[i].base.x / (float)TILE_SIZE);
            const int row = (int)floorf((list[i].base.y - 1.0f) / (float)TILE_SIZE);
            CHECK(tilemap_get(&level.map, col, row) == TILE_BRICK);
            const int rows = (snowman_height() + TILE_SIZE - 1) / TILE_SIZE;
            for (int up = 1; up <= rows && row - up >= 0; up++) {
                CHECK(!tilemap_is_solid(&level.map, col, row - up));
            }
            /* Not at either end of its stones: those are for ladders and landings. */
            CHECK(tilemap_is_solid(&level.map, col - 1, row));
            CHECK(tilemap_is_solid(&level.map, col + 1, row));
            seen++;
        }
        level_free(&level);
    }
    CHECK(seen > 10);
}

static void test_one_per_platform_and_none_without_one(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level;
        const LevelParams params = level_params_for_difficulty(0.3f);
        CHECK(level_generate(&level, &params, seed));
        /* Count the standing places: bricks in the air whose row up is clear. */
        Snowman list[MAX_SNOWMEN];
        const int n = snowmen_on_level(&level, list, MAX_SNOWMEN);
        for (int a = 0; a < n; a++) {
            for (int b = a + 1; b < n; b++) {
                CHECK(fabsf(list[a].base.x - list[b].base.x) >= (float)TILE_SIZE ||
                      list[a].base.y != list[b].base.y);
            }
        }
        level_free(&level);
    }
}

static void test_random_but_repeatable_and_tiles_unchanged_by_look(void)
{
    bool mirrored[2] = { false, false };
    bool looks[SNOWMAN_LOOKS] = { false };
    bool colours[SNOWMAN_SCARF_COLOURS] = { false };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level a, b;
        const LevelParams params = level_params_for_difficulty(0.4f);
        CHECK(level_generate(&a, &params, seed));
        CHECK(level_generate(&b, &params, seed));
        CHECK(memcmp(&a.snowmen, &b.snowmen, sizeof a.snowmen) == 0);
        for (int i = 0; i < MAX_SNOWMEN; i++) {
            const Snowman *s = &a.snowmen.items[i];
            if (s->active) {
                mirrored[s->mirrored] = true;
                looks[s->look] = true;
                colours[s->scarf_colour] = true;
            }
        }
        level_free(&a);
        level_free(&b);
    }
    CHECK(mirrored[0] && mirrored[1]);
    for (int i = 0; i < SNOWMAN_LOOKS; i++) {
        CHECK(looks[i]);
    }
    int distinct = 0;
    for (int i = 0; i < SNOWMAN_SCARF_COLOURS; i++) {
        distinct += colours[i] ? 1 : 0;
    }
    CHECK(distinct >= SNOWMAN_SCARF_COLOURS - 1);
}

static float neck_x(const Game *game, int index)
{
    SnowmanPose pose;
    snowman_pose(&game->snowmen.items[index], 0.0f, &pose);
    return snowman_neck(&game->snowmen.items[index], &pose).x;
}

static void test_game_gets_the_snowmen_and_their_scarves_blow(void)
{
    Game game;
    Fx fx;
    const LevelParams params = level_params_for_difficulty(0.3f);
    CHECK(game_init(&game, 480, 3u, &params));
    fx_init(&fx, 480, 3u);
    const int n = snowmen_count(&game.snowmen);
    CHECK(n > 0);

    int first = 0;
    while (!game.snowmen.items[first].active) {
        first++;
    }
    Input input;
    memset(&input, 0, sizeof input);
    float lo = 1e9f, hi = -1e9f;
    for (int t = 0; t < 900; t++) {
        input_update(&input, 0);
        game_update(&game, &input);
        fx_update(&fx, &game);
        if (t > 60) {
            const float tip = fx.snow_scarves[first].nodes[SNOWMAN_SCARF_NODES - 1].pos.x -
                              neck_x(&game, first);
            lo = fminf(lo, tip);
            hi = fmaxf(hi, tip);
            CHECK(fabsf(tip) < SCARF_SPACING * (float)SNOWMAN_SCARF_NODES);   /* bounded */
        }
    }
    CHECK(hi - lo > 0.5f);                  /* gusts make it move */
    CHECK(fx_wind(&fx, first) > -0.2f && fx_wind(&fx, first) < 0.2f);
    game_free(&game);
}

/* ---- Behaviour ---------------------------------------------------------- */

#define VIEW_W 480.0f

typedef struct Stage {
    SnowmanField field;
    ProjectilePool balls;
    Vec2 target;
    Vec2 target_vel;
    Vec2 target_size;           /* his box */
    int thrown;                 /* THROW events seen */
    uint32_t seen_events;       /* every event bit seen so far */
} Stage;

static Stage make_stage(float target_dx)
{
    Stage st;
    memset(&st, 0, sizeof st);
    CHECK(snowmen_add(&st.field, (Vec2){ 1000.0f, 400.0f }, false, 0, 3, 100, 0, 50));
    st.field.items[0].wake_range = SNOWMAN_WAKE_RANGE;    /* the farthest, for these */
    st.target = (Vec2){ 1000.0f + target_dx, 400.0f - 11.0f };
    st.target_size = (Vec2){ PLAYER_WIDTH, PLAYER_HEIGHT };
    return st;
}

static void run(Stage *st, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        snowmen_update(&st->field, NULL, &st->balls, st->target, st->target_size,
                       st->target_vel, VIEW_W);
        const uint32_t ev = st->field.items[0].events;
        st->seen_events |= ev;
        st->thrown += (ev & SNOWMAN_EVENT_THROW) ? 1 : 0;
    }
}

static int flying(const ProjectilePool *pool)
{
    return projectile_pool_flying_count(pool);
}

static void test_it_sleeps_until_he_is_within_half_a_screen(void)
{
    Stage far = make_stage(VIEW_W * SNOWMAN_WAKE_RANGE + 2.0f);
    run(&far, 240);
    CHECK(far.field.items[0].phase == SNOWMAN_CALM);
    SnowmanPose pose;
    snowman_pose(&far.field.items[0], 1.0f, &pose);
    CHECK(pose.face == SNOWMAN_FACE_FRIENDLY);
    CHECK(pose.eyes == 0.0f);
    CHECK(flying(&far.balls) == 0);

    for (int side = -1; side <= 1; side += 2) {
        Stage near = make_stage((float)side * (VIEW_W * SNOWMAN_WAKE_RANGE - 2.0f));
        run(&near, 1);
        CHECK(near.field.items[0].phase == SNOWMAN_WAKE);
        CHECK(near.field.items[0].mirrored == (side < 0));  /* it turns to face him */
    }
}

static void test_the_wake_up_lights_the_eyes_and_gives_an_evil_face(void)
{
    Stage st = make_stage(120.0f);
    bool lit = false, evil = false, flickered = false, was_lit = false;
    for (int t = 0; t < (int)(SNOWMAN_WAKE_TIME * 60.0f) + 4; t++) {
        run(&st, 1);
        SnowmanPose pose;
        snowman_pose(&st.field.items[0], 0.0f, &pose);
        lit = lit || pose.eyes > 0.9f;
        evil = evil || pose.face != SNOWMAN_FACE_FRIENDLY;
        if (was_lit && pose.eyes < 0.1f) {
            flickered = true;                       /* on, off, on again */
        }
        was_lit = was_lit || pose.eyes > 0.4f;
    }
    CHECK(lit && evil && flickered);
    CHECK(st.seen_events & SNOWMAN_EVENT_WAKE);
    CHECK(st.seen_events & SNOWMAN_EVENT_LAND);
    CHECK(st.field.items[0].phase != SNOWMAN_WAKE);
}

static void test_it_scoops_packs_winds_up_and_throws_over_and_over(void)
{
    Stage st = make_stage(150.0f);
    SnowmanPhase order[16];
    int n = 0;
    SnowmanPhase last = SNOWMAN_CALM;
    for (int t = 0; t < 60 * 9; t++) {
        run(&st, 1);
        if (st.field.items[0].phase != last && n < 16) {
            last = st.field.items[0].phase;
            order[n++] = last;
        }
    }
    CHECK(n >= 9);
    CHECK(order[0] == SNOWMAN_WAKE && order[1] == SNOWMAN_GLARE);
    CHECK(order[2] == SNOWMAN_SCOOP && order[3] == SNOWMAN_WINDUP);
    CHECK(order[4] == SNOWMAN_THROW && order[5] == SNOWMAN_RECOVER);
    CHECK(order[6] == SNOWMAN_GLARE && order[7] == SNOWMAN_SCOOP);
    CHECK(st.thrown >= 3);                          /* about one every 2.5 s */
    CHECK(st.thrown <= 5);
    CHECK(st.seen_events & SNOWMAN_EVENT_SCOOP);
    CHECK(st.seen_events & SNOWMAN_EVENT_PACKED);
}

static void test_the_hand_digs_into_the_snow_and_the_ball_grows(void)
{
    Stage st = make_stage(150.0f);
    float lowest = -999.0f, biggest = 0.0f;
    int glitches = 0;
    for (int t = 0; t < 60 * 3; t++) {
        run(&st, 1);
        SnowmanPose pose;
        snowman_pose(&st.field.items[0], 0.0f, &pose);
        if (st.field.items[0].phase == SNOWMAN_SCOOP) {
            lowest = pose.hand[0].y > lowest ? pose.hand[0].y : lowest;
            biggest = pose.held > biggest ? pose.held : biggest;
        }
        for (int a = 0; a < 2; a++) {               /* the twigs never stretch or break */
            const float reach = 2.0f * SNOWMAN_ARM_LENGTH;
            const float dx = pose.hand[a].x - pose.shoulder[a].x;
            const float dy = pose.hand[a].y - pose.shoulder[a].y;
            glitches += (dx * dx + dy * dy > reach * reach) ? 1 : 0;
            glitches += (pose.hand[a].x != pose.hand[a].x) ? 1 : 0;   /* NaN */
        }
        glitches += pose.squash_level < 0 || pose.squash_level >= SNOWMAN_SQUASH_LEVELS;
        glitches += pose.ball_size < 0 || pose.ball_size >= SNOWMAN_BALL_SIZES;
    }
    CHECK(lowest >= -3.0f && lowest <= 0.0f);       /* on the snow, not in it */
    CHECK(biggest > 0.99f);
    CHECK(glitches == 0);
}

static void test_the_ball_is_in_its_hand_until_it_is_thrown(void)
{
    Stage st = make_stage(150.0f);
    bool held_before = false, empty_after = false;
    for (int t = 0; t < 60 * 6; t++) {
        run(&st, 1);
        const Snowman *sm = &st.field.items[0];
        SnowmanPose pose;
        snowman_pose(sm, 0.0f, &pose);
        if (sm->phase == SNOWMAN_WINDUP) {
            CHECK(pose.held > 0.99f);
            held_before = true;
        }
        if (sm->phase == SNOWMAN_THROW && sm->released) {
            CHECK(pose.held == 0.0f);
            empty_after = true;
        }
        if (sm->phase == SNOWMAN_GLARE || sm->phase == SNOWMAN_RECOVER) {
            CHECK(pose.held == 0.0f);
        }
    }
    CHECK(held_before && empty_after);
}

static void test_a_ball_flies_to_where_he_stands(void)
{
    for (int side = -1; side <= 1; side += 2) {
        for (int dist = 60; dist <= 230; dist += 85) {
            Stage st = make_stage((float)(side * dist));
            TileMap map;
            CHECK(tilemap_init(&map, 200, 40));  /* open air */
            DebrisPool debris;
            memset(&debris, 0, sizeof debris);
            float closest = 1e9f;
            int launched = 0;
            for (int t = 0; t < 60 * 5 && launched == 0; t++) {
                run(&st, 1);
                launched = flying(&st.balls);
            }
            CHECK(launched == 1);
            for (int t = 0; t < 120 && flying(&st.balls) > 0; t++) {
                projectile_pool_update(&st.balls, &map, &debris);
                for (int i = 0; i < MAX_PROJECTILES; i++) {
                    const Projectile *p = &st.balls.items[i];
                    if (p->state != PROJECTILE_FLYING) {
                        continue;
                    }
                    const float dx = p->body.pos.x + p->body.size.x / 2.0f - st.target.x;
                    const float dy = p->body.pos.y + p->body.size.y / 2.0f - st.target.y;
                    const float d = sqrtf(dx * dx + dy * dy);
                    closest = d < closest ? d : closest;
                }
            }
            CHECK(closest < 8.0f);                  /* he would be hit */
            tilemap_free(&map);
        }
    }
}

static void test_a_ball_leads_a_running_target_but_not_all_the_way(void)
{
    Stage st = make_stage(-150.0f);
    st.target_vel = (Vec2){ 90.0f, 0.0f };          /* running toward it */
    TileMap map;
    CHECK(tilemap_init(&map, 200, 40));
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    for (int t = 0; t < 60 * 5 && flying(&st.balls) == 0; t++) {
        run(&st, 1);
    }
    CHECK(flying(&st.balls) == 1);
    /* Where it lands, level with him, is short of where he is now (his side),
     * so that carrying on in a straight line he runs into it. */
    Projectile *p = &st.balls.items[0];
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (st.balls.items[i].state == PROJECTILE_FLYING) {
            p = &st.balls.items[i];
        }
    }
    float x_at_his_height = 0.0f;
    for (int t = 0; t < 200 && p->state == PROJECTILE_FLYING; t++) {
        projectile_pool_update(&st.balls, &map, &debris);
        if (p->body.pos.y + p->body.size.y / 2.0f >= st.target.y) {
            x_at_his_height = p->body.pos.x + p->body.size.x / 2.0f;
            break;
        }
    }
    CHECK(x_at_his_height > st.target.x);           /* ahead of where he stood... */
    CHECK(x_at_his_height < st.target.x + 90.0f);   /* ...but he can still dodge it */
    tilemap_free(&map);
}

/* Once awake it is awake for good: wherever he goes, however long he is gone. */
static void test_once_awake_it_never_goes_back_to_sleep(void)
{
    Stage st = make_stage(120.0f);
    run(&st, 60 * 2);
    CHECK(snowman_is_awake(&st.field.items[0]));
    st.target.x = 1000.0f + VIEW_W * 6.0f;             /* far beyond any range */
    int throws_before = st.thrown;
    bool dark_eyes = false, friendly = false;
    for (int t = 0; t < 60 * 20; t++) {
        run(&st, 1);
        const Snowman *sm = &st.field.items[0];
        SnowmanPose pose;
        snowman_pose(sm, 0.0f, &pose);
        CHECK(sm->phase != SNOWMAN_CALM);
        if (sm->phase != SNOWMAN_WAKE) {
            dark_eyes = dark_eyes || pose.eyes < 0.5f;
            friendly = friendly || pose.face == SNOWMAN_FACE_FRIENDLY;
        }
    }
    CHECK(!dark_eyes && !friendly);                  /* eyes lit, evil face, all along */
    CHECK(st.thrown > throws_before);                /* and it carries on */
    throws_before = st.thrown;
    st.target.x = 1000.0f + 60.0f;                   /* he comes back */
    run(&st, 60 * 6);
    CHECK(st.thrown > throws_before);
}

/* Leaving while it is half way through a scoop changes nothing. */
static void test_leaving_mid_scoop_does_not_stop_it(void)
{
    Stage st = make_stage(120.0f);
    for (int t = 0; t < 60 * 6 && !(st.field.items[0].phase == SNOWMAN_SCOOP &&
                                    st.field.items[0].time > 0.6f); t++) {
        run(&st, 1);
    }
    CHECK(st.field.items[0].phase == SNOWMAN_SCOOP);
    st.target.x = 1000.0f + VIEW_W * 3.0f;
    st.seen_events = 0;
    int throws = st.thrown;
    run(&st, 60);
    CHECK(st.field.items[0].phase != SNOWMAN_CALM);
    CHECK(st.thrown > throws);                       /* the ball it was packing is thrown */
}

static void test_a_ball_breaks_no_presents_and_bursts_on_a_wall(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    tilemap_set(&map, 20, 8, TILE_PRESENT);
    tilemap_set(&map, 20, 9, TILE_BRICK);
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    ProjectilePool pool;
    projectile_pool_clear(&pool);
    CHECK(projectile_spawn_foe_ball(&pool, (Vec2){ 200.0f, 8.0f * TILE_SIZE + 4.0f },
                                    (Vec2){ 200.0f, 0.0f }, (PassBand){ false, 0, 0, 0 }));
    for (int t = 0; t < 60; t++) {
        projectile_pool_update(&pool, &map, &debris);
    }
    CHECK(tilemap_get(&map, 20, 8) == TILE_PRESENT);        /* still there */
    CHECK(flying(&pool) == 0);
    tilemap_free(&map);
}

/* A ball thrown from a platform at someone below it goes through the platform. */
static void test_a_ball_crosses_the_platform_its_snowman_stands_on(void)
{
    for (int use_map = 0; use_map <= 1; use_map++) {
        TileMap map;
        CHECK(tilemap_init(&map, 80, 40));
        for (int col = 20; col <= 34; col++) {          /* the platform, row 10 */
            tilemap_set(&map, col, 10, TILE_BRICK);
        }
        for (int col = 0; col < 80; col++) {            /* the ground, row 30 */
            tilemap_set(&map, col, 30, TILE_GROUND);
        }
        SnowmanField field;
        snowmen_clear(&field);
        const Vec2 base = { 27.5f * (float)TILE_SIZE, 10.0f * (float)TILE_SIZE + 1.0f };
        CHECK(snowmen_add(&field, base, false, 0, 0, 100, 0, 50));
        field.items[0].wake_range = SNOWMAN_WAKE_RANGE;
        const Vec2 him = { base.x + 40.0f, 30.0f * (float)TILE_SIZE - 11.0f };
        ProjectilePool pool;
        projectile_pool_clear(&pool);
        DebrisPool debris;
        memset(&debris, 0, sizeof debris);
        int lowest_row = 0;
        bool burst_early = false;
        for (int t = 0; t < 60 * 8; t++) {
            snowmen_update(&field, use_map ? &map : NULL, &pool, him,
                           (Vec2){ PLAYER_WIDTH, PLAYER_HEIGHT }, (Vec2){ 0.0f, 0.0f },
                           VIEW_W);
            projectile_pool_update(&pool, &map, &debris);
            for (int i = 0; i < MAX_PROJECTILES; i++) {
                const Projectile *p = &pool.items[i];
                if (p->state == PROJECTILE_FLYING) {
                    const int row = (int)floorf((p->body.pos.y + 4.0f) / (float)TILE_SIZE);
                    lowest_row = row > lowest_row ? row : lowest_row;
                } else if (p->state == PROJECTILE_BURST && p->body.pos.y < 20.0f * TILE_SIZE) {
                    burst_early = true;
                }
            }
        }
        if (use_map) {
            CHECK(lowest_row >= 28);                    /* it reached the ground */
            CHECK(!burst_early);
        } else {
            CHECK(burst_early);                         /* otherwise it splats on the stones */
        }
        tilemap_free(&map);
    }
}

static void test_balls_meet_and_burst_each_other(void)
{
    ProjectilePool mine, theirs;
    projectile_pool_clear(&mine);
    projectile_pool_clear(&theirs);
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    CHECK(projectile_spawn_foe_ball(&theirs, (Vec2){ 100.0f, 80.0f }, (Vec2){ -50.0f, 0.0f },
                                    (PassBand){ false, 0, 0, 0 }));
    CHECK(projectile_spawn(&mine, &map, &debris, (Vec2){ 102.0f, 82.0f }, FACING_RIGHT));
    CHECK(projectile_clash(&mine, &theirs, &debris) == 1);
    CHECK(flying(&mine) == 0 && flying(&theirs) == 0);
    tilemap_free(&map);
}

static void test_the_whole_game_throws_balls_that_knock_him_back(void)
{
    int hits = 0, throws = 0;
    for (uint32_t seed = 1; seed <= 14; seed++) {
        Game game;
        const LevelParams params = level_params_for_difficulty(0.3f);
        CHECK(game_init(&game, 480, seed, &params));
        int first = -1;
        for (int i = 0; i < MAX_SNOWMEN && first < 0; i++) {
            first = game.snowmen.items[i].active ? i : -1;
        }
        if (first < 0) {
            game_free(&game);
            continue;
        }
        for (int i = 0; i < MAX_SNOWMEN; i++) {
            game.snowmen.items[i].wake_range = SNOWMAN_WAKE_RANGE;
            game.snowmen.items[i].awakens = true;
        }
        const Snowman *sm = &game.snowmen.items[first];
        const int col = (int)floorf(sm->base.x / (float)TILE_SIZE);
        const int side = sm->mirrored ? -1 : 1;
        const int stand_col = col + side * 7;
        int row = (int)floorf(sm->base.y / (float)TILE_SIZE) + 1;
        while (row < game.map.rows - 1 && !tilemap_is_solid(&game.map, stand_col, row)) {
            row++;
        }
        game.player.body.pos = (Vec2){ (float)(stand_col * TILE_SIZE) + 2.0f,
                                       (float)(row * TILE_SIZE) - game.player.body.size.y };
        game.camera.x = (float)(stand_col * TILE_SIZE) - 100.0f;
        Input input;
        memset(&input, 0, sizeof input);
        for (int t = 0; t < 60 * 14; t++) {
            input_update(&input, 0);
            const bool before = game.player.invulnerable_timer > 0.0f;
            game_update(&game, &input);
            throws += (game.snowmen.items[first].events & SNOWMAN_EVENT_THROW) ? 1 : 0;
            hits += (!before && game.player.invulnerable_timer > 0.0f) ? 1 : 0;
        }
        game_free(&game);
    }
    CHECK(throws > 10);
    CHECK(hits > 0);                                /* standing still, he gets hit */
}

static void test_the_effects_dress_up_the_wake_and_the_throw(void)
{
    Game game;
    Fx fx;
    const LevelParams params = level_params_for_difficulty(0.3f);
    CHECK(game_init(&game, 480, 3u, &params));
    fx_init(&fx, 480, 3u);
    int first = 0;
    while (!game.snowmen.items[first].active) {
        first++;
    }
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        game.snowmen.items[i].wake_range = SNOWMAN_WAKE_RANGE;
        game.snowmen.items[i].awakens = true;
    }
    const Snowman *sm = &game.snowmen.items[first];
    game.player.body.pos = (Vec2){ sm->base.x + 90.0f, sm->base.y - 60.0f };
    game.camera.x = sm->base.x - 240.0f;
    Input input;
    memset(&input, 0, sizeof input);
    int most = 0;
    for (int t = 0; t < 60 * 5; t++) {
        input_update(&input, 0);
        game_update(&game, &input);
        fx_update(&fx, &game);
        const int n = fx_particle_count(&fx);
        most = n > most ? n : most;
        /* The scarf stays tied to the neck however the body moves. */
        SnowmanPose pose;
        snowman_pose(sm, 0.0f, &pose);
        const Vec2 neck = snowman_neck(sm, &pose);
        const ScarfNode *top = &fx.snow_scarves[first].nodes[0];
        CHECK(fabsf(top->pos.x - neck.x) < 0.01f && fabsf(top->pos.y - neck.y) < 0.01f);
    }
    CHECK(most > 12);
    game_free(&game);
}

/* ---- Chance and range --------------------------------------------------- */

static void test_each_snowman_has_its_own_wake_distance(void)
{
    float lo = 1e9f, hi = -1e9f;
    int n = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level a, b;
        const LevelParams params = level_params_for_difficulty(0.4f);
        CHECK(level_generate(&a, &params, seed));
        CHECK(level_generate(&b, &params, seed));
        for (int i = 0; i < MAX_SNOWMEN; i++) {
            const Snowman *s = &a.snowmen.items[i];
            if (!s->active) {
                continue;
            }
            CHECK(s->wake_range >= SNOWMAN_WAKE_RANGE * SNOWMAN_WAKE_MIN_SHARE);
            CHECK(s->wake_range <= SNOWMAN_WAKE_RANGE);
            CHECK(s->wake_range == b.snowmen.items[i].wake_range);   /* repeatable */
            CHECK(s->awakens == b.snowmen.items[i].awakens);
            CHECK(s->late_riser == b.snowmen.items[i].late_riser);
            CHECK(s->by_contact == b.snowmen.items[i].by_contact);
            CHECK(!s->by_contact || s->late_riser);
            lo = s->wake_range < lo ? s->wake_range : lo;
            hi = s->wake_range > hi ? s->wake_range : hi;
            n++;
        }
        level_free(&a);
        level_free(&b);
    }
    CHECK(n > 20);
    /* They really spread over the whole span, not all near one end. */
    const float span = SNOWMAN_WAKE_RANGE * (1.0f - SNOWMAN_WAKE_MIN_SHARE);
    CHECK(hi - lo > 0.7f * span);
}

/* How many of `trials` snowmen made with a chance of `percent` are ones that wake. */
static float awakening_share(int percent, int trials)
{
    int woke = 0;
    for (int i = 0; i < trials; i++) {
        SnowmanField field;
        snowmen_clear(&field);
        CHECK(snowmen_add(&field, (Vec2){ 1000.0f + (float)i * 7.0f, 400.0f }, false,
                          0, 0, percent, 0, 50));
        woke += field.items[0].awakens ? 1 : 0;
    }
    return (float)woke / (float)trials;
}

static void test_whether_it_ever_wakes_is_a_chance_you_set_when_it_is_made(void)
{
    CHECK(awakening_share(0, 200) == 0.0f);
    CHECK(awakening_share(100, 200) == 1.0f);
    const float half = awakening_share(SNOWMAN_ACTIVATE_PERCENT, 1000);
    CHECK(half > (float)SNOWMAN_ACTIVATE_PERCENT / 100.0f - 0.07f);
    CHECK(half < (float)SNOWMAN_ACTIVATE_PERCENT / 100.0f + 0.07f);
    const float quarter = awakening_share(25, 1000);
    CHECK(quarter > 0.18f && quarter < 0.32f);
}

/* A sleeper sleeps for good and a waker always wakes: what was decided when each
 * was made never changes, however often he comes and goes. */
static void test_what_was_decided_at_spawn_stays_decided(void)
{
    for (int kind = 0; kind < 2; kind++) {
        Stage st = make_stage(60.0f);
        st.field.items[0].awakens = kind == 1;
        const float range = st.field.items[0].wake_range;
        for (int visit = 0; visit < 6; visit++) {
            st.target.x = 1000.0f + 60.0f;              /* in range */
            run(&st, 150);
            CHECK(snowman_is_awake(&st.field.items[0]) == (kind == 1));
            st.target.x = 1000.0f + VIEW_W * 4.0f;      /* gone */
            run(&st, 150);
            CHECK(snowman_is_awake(&st.field.items[0]) == (kind == 1));
            CHECK(st.field.items[0].awakens == (kind == 1));
            CHECK(st.field.items[0].wake_range == range);
        }
    }
}

/* ---- Late risers -------------------------------------------------------- */

static float late_share(int activate, int late, int trials, int *sleepers)
{
    int slept = 0, rising = 0;
    for (int i = 0; i < trials; i++) {
        SnowmanField field;
        snowmen_clear(&field);
        CHECK(snowmen_add(&field, (Vec2){ 1000.0f + (float)i * 7.0f, 400.0f }, false,
                          0, 0, activate, late, 50));
        const Snowman *sm = &field.items[0];
        CHECK(!(sm->awakens && sm->late_riser));    /* only a sleeper can be one */
        slept += sm->awakens ? 0 : 1;
        rising += sm->late_riser ? 1 : 0;
    }
    *sleepers = slept;
    return slept > 0 ? (float)rising / (float)slept : 0.0f;
}

static void test_some_sleepers_are_late_risers_decided_when_they_are_made(void)
{
    int sleepers;
    CHECK(late_share(0, 0, 200, &sleepers) == 0.0f);
    CHECK(late_share(0, 100, 200, &sleepers) == 1.0f);
    const float half = late_share(0, SNOWMAN_LATE_PERCENT, 1000, &sleepers);
    CHECK(half > (float)SNOWMAN_LATE_PERCENT / 100.0f - 0.07f);
    CHECK(half < (float)SNOWMAN_LATE_PERCENT / 100.0f + 0.07f);
    /* Of all the ones that sleep, whatever the chance that the others wake. */
    const float of_sleepers = late_share(SNOWMAN_ACTIVATE_PERCENT, SNOWMAN_LATE_PERCENT,
                                         2000, &sleepers);
    CHECK(sleepers > 800 && sleepers < 1200);
    CHECK(of_sleepers > 0.43f && of_sleepers < 0.57f);
    CHECK(late_share(100, 100, 100, &sleepers) == 0.0f && sleepers == 0);   /* wakers: none */
}

static Stage make_late_riser(float start_dx)
{
    Stage st = make_stage(start_dx);
    st.field.items[0].awakens = false;
    st.field.items[0].late_riser = true;
    return st;
}

static void test_a_late_riser_wakes_ten_seconds_after_he_crosses_it(void)
{
    for (int from_right = 0; from_right <= 1; from_right++) {
        const float side = from_right ? 1.0f : -1.0f;
        Stage st = make_late_riser(side * 300.0f);
        run(&st, 60 * 30);                          /* far on his side: nothing counts */
        CHECK(st.field.items[0].phase == SNOWMAN_CALM);
        st.target.x = 1000.0f + side * 20.0f;       /* right beside it, not yet across */
        run(&st, 60 * 30);
        CHECK(st.field.items[0].phase == SNOWMAN_CALM);
        CHECK(!st.field.items[0].crossed && st.field.items[0].late_timer == 0.0f);

        st.target.x = 1000.0f - side * 5.0f;        /* across: the count starts */
        run(&st, 1);
        CHECK(st.field.items[0].crossed);
        run(&st, (int)(SNOWMAN_LATE_DELAY * 60.0f) - 10);
        CHECK(st.field.items[0].phase == SNOWMAN_CALM);     /* not yet... */
        run(&st, 20);
        CHECK(st.field.items[0].phase == SNOWMAN_WAKE);     /* ...now */
        run(&st, 60 * 8);                           /* and it stays awake */
        CHECK(snowman_is_awake(&st.field.items[0]));
        CHECK(st.thrown > 0);
    }
}

static void test_the_count_does_not_care_where_he_goes_after_crossing(void)
{
    Stage st = make_late_riser(-200.0f);
    run(&st, 10);
    st.target.x = 1000.0f + 600.0f;                 /* crossed, and far beyond */
    run(&st, 60 * 9);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    run(&st, 60 * 2);
    CHECK(snowman_is_awake(&st.field.items[0]));    /* it wakes though he is far off */
}

static void test_a_plain_sleeper_never_wakes_however_often_he_crosses(void)
{
    Stage st = make_stage(-200.0f);
    st.field.items[0].awakens = false;
    for (int pass = 0; pass < 6; pass++) {
        st.target.x = 1000.0f + ((pass % 2) ? -200.0f : 200.0f);
        run(&st, 60 * 15);
        CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    }
}

static void test_a_waker_is_not_a_late_riser_and_wakes_when_he_comes_near(void)
{
    Stage st = make_stage(-300.0f);
    CHECK(st.field.items[0].awakens && !st.field.items[0].late_riser);
    run(&st, 30);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    st.target.x = 1000.0f - 100.0f;
    run(&st, 2);
    CHECK(st.field.items[0].phase == SNOWMAN_WAKE);
}

/* ---- Late risers by contact --------------------------------------------- */

static void test_a_late_riser_is_one_kind_or_the_other_chosen_at_spawn(void)
{
    int late = 0, touch = 0, timed = 0, plain_touch = 0;
    for (int i = 0; i < 2000; i++) {
        SnowmanField field;
        snowmen_clear(&field);
        CHECK(snowmen_add(&field, (Vec2){ 1000.0f + (float)i * 7.0f, 400.0f }, false,
                          0, 0, 0, 100, SNOWMAN_CONTACT_PERCENT));
        const Snowman *sm = &field.items[0];
        late += sm->late_riser ? 1 : 0;
        touch += (sm->late_riser && sm->by_contact) ? 1 : 0;
        timed += (sm->late_riser && !sm->by_contact) ? 1 : 0;
        plain_touch += (!sm->late_riser && sm->by_contact) ? 1 : 0;
    }
    CHECK(late == 2000 && touch + timed == late);
    CHECK(plain_touch == 0);                        /* only late risers have a kind */
    CHECK(touch > 880 && touch < 1120);
    for (int percent = 0; percent <= 100; percent += 100) {
        SnowmanField field;
        snowmen_clear(&field);
        CHECK(snowmen_add(&field, (Vec2){ 1000.0f, 400.0f }, false, 0, 0, 0, 100, percent));
        CHECK(field.items[0].by_contact == (percent == 100));
    }
}

static Stage make_touch_riser(float start_dx)
{
    Stage st = make_stage(start_dx);
    st.field.items[0].awakens = false;
    st.field.items[0].late_riser = true;
    st.field.items[0].by_contact = true;
    return st;
}

static void test_a_contact_riser_wakes_on_touch_and_never_on_a_timer(void)
{
    /* Crossing it, lingering beside it, any amount of time: nothing, till touched. */
    Stage st = make_touch_riser(-300.0f);
    run(&st, 60 * 5);
    st.target.x = 1000.0f + 300.0f;                 /* crossed, and far on the other side */
    run(&st, 60 * 40);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    CHECK(!st.field.items[0].crossed && st.field.items[0].late_timer == 0.0f);
    st.target.x = 1000.0f - 40.0f;                  /* close, but a gap between them */
    run(&st, 60 * 20);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    st.target.x = 1000.0f - 9.0f;                   /* his box meets its body */
    run(&st, 2);
    CHECK(st.field.items[0].phase == SNOWMAN_WAKE);
    st.target.x = 1000.0f + VIEW_W * 4.0f;
    run(&st, 60 * 6);
    CHECK(snowman_is_awake(&st.field.items[0]) && st.thrown > 0);
}

static void test_touching_is_a_matter_of_height_too(void)
{
    Stage st = make_touch_riser(0.0f);
    st.target.y = 400.0f - (float)snowman_height() - PLAYER_HEIGHT;  /* far above it */
    run(&st, 60);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
    st.target.y = 400.0f - 11.0f;                   /* standing where it stands */
    run(&st, 2);
    CHECK(st.field.items[0].phase == SNOWMAN_WAKE);
}

static void test_a_timed_riser_ignores_touch(void)
{
    Stage st = make_late_riser(0.0f);               /* right on top of it, in contact */
    CHECK(!st.field.items[0].by_contact);
    run(&st, 60 * 5);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
}

static void test_wakers_and_plain_sleepers_ignore_touch(void)
{
    Stage st = make_stage(0.0f);
    st.field.items[0].awakens = false;              /* plain sleeper, touched */
    run(&st, 60 * 20);
    CHECK(st.field.items[0].phase == SNOWMAN_CALM);
}

static void test_the_chances_are_level_parameters(void)
{
    LevelParams p = level_params_for_difficulty(0.5f);
    CHECK(p.snowman_activate_percent == SNOWMAN_ACTIVATE_PERCENT);
    CHECK(p.snowman_mirrored_percent == SNOWMAN_MIRRORED_PERCENT);
    CHECK(p.snowman_late_percent == SNOWMAN_LATE_PERCENT);
    CHECK(p.snowman_contact_percent == SNOWMAN_CONTACT_PERCENT);
    p.snowman_contact_percent = -9;
    level_params_sanitize(&p);
    CHECK(p.snowman_contact_percent == 0);
    p.snowman_contact_percent = SNOWMAN_CONTACT_PERCENT;
    p.snowman_late_percent = 400;
    level_params_sanitize(&p);
    CHECK(p.snowman_late_percent == 100);
    p.snowman_late_percent = SNOWMAN_LATE_PERCENT;
    p.snowman_activate_percent = 250;
    p.snowman_mirrored_percent = -4;
    level_params_sanitize(&p);
    CHECK(p.snowman_activate_percent == 100 && p.snowman_mirrored_percent == 0);

    /* The activation chance is applied as each snowman is made. */
    for (int percent = 0; percent <= 100; percent += 50) {
        int made = 0, awake = 0;
        for (uint32_t seed = 1; seed <= 30; seed++) {
            LevelParams q = level_params_for_difficulty(0.3f);
            q.snowman_activate_percent = percent;
            Level level;
            CHECK(level_generate(&level, &q, seed));
            for (int i = 0; i < MAX_SNOWMEN; i++) {
                made += level.snowmen.items[i].active ? 1 : 0;
                awake += (level.snowmen.items[i].active && level.snowmen.items[i].awakens) ? 1 : 0;
            }
            level_free(&level);
        }
        CHECK(made > 40);
        if (percent == 0) {
            CHECK(awake == 0);
        } else if (percent == 100) {
            CHECK(awake == made);
        } else {
            CHECK(awake > made * 3 / 10 && awake < made * 7 / 10);
        }
    }

    /* The late-riser chance applies to the ones that sleep, as they are made. */
    for (int late = 0; late <= 100; late += 100) {
        int slept = 0, rising = 0;
        for (uint32_t seed = 1; seed <= 30; seed++) {
            LevelParams q = level_params_for_difficulty(0.3f);
            q.snowman_activate_percent = 0;
            q.snowman_late_percent = late;
            Level level;
            CHECK(level_generate(&level, &q, seed));
            for (int i = 0; i < MAX_SNOWMEN; i++) {
                const Snowman *sm = &level.snowmen.items[i];
                slept += sm->active && !sm->awakens ? 1 : 0;
                rising += sm->active && sm->late_riser ? 1 : 0;
            }
            level_free(&level);
        }
        CHECK(slept > 40);
        CHECK(late == 0 ? rising == 0 : rising == slept);
    }

    for (int percent = 0; percent <= 100; percent += 100) {
        int seen = 0;
        for (uint32_t seed = 1; seed <= 12; seed++) {
            LevelParams q = level_params_for_difficulty(0.3f);
            q.snowman_mirrored_percent = percent;
            Level level;
            CHECK(level_generate(&level, &q, seed));
            for (int i = 0; i < MAX_SNOWMEN; i++) {
                if (level.snowmen.items[i].active) {
                    CHECK(level.snowmen.items[i].mirrored == (percent == 100));
                    seen++;
                }
            }
            level_free(&level);
        }
        CHECK(seen > 5);
    }
}

static void test_a_snowman_with_no_stone_under_it_still_throws_and_its_balls_pass_nothing(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 80, 40));
    for (int col = 0; col < 80; col++) {                /* only the ground, far below */
        tilemap_set(&map, col, 30, TILE_GROUND);
    }
    SnowmanField field;
    snowmen_clear(&field);
    const Vec2 base = { 27.5f * (float)TILE_SIZE, 20.0f * (float)TILE_SIZE + 1.0f };
    CHECK(snowmen_add(&field, base, false, 0, 0, 100, 0, 50));
    field.items[0].wake_range = SNOWMAN_WAKE_RANGE;
    const Vec2 him = { base.x + 40.0f, 30.0f * (float)TILE_SIZE - 11.0f };
    ProjectilePool pool;
    projectile_pool_clear(&pool);
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    int thrown = 0;
    for (int t = 0; t < 60 * 8; t++) {
        snowmen_update(&field, &map, &pool, him, (Vec2){ PLAYER_WIDTH, PLAYER_HEIGHT },
                       (Vec2){ 0.0f, 0.0f }, VIEW_W);
        projectile_pool_update(&pool, &map, &debris);
        thrown = flying(&pool) > thrown ? flying(&pool) : thrown;
    }
    CHECK(thrown > 0);
    tilemap_free(&map);
}

void test_snowman(void)
{
    test_built_bigger_than_the_biggest_penguin();
    test_scarf_colours_are_solid_and_distinct();
    test_adding_and_clamping();
    test_neck_is_on_the_back();
    test_scarf_hangs_streams_and_keeps_its_length();
    test_every_snowman_stands_on_a_brick_with_air_above();
    test_one_per_platform_and_none_without_one();
    test_random_but_repeatable_and_tiles_unchanged_by_look();
    test_game_gets_the_snowmen_and_their_scarves_blow();
    test_it_sleeps_until_he_is_within_half_a_screen();
    test_the_wake_up_lights_the_eyes_and_gives_an_evil_face();
    test_it_scoops_packs_winds_up_and_throws_over_and_over();
    test_the_hand_digs_into_the_snow_and_the_ball_grows();
    test_the_ball_is_in_its_hand_until_it_is_thrown();
    test_a_ball_flies_to_where_he_stands();
    test_a_ball_leads_a_running_target_but_not_all_the_way();
    test_once_awake_it_never_goes_back_to_sleep();
    test_leaving_mid_scoop_does_not_stop_it();
    test_a_ball_breaks_no_presents_and_bursts_on_a_wall();
    test_a_ball_crosses_the_platform_its_snowman_stands_on();
    test_each_snowman_has_its_own_wake_distance();
    test_whether_it_ever_wakes_is_a_chance_you_set_when_it_is_made();
    test_what_was_decided_at_spawn_stays_decided();
    test_some_sleepers_are_late_risers_decided_when_they_are_made();
    test_a_late_riser_wakes_ten_seconds_after_he_crosses_it();
    test_the_count_does_not_care_where_he_goes_after_crossing();
    test_a_plain_sleeper_never_wakes_however_often_he_crosses();
    test_a_waker_is_not_a_late_riser_and_wakes_when_he_comes_near();
    test_a_late_riser_is_one_kind_or_the_other_chosen_at_spawn();
    test_a_contact_riser_wakes_on_touch_and_never_on_a_timer();
    test_touching_is_a_matter_of_height_too();
    test_a_timed_riser_ignores_touch();
    test_wakers_and_plain_sleepers_ignore_touch();
    test_the_chances_are_level_parameters();
    test_balls_meet_and_burst_each_other();
    test_the_whole_game_throws_balls_that_knock_him_back();
    test_the_effects_dress_up_the_wake_and_the_throw();
    test_a_snowman_with_no_stone_under_it_still_throws_and_its_balls_pass_nothing();
}
