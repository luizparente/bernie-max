/*
 * test_witch.c - The witch on her broom at the end of Aurora Ridge (npc/witch.h, world/game_witch.h): her script across the screen, her loop, her size,
 * her laugh and its "ha"s, when she starts, that she starts once and leaves, and that she never touches the plane.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/witch.h"
#include "test.h"
#include "world/game.h"
#include "world/game_witch.h"
#include "world/levelgen.h"
#include "world/plane.h"
#include "world/stage.h"

#define VIEW_W 480

static void test_her_path_runs_from_beyond_the_right_edge_to_beyond_the_left_small_big_small(void)
{
    const WitchPath begin = witch_path(0.0f, (float)VIEW_W);
    const WitchPath end = witch_path(WITCH_SECONDS, (float)VIEW_W);
    CHECK_NEAR(begin.pos.x, (float)VIEW_W + WITCH_FROM_X_MARGIN, 1.0f);
    CHECK_NEAR(end.pos.x, -WITCH_FROM_X_MARGIN, 1.0f);
    CHECK_NEAR(begin.pos.y, WITCH_HIGH_Y, 1.0f);
    CHECK_NEAR(end.pos.y, WITCH_HIGH_Y, 1.0f);
    CHECK_NEAR(begin.scale, WITCH_SCALE_FAR, 0.01f);
    CHECK_NEAR(end.scale, WITCH_SCALE_FAR, 0.01f);
    const WitchPath middle = witch_path(WITCH_SECONDS / 2.0f, (float)VIEW_W);
    CHECK_NEAR(middle.scale, WITCH_SCALE_NEAR, 0.01f);                                  /* biggest as she goes by */
    CHECK(middle.pos.y > begin.pos.y + 20.0f);                                          /* low in the sky as she passes */
    float least_x = 9999.0f;
    float biggest = 0.0f;
    float lowest = 0.0f;
    Vec2 last = begin.pos;
    float fastest = 0.0f;
    for (int i = 1; i <= (int)(WITCH_SECONDS / TICK_DT); i++) {
        const WitchPath p = witch_path((float)i * TICK_DT, (float)VIEW_W);
        least_x = fminf(least_x, p.pos.x);
        biggest = fmaxf(biggest, p.scale);
        lowest = fmaxf(lowest, p.pos.y);
        fastest = fmaxf(fastest, hypotf(p.pos.x - last.x, p.pos.y - last.y) / TICK_DT);
        last = p.pos;
        CHECK(fabsf(p.heading) <= 3.1416f);
        CHECK(p.scale >= WITCH_SCALE_FAR - 0.01f && p.scale <= WITCH_SCALE_NEAR + 0.01f);
    }
    CHECK(biggest <= WITCH_SCALE_NEAR + 0.001f && lowest < (float)SCREEN_H - 20.0f);     /* she stays within the sky's height: the loop does not take her under the screen */
    CHECK(fastest < 520.0f && fastest > 100.0f);                                          /* a fast pass, but a path, not a teleport */
    CHECK(least_x > -WITCH_FROM_X_MARGIN - WITCH_LOOP_RADIUS * WITCH_SCALE_NEAR - 5.0f);
    /* The path follows the screen's width (wider screen: she crosses all of it). */
    CHECK_NEAR(witch_path(0.0f, 900.0f).pos.x, 900.0f + WITCH_FROM_X_MARGIN, 1.0f);
}

static void test_she_turns_a_whole_loop_in_the_middle_of_her_pass_and_flies_upright(void)
{
    Witch witch;
    witch_init(&witch);
    witch_start(&witch);
    const float start_heading = witch.heading;
    float first = 0.0f;
    float last_heading = witch.heading;
    int ticks = 0;
    while (witch_flying(&witch)) {
        witch_update(&witch, (float)VIEW_W);
        ticks++;
        if (ticks == 1) {
            first = witch.heading;
        }
        CHECK(ticks == 1 || fabsf(witch.heading - last_heading) < 0.35f);                   /* a smooth turn: never a jump (but for her first tick, from her resting heading) */
        last_heading = witch.heading;
    }
    CHECK_NEAR(start_heading, 3.14159f, 0.001f);                                          /* she begins flying left */
    CHECK(fabsf(witch.heading - first) > 6.0f && fabsf(witch.heading - first) < 6.6f + 6.2832f);   /* ...and the loop turned her a whole round (heading is not wrapped) */
    CHECK(witch.gone && !witch_flying(&witch));
    CHECK_NEAR((float)ticks * TICK_DT, WITCH_SECONDS, 0.05f);
    /* Her picture is upright flying left: its up is the screen's up. */
    Witch level = { 0 };
    level.pos = (Vec2){ 100.0f, 100.0f };
    level.scale = 1.0f;
    level.heading = 3.14159265f;
    const Vec2 front = witch_point(&level, 10.0f, 0.0f);
    const Vec2 hat = witch_point(&level, 0.0f, -20.0f);
    CHECK(front.x < 100.0f - 9.0f && fabsf(front.y - 100.0f) < 0.1f);                    /* the front of the picture is to the left... */
    CHECK(hat.y < 100.0f - 19.0f && fabsf(hat.x - 100.0f) < 0.1f);                       /* ...and the hat on top */
    level.scale = 2.0f;
    CHECK_NEAR(witch_point(&level, 10.0f, 0.0f).x, 100.0f - 20.0f, 0.01f);                /* scaled with her size */
}

static void test_her_events_come_in_order_once_each_and_the_laugh_has_its_has(void)
{
    Witch witch;
    witch_init(&witch);
    witch_update(&witch, (float)VIEW_W);
    CHECK(!witch_flying(&witch) && witch.events == 0 && witch.time == 0.0f);              /* not started: nothing */
    witch_start(&witch);
    witch_start(&witch);
    int enter = 0;
    int pass = 0;
    int laugh = 0;
    int ha = 0;
    int gone = 0;
    float entered_at = -1.0f;
    float passed_at = -1.0f;
    float laughed_at = -1.0f;
    float biggest_laugh = 0.0f;
    float biggest_ha = 0.0f;
    int ticks = 0;
    while (witch_flying(&witch) && ticks < 60 * 10) {
        witch_update(&witch, (float)VIEW_W);
        ticks++;
        const float t = (float)ticks * TICK_DT;
        if ((witch.events & WITCH_EVENT_ENTER) != 0) {
            enter++;
            entered_at = t;
        }
        if ((witch.events & WITCH_EVENT_PASS) != 0) {
            pass++;
            passed_at = t;
        }
        if ((witch.events & WITCH_EVENT_LAUGH) != 0) {
            laugh++;
            laughed_at = t;
        }
        ha += (witch.events & WITCH_EVENT_HA) != 0 ? 1 : 0;
        gone += (witch.events & WITCH_EVENT_GONE) != 0 ? 1 : 0;
        biggest_laugh = fmaxf(biggest_laugh, witch.laugh);
        biggest_ha = fmaxf(biggest_ha, witch.ha);
        CHECK(witch.laugh >= 0.0f && witch.laugh <= 1.0f && witch.ha >= 0.0f && witch.ha <= 1.0f);
    }
    CHECK(enter == 1 && pass == 1 && laugh == 1 && gone == 1);
    CHECK(entered_at < 0.05f && passed_at > WITCH_SECONDS * 0.45f && passed_at < WITCH_SECONDS * 0.55f);
    CHECK(laughed_at > WITCH_LAUGH_FROM * WITCH_SECONDS - 0.05f && laughed_at < WITCH_LAUGH_FROM * WITCH_SECONDS + 0.05f && laughed_at < passed_at);   /* she starts laughing before she is nearest */
    CHECK(ha == witch.has && ha >= 6 && ha <= 8);                                         /* the cackle is a run of "ha"s */
    CHECK(biggest_laugh > 0.99f && biggest_ha > 0.85f);
    CHECK(witch.laugh == 0.0f && witch_laugh_clock(&witch) > WITCH_LAUGH_SECONDS);        /* the laugh is over when she is gone */
    witch_update(&witch, (float)VIEW_W);
    CHECK(witch.events == 0);
    witch_start(&witch);
    CHECK(!witch_flying(&witch) && witch.gone);                                          /* she does not come twice */
    CHECK(witch_laugh_clock(&(Witch){ .time = 0.0f }) < 0.0f);
}

static Game sky_game(uint32_t seed)
{
    Game game;
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "aurora-ridge")), seed));
    birds_clear(&game.birds);
    return game;
}

static void test_she_starts_when_the_screen_comes_within_her_lead_of_the_gate_and_not_before(void)
{
    Game game = sky_game(3u);
    const float gate = game_goal_x(&game);
    game.plane.scroll = 0.0f;
    game.camera.x = 0.0f;
    game_update_witch(&game);
    CHECK(!witch_flying(&game.witch) && !game.witch.started);
    game.camera.x = gate - WITCH_LEAD_PX - (float)VIEW_W - 1.0f;
    game_update_witch(&game);
    CHECK(!game.witch.started);
    game.camera.x = gate - WITCH_LEAD_PX - (float)VIEW_W + 0.5f;
    game_update_witch(&game);
    CHECK(game.witch.started && witch_flying(&game.witch) && (game.witch.events & WITCH_EVENT_ENTER) != 0);
    const float t = game.witch.time;
    game.camera.x -= 400.0f;                                                              /* (it cannot be un-started by the camera) */
    game_update_witch(&game);
    CHECK(game.witch.time > t && game.witch.started);
    Game other = sky_game(3u);
    other.has_goal = false;
    other.camera.x = gate;
    game_update_witch(&other);
    CHECK(!other.witch.started);                                                          /* no gate, no witch */
    game_free(&other);
    game_free(&game);
}

static void test_in_a_whole_flight_she_comes_at_the_end_whatever_the_throttle_and_never_touches_the_plane(void)
{
    for (int mode = 0; mode < 3; mode++) {
        Game game = sky_game(4u);
        const uint32_t held = mode == 0 ? 0u : (mode == 1 ? BUTTON_RIGHT : BUTTON_LEFT);
        Input input = { 0, 0, 0 };
        int ticks = 0;
        int flying_ticks = 0;
        int hit_ticks = 0;
        int first = -1;
        while (ticks < 60 * 400 && !game.witch.gone) {
            input_update(&input, held);
            game_update(&game, &input);
            ticks++;
            if (witch_flying(&game.witch)) {
                flying_ticks++;
                first = first < 0 ? ticks : first;
                CHECK(game.plane.state == PLANE_FLYING);                                  /* nothing she does touches it */
                hit_ticks += game.plane.invulnerable > 0.0f ? 1 : 0;
            }
        }
        CHECK(game.witch.gone && hit_ticks == 0);
        CHECK(flying_ticks >= (int)(WITCH_SECONDS / TICK_DT) - 2 && flying_ticks <= (int)(WITCH_SECONDS / TICK_DT) + 2);   /* the same pass at every throttle: it is in the screen's own time */
        CHECK(game.witch.has >= 6);
        game_free(&game);
    }
}

void test_witch(void)
{
    test_her_path_runs_from_beyond_the_right_edge_to_beyond_the_left_small_big_small();
    test_she_turns_a_whole_loop_in_the_middle_of_her_pass_and_flies_upright();
    test_her_events_come_in_order_once_each_and_the_laugh_has_its_has();
    test_she_starts_when_the_screen_comes_within_her_lead_of_the_gate_and_not_before();
    test_in_a_whole_flight_she_comes_at_the_end_whatever_the_throttle_and_never_touches_the_plane();
}
