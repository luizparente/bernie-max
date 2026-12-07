#include <math.h>
#include <string.h>

#include "presentation/bernie_anim.h"
#include "core/config.h"
#include "presentation/fx.h"
#include "world/game.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480

typedef struct Rig {
    Game game;
    Input input;
    BernieAnim anim;
} Rig;

static void rig_init(Rig *rig, uint32_t seed)
{
    memset(&rig->input, 0, sizeof rig->input);
    /* A generated level opens on a long flat stretch, unlike the test room
     * (which has a wall a few pixels from the spawn). */
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&rig->game, VIEW_W, seed, &params));
    snowmen_clear(&rig->game.snowmen);      /* nobody throws snowballs at these tests */
    bernie_anim_init(&rig->anim, seed);
}

static void rig_step(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        input_update(&rig->input, buttons);
        game_update(&rig->game, &rig->input);
        bernie_anim_update(&rig->anim, &rig->game.player);
    }
}

static bool is_idle_frame(PlayerFrame f)
{
    return f == PF_IDLE_0 || f == PF_IDLE_1 || f == PF_IDLE_BLINK_0 ||
           f == PF_IDLE_BLINK_1 || f == PF_IDLE_TAP;
}

static bool is_walk_frame(PlayerFrame f)
{
    return f >= PF_WALK_0 && f <= PF_WALK_7;
}

static bool is_air_frame(PlayerFrame f)
{
    return f >= PF_JUMP_RISE_0 && f <= PF_JUMP_FALL_1;
}

static void test_standing_idles_breathes_and_blinks(void)
{
    Rig rig;
    rig_init(&rig, 1);
    rig_step(&rig, 0, 10);
    CHECK(is_idle_frame(rig.anim.frame));

    bool breath[2] = { false, false };
    bool blinked = false;
    for (int i = 0; i < 60 * 12; i++) {
        rig_step(&rig, 0, 1);
        const PlayerFrame f = rig.anim.frame;
        CHECK(is_idle_frame(f));
        breath[(f == PF_IDLE_1 || f == PF_IDLE_BLINK_1)] = true;
        blinked = blinked || f == PF_IDLE_BLINK_0 || f == PF_IDLE_BLINK_1;
    }
    CHECK(breath[0] && breath[1]);
    CHECK(blinked);
    game_free(&rig.game);
}

static void test_a_long_wait_taps_a_foot_then_stops(void)
{
    Rig rig;
    rig_init(&rig, 2);
    bool tapped_early = false;
    for (int i = 0; i < 60 * 4; i++) {
        rig_step(&rig, 0, 1);
        tapped_early = tapped_early || rig.anim.frame == PF_IDLE_TAP;
    }
    CHECK(!tapped_early);

    bool tapped = false;
    for (int i = 0; i < 60 * 8; i++) {
        rig_step(&rig, 0, 1);
        tapped = tapped || rig.anim.frame == PF_IDLE_TAP;
    }
    CHECK(tapped);

    rig_step(&rig, BUTTON_RIGHT, 20);           /* moving resets the boredom */
    CHECK(rig.anim.idle_time == 0.0f);
    game_free(&rig.game);
}

static void test_walk_frame_follows_distance(void)
{
    CHECK(bernie_walk_index(0.0f) == 0);
    CHECK(bernie_walk_index(4.9f) == 0);
    CHECK(bernie_walk_index(5.1f) == 1);
    CHECK(bernie_walk_index(5.0f * 8.0f) == 0);           /* the cycle wraps */
    CHECK(bernie_walk_index(-3.0f) == 0);
    for (float d = 0.0f; d < 400.0f; d += 0.7f) {
        const int index = bernie_walk_index(d);
        CHECK(index >= 0 && index < PF_WALK_FRAMES);
        CHECK(is_walk_frame(bernie_walk_frame(d)));
    }
}

static void test_running_walks_through_the_whole_gait(void)
{
    Rig rig;
    rig_init(&rig, 3);
    rig_step(&rig, 0, 10);
    bool seen[PF_WALK_FRAMES] = { false };
    for (int i = 0; i < 90; i++) {
        rig_step(&rig, BUTTON_RIGHT, 1);
        if (is_walk_frame(rig.anim.frame)) {
            seen[rig.anim.frame - PF_WALK_0] = true;
        }
    }
    for (int i = 0; i < PF_WALK_FRAMES; i++) {
        CHECK(seen[i]);
    }
    game_free(&rig.game);
}

static void test_the_jump_goes_rise_apex_fall_then_lands(void)
{
    Rig rig;
    rig_init(&rig, 4);
    rig_step(&rig, 0, 10);

    bool rose = false, apex = false, fell = false, landed = false;
    rig_step(&rig, BUTTON_JUMP, 2);
    for (int i = 0; i < 120; i++) {
        rig_step(&rig, BUTTON_JUMP * (i < 10), 1);
        const PlayerFrame f = rig.anim.frame;
        rose = rose || f == PF_JUMP_RISE_0 || f == PF_JUMP_RISE_1;
        apex = apex || f == PF_JUMP_APEX;
        fell = fell || f == PF_JUMP_FALL_0 || f == PF_JUMP_FALL_1;
        landed = landed || f == PF_LAND_0 || f == PF_LAND_1;
        if (!rig.game.player.on_ground) {
            CHECK(is_air_frame(f) || f == PF_UPPERCUT || f == PF_PUNCH_AIR);
        }
    }
    CHECK(rose && apex && fell);
    CHECK(landed);                              /* a hard landing squashes */
    CHECK(rig.game.player.on_ground);
    CHECK(is_idle_frame(rig.anim.frame));       /* and he stands up again */
    game_free(&rig.game);
}

static void test_the_squash_does_not_hide_a_run(void)
{
    Rig rig;
    rig_init(&rig, 5);
    rig_step(&rig, BUTTON_RIGHT, 20);
    rig_step(&rig, BUTTON_RIGHT | BUTTON_JUMP, 4);
    for (int i = 0; i < 100; i++) {
        rig_step(&rig, BUTTON_RIGHT, 1);
        CHECK(rig.anim.frame != PF_LAND_0 && rig.anim.frame != PF_LAND_1);
    }
    game_free(&rig.game);
}

static void test_turning_hard_skids(void)
{
    Rig rig;
    rig_init(&rig, 6);
    rig_step(&rig, BUTTON_RIGHT, 40);
    bool skidded = false;
    for (int i = 0; i < 30; i++) {
        rig_step(&rig, BUTTON_LEFT, 1);
        skidded = skidded || rig.anim.frame == PF_SKID;
    }
    CHECK(skidded);

    rig_step(&rig, 0, 120);                     /* and it is over when he stops */
    CHECK(rig.anim.frame != PF_SKID);
    game_free(&rig.game);
}

static bool is_somersault_frame(PlayerFrame f)
{
    return f >= PF_SOMERSAULT_0 && f < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES;
}

static void test_a_somersault_turns_through_every_frame_in_order(void)
{
    Rig rig;
    rig_init(&rig, 14);
    rig_step(&rig, 0, 10);
    rig_step(&rig, BUTTON_JUMP, 6);
    rig_step(&rig, 0, 2);
    rig_step(&rig, BUTTON_JUMP, 1);             /* the second press */

    bool seen[PF_SOMERSAULT_FRAMES] = { false };
    int previous = -1;
    for (int i = 0; i < 120 && !rig.game.player.on_ground; i++) {
        rig_step(&rig, 0, 1);
        if (!is_somersault_frame(rig.anim.frame)) {
            continue;
        }
        const int step = (int)rig.anim.frame - (int)PF_SOMERSAULT_0;
        seen[step] = true;
        /* Always forward, one frame at a time or holding; wrapping is a turn. */
        CHECK(previous < 0 || step == previous || step == (previous + 1) % 8);
        previous = step;
    }
    for (int i = 0; i < PF_SOMERSAULT_FRAMES; i++) {
        CHECK(seen[i]);
    }
    CHECK(rig.game.player.on_ground);
    rig_step(&rig, 0, 2);
    CHECK(!is_somersault_frame(rig.anim.frame));    /* and it ends on landing */
    game_free(&rig.game);
}

static void test_the_scarf_follows_the_spinning_ball(void)
{
    Rig rig;
    rig_init(&rig, 15);
    rig_step(&rig, 0, 10);
    rig_step(&rig, BUTTON_RIGHT | BUTTON_JUMP, 8);
    rig_step(&rig, BUTTON_RIGHT, 2);
    rig_step(&rig, BUTTON_RIGHT | BUTTON_JUMP, 1);
    float lowest = 1e9f, highest = -1e9f;
    for (int i = 0; i < 100 && !rig.game.player.on_ground; i++) {
        rig_step(&rig, BUTTON_RIGHT, 1);
        const BernieAnim *a = &rig.anim;
        for (int n = 0; n < SCARF_NODES; n++) {
            CHECK(isfinite(a->scarf[n].pos.x) && isfinite(a->scarf[n].pos.y));
        }
        if (is_somersault_frame(a->frame)) {
            lowest = fminf(lowest, a->neck.y);
            highest = fmaxf(highest, a->neck.y);
        }
    }
    CHECK(highest - lowest > 6.0f);     /* the tie point goes round with it */
    game_free(&rig.game);
}

static void test_a_cane_in_hand_is_drawn_where_the_hand_is(void)
{
    Vec2 grip;

    /* With nothing in his hand, nothing is drawn... */
    CHECK(bernie_held_cane(PF_IDLE_0, false, &grip) == HELD_NONE);
    CHECK(bernie_held_cane(PF_WALK_3, false, &grip) == HELD_NONE);
    CHECK(bernie_held_cane(PF_PUNCH, false, &grip) == HELD_NONE);

    /* ...a sword is carried, swung when he punches and hidden when he tucks. */
    for (int f = PF_IDLE_0; f <= PF_UPPERCUT; f++) {
        CHECK(bernie_held_cane((PlayerFrame)f, true, &grip) == HELD_CARRY);
        CHECK(isfinite(grip.x) && isfinite(grip.y));
        CHECK(grip.y > 0.0f && grip.y < PLAYER_HEIGHT);
    }
    for (int f = PF_PUNCH; f <= PF_PUNCH_DUCK_WALK_1; f++) {
        CHECK(bernie_held_cane((PlayerFrame)f, true, &grip) == HELD_SLASH);
    }
    CHECK(bernie_held_cane(PF_DUCK, true, &grip) == HELD_CARRY);
    CHECK(grip.y < 8.0f);                               /* low when crouched */
    for (int f = PF_SOMERSAULT_0; f < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES; f++) {
        CHECK(bernie_held_cane((PlayerFrame)f, true, &grip) == HELD_NONE);
    }
    for (int f = PF_SNOW_BEND; f <= PF_SNOW_THROW; f++) {
        CHECK(bernie_held_cane((PlayerFrame)f, true, &grip) == HELD_NONE);
    }

    /* The sword swings from the middle of the engine's fist box. */
    CHECK(bernie_held_cane(PF_PUNCH, true, &grip) == HELD_SLASH);
    CHECK_NEAR(grip.y, PLAYER_FIST_TOP_STAND - PLAYER_FIST_HEIGHT / 2.0f, 0.001);
    CHECK(bernie_held_cane(PF_PUNCH_DUCK, true, &grip) == HELD_SLASH);
    CHECK_NEAR(grip.y, PLAYER_FIST_TOP_DUCK - PLAYER_FIST_HEIGHT / 2.0f, 0.001);

    /* The frames of a throw carry their cane whether or not he wields one. */
    CHECK(bernie_held_cane(PF_CANE_WIND, false, &grip) == HELD_BACK);
    CHECK(grip.x < 0.0f);                               /* wound back */
    CHECK(bernie_held_cane(PF_CANE_SWING, false, &grip) == HELD_SWING);
    CHECK(grip.x > 0.0f);
}

static void test_a_sword_strike_is_a_snap_back_then_a_fast_cut(void)
{
    /* It starts and ends at rest, and is always a finite angle in the range
     * the painted blades cover. */
    const SwordStrike rest = sword_strike(0.0f);
    const SwordStrike end = sword_strike(PLAYER_PUNCH_DURATION);
    CHECK_NEAR(rest.degrees, end.degrees, 0.001);
    CHECK_NEAR(rest.hand.x, 0.0, 0.001);
    CHECK_NEAR(end.hand.x, 0.0, 0.001);
    CHECK(sword_strike(-1.0f).degrees == rest.degrees);         /* clamped */
    CHECK(sword_strike(5.0f).degrees == end.degrees);

    float lowest = 1000.0f, highest = -1000.0f, fastest = 0.0f;
    float lowest_at = 0.0f, fastest_at = 0.0f;
    float previous = rest.degrees;
    for (int i = 1; i <= 300; i++) {
        const float t = (float)i * 0.001f;
        const SwordStrike s = sword_strike(t);
        CHECK(isfinite(s.degrees) && isfinite(s.hand.x) && isfinite(s.hand.y));
        CHECK(s.degrees >= -150.0f);            /* the painted blades' range */
        CHECK(s.degrees <= 60.0f);
        if (s.degrees < lowest) { lowest = s.degrees; lowest_at = t; }
        highest = fmaxf(highest, s.degrees);
        const float speed = fabsf(s.degrees - previous) / 0.001f;
        if (t > SWORD_STRIKE_TRAIL_START && speed > fastest) {
            fastest = speed;                    /* of the cut, not the snap back */
            fastest_at = t;
        }
        previous = s.degrees;
    }

    /* The blade goes back over his shoulder before the cut... */
    CHECK(lowest < -130.0f);
    CHECK(lowest_at < SWORD_STRIKE_IMPACT);
    /* ...and the cut is a blink: more than 1500 degrees a second, and it is
     * at its fastest just before the fist box goes live. */
    CHECK(fastest > 1500.0f);
    CHECK(fastest_at < SWORD_STRIKE_IMPACT + 0.01f);
    /* It crosses the fist's height exactly as the fist box goes live. */
    CHECK(fabsf(sword_strike(SWORD_STRIKE_IMPACT).degrees) < 10.0f);
    /* It ends swung down and forward, not buried in the snow. */
    CHECK(highest > 15.0f && highest < 45.0f);
    /* The strike's streak lies inside the strike. */
    CHECK(SWORD_STRIKE_TRAIL_START < SWORD_STRIKE_IMPACT);
    CHECK(SWORD_STRIKE_TRAIL_END < PLAYER_PUNCH_DURATION);
}

static void test_throwing_a_cane_uses_the_cane_frames(void)
{
    Rig rig;
    rig_init(&rig, 16);
    rig_step(&rig, 0, 10);
    const Body *body = &rig.game.player.body;
    CHECK(canes_add(&rig.game.canes,
                    (Vec2){ body->pos.x + body->size.x / 2.0f,
                            body->pos.y + body->size.y }, false));

    bool bend = false, wind = false, swing = false, snow = false;
    for (int i = 0; i < 40; i++) {
        rig_step(&rig, BUTTON_SNOW, 1);
        const PlayerFrame f = rig.anim.frame;
        bend = bend || f == PF_SNOW_BEND;
        wind = wind || f == PF_CANE_WIND;
        swing = swing || f == PF_CANE_SWING;
        snow = snow || f == PF_SNOW_WIND || f == PF_SNOW_SWING;
    }
    CHECK(bend && wind && swing);
    CHECK(!snow);                       /* no snowball frames: it is a cane */
    game_free(&rig.game);
}

/* The boomerang throw: coil, wind-up, snap, follow-through, catch, in order. */
static void test_throwing_the_boomerang_uses_its_own_frames(void)
{
    Rig rig;
    rig_init(&rig, 16);
    rig_step(&rig, 0, 10);
    rig.game.player.has_boomerang = true;

    /* In his hand it is carried, whatever he is doing on the ground. */
    Vec2 grip;
    CHECK(bernie_held_boomerang(PF_IDLE_0, &grip) == HELD_BOOM_CARRY);
    CHECK(grip.y > 0.0f && grip.y < PLAYER_HEIGHT);
    CHECK(bernie_held_boomerang(PF_BOOM_COIL, &grip) == HELD_BOOM_COIL);
    CHECK(bernie_held_boomerang(PF_BOOM_WIND, &grip) == HELD_BOOM_CHARGE);
    CHECK(bernie_held_boomerang(PF_BOOM_SNAP, &grip) == HELD_BOOM_NONE);    /* let go */
    CHECK(bernie_held_boomerang(PF_BOOM_FOLLOW, &grip) == HELD_BOOM_NONE);
    CHECK(bernie_held_boomerang(PF_BOOM_CATCH, &grip) == HELD_BOOM_CARRY);
    CHECK(bernie_held_boomerang(PF_SOMERSAULT_0, &grip) == HELD_BOOM_NONE);
    CHECK(bernie_held_boomerang(PF_PUNCH, &grip) == HELD_BOOM_NONE);
    CHECK(bernie_held_boomerang(PF_SNOW_BEND, &grip) == HELD_BOOM_NONE);

    PlayerFrame seen[64];
    int count = 0;
    rig_step(&rig, BUTTON_SNOW, 1);
    for (int i = 0; i < 40 && count < 64; i++) {
        rig_step(&rig, 0, 1);
        const PlayerFrame f = rig.anim.frame;
        if (count == 0 || seen[count - 1] != f) {
            seen[count++] = f;
        }
    }
    /* The throw's frames come in order: coil, wind, snap, follow. */
    static const PlayerFrame k_order[4] = {
        PF_BOOM_COIL, PF_BOOM_WIND, PF_BOOM_SNAP, PF_BOOM_FOLLOW
    };
    int next = 0;
    for (int i = 0; i < count; i++) {
        if (next < 4 && seen[i] == k_order[next]) {
            next++;
        }
    }
    CHECK(next == 4);

    /* And at the end, when it lands in his hand, he catches it. */
    bool caught = false;
    for (int i = 0; i < 160 && !caught; i++) {
        rig_step(&rig, 0, 1);
        caught = rig.anim.frame == PF_BOOM_CATCH;
    }
    CHECK(caught);
    game_free(&rig.game);
}

/* The same throws in mid-air use frames with the legs of a jump. */
static void test_throwing_in_mid_air_uses_the_air_frames(void)
{
    Vec2 grip;
    CHECK(bernie_held_boomerang(PF_BOOM_AIR_WIND, &grip) == HELD_BOOM_CHARGE);
    CHECK(bernie_held_boomerang(PF_BOOM_AIR_SNAP, &grip) == HELD_BOOM_NONE);
    CHECK(bernie_held_boomerang(PF_BOOM_AIR_FOLLOW, &grip) == HELD_BOOM_NONE);
    CHECK(bernie_held_cane(PF_CANE_AIR_WIND, true, &grip) == HELD_BACK);
    CHECK(bernie_held_cane(PF_CANE_AIR_SWING, true, &grip) == HELD_SWING);
    CHECK(bernie_held_cane(PF_THROW_AIR, true, &grip) == HELD_NONE);

    /* The boomerang. */
    Rig rig;
    rig_init(&rig, 16);
    rig_step(&rig, 0, 10);
    rig.game.player.has_boomerang = true;
    rig_step(&rig, BUTTON_JUMP, 8);
    CHECK(!rig.game.player.on_ground);
    bool wind = false, snap = false, follow = false, ground_frame = false;
    rig_step(&rig, BUTTON_JUMP | BUTTON_SNOW, 1);
    for (int i = 0; i < 30 && !rig.game.player.on_ground; i++) {
        const PlayerFrame f = rig.anim.frame;
        wind = wind || f == PF_BOOM_AIR_WIND;
        snap = snap || f == PF_BOOM_AIR_SNAP;
        follow = follow || f == PF_BOOM_AIR_FOLLOW;
        ground_frame = ground_frame || f == PF_BOOM_COIL || f == PF_BOOM_WIND ||
                       f == PF_BOOM_SNAP || f == PF_BOOM_FOLLOW;
        rig_step(&rig, BUTTON_JUMP, 1);
    }
    CHECK(wind && snap);
    CHECK(!ground_frame);               /* never the standing ones in the air */
    (void)follow;
    game_free(&rig.game);

    /* A cane. */
    rig_init(&rig, 16);
    rig_step(&rig, 0, 10);
    rig.game.player.sword_hits = PLAYER_SWORD_HITS;
    rig_step(&rig, BUTTON_JUMP, 8);
    CHECK(!rig.game.player.on_ground);
    bool cane_wind = false, cane_swing = false, thrown = false, ground_cane = false;
    rig_step(&rig, BUTTON_JUMP | BUTTON_SNOW, 1);
    for (int i = 0; i < 30 && !rig.game.player.on_ground; i++) {
        const PlayerFrame f = rig.anim.frame;
        cane_wind = cane_wind || f == PF_CANE_AIR_WIND;
        cane_swing = cane_swing || f == PF_CANE_AIR_SWING;
        thrown = thrown || f == PF_THROW_AIR;
        ground_cane = ground_cane || f == PF_CANE_WIND || f == PF_CANE_SWING ||
                      f == PF_SNOW_THROW;
        rig_step(&rig, BUTTON_JUMP, 1);
    }
    CHECK(cane_wind);
    CHECK(!ground_cane);
    (void)cane_swing;
    (void)thrown;
    game_free(&rig.game);
}

static void test_ducking_uses_the_duck_frames(void)
{
    Rig rig;
    rig_init(&rig, 7);
    rig_step(&rig, BUTTON_DOWN, 10);
    CHECK(rig.anim.frame == PF_DUCK);
    rig_step(&rig, BUTTON_DOWN | BUTTON_RIGHT, 30);
    CHECK(rig.anim.frame == PF_DUCK || rig.anim.frame == PF_DUCK_WALK_0 ||
          rig.anim.frame == PF_DUCK_WALK_1);
    game_free(&rig.game);
}

static void test_the_scarf_trails_behind_a_run(void)
{
    Rig rig;
    rig_init(&rig, 8);
    rig_step(&rig, BUTTON_RIGHT, 60);
    const BernieAnim *a = &rig.anim;
    CHECK(rig.game.player.facing == FACING_RIGHT);
    CHECK(a->scarf[SCARF_NODES - 1].pos.x < a->scarf[0].pos.x - 4.0f);
    for (int i = 1; i < SCARF_NODES; i++) {
        CHECK(a->scarf[i].pos.x <= a->scarf[i - 1].pos.x + 0.5f);
    }
    game_free(&rig.game);
}

static void test_the_scarf_hangs_when_he_stands(void)
{
    Rig rig;
    rig_init(&rig, 9);
    rig_step(&rig, BUTTON_RIGHT, 60);
    rig_step(&rig, 0, 180);
    const BernieAnim *a = &rig.anim;
    CHECK(a->scarf[SCARF_NODES - 1].pos.y > a->scarf[0].pos.y + 4.0f);
    CHECK(fabsf(a->scarf[SCARF_NODES - 1].pos.x - a->scarf[0].pos.x) < 8.0f);
    game_free(&rig.game);
}

static void test_the_scarf_stays_tied_and_bounded(void)
{
    Rig rig;
    rig_init(&rig, 10);
    for (int round = 0; round < 40; round++) {
        rig_step(&rig, BUTTON_RIGHT | ((round % 3 == 0) ? BUTTON_JUMP : 0), 25);
        rig_step(&rig, BUTTON_LEFT, 15);
        rig_step(&rig, BUTTON_DOWN, 10);
        const BernieAnim *a = &rig.anim;
        for (int i = 0; i < SCARF_NODES; i++) {
            CHECK(isfinite(a->scarf[i].pos.x) && isfinite(a->scarf[i].pos.y));
        }
        CHECK(a->scarf[0].pos.x == a->neck.x && a->scarf[0].pos.y == a->neck.y);
        for (int i = 1; i < SCARF_NODES; i++) {
            const float dx = a->scarf[i].pos.x - a->scarf[i - 1].pos.x;
            const float dy = a->scarf[i].pos.y - a->scarf[i - 1].pos.y;
            CHECK(sqrtf(dx * dx + dy * dy) < 3.5f);     /* links never stretch */
        }
    }
    game_free(&rig.game);
}

static void test_animation_never_changes_the_game(void)
{
    Rig a, b;
    rig_init(&a, 11);
    rig_init(&b, 11);
    const uint32_t script[] = { BUTTON_RIGHT, BUTTON_RIGHT | BUTTON_JUMP,
                                BUTTON_LEFT, BUTTON_DOWN, 0, BUTTON_PUNCH };
    for (int i = 0; i < 300; i++) {
        const uint32_t buttons = script[(i / 17) % 6];
        rig_step(&a, buttons, 1);
        input_update(&b.input, buttons);
        game_update(&b.game, &b.input);         /* no animation at all */
        CHECK(a.game.player.body.pos.x == b.game.player.body.pos.x);
        CHECK(a.game.player.body.pos.y == b.game.player.body.pos.y);
    }
    game_free(&a.game);
    game_free(&b.game);
}

static void test_the_same_game_animates_the_same_way(void)
{
    Rig a, b;
    rig_init(&a, 12);
    rig_init(&b, 12);
    for (int i = 0; i < 400; i++) {
        const uint32_t buttons = (i / 40) % 2 ? BUTTON_RIGHT : BUTTON_LEFT;
        rig_step(&a, buttons, 1);
        rig_step(&b, buttons, 1);
        CHECK(a.anim.frame == b.anim.frame);
        CHECK(a.anim.scarf[SCARF_NODES - 1].pos.x ==
              b.anim.scarf[SCARF_NODES - 1].pos.x);
    }
    game_free(&a.game);
    game_free(&b.game);
}

static void test_every_frame_is_a_valid_id(void)
{
    Rig rig;
    rig_init(&rig, 13);
    const uint32_t script[] = { BUTTON_RIGHT, BUTTON_RIGHT | BUTTON_JUMP,
                                BUTTON_DOWN, BUTTON_PUNCH, BUTTON_SNOW,
                                BUTTON_DOWN | BUTTON_PUNCH, BUTTON_JUMP,
                                BUTTON_LEFT, 0 };
    for (int i = 0; i < 900; i++) {
        rig_step(&rig, script[(i / 11) % 9], 1);
        CHECK(rig.anim.frame >= 0 && rig.anim.frame < PF_COUNT);
    }
    game_free(&rig.game);
}

/* The first ladder in the level, as the tile of its foot. */
static bool rig_find_ladder(const Rig *rig, int *col, int *row)
{
    const TileMap *map = &rig->game.map;
    for (int c = 0; c < map->cols; c++) {
        for (int r = map->rows - 1; r >= 0; r--) {
            if (tilemap_get(map, c, r) == TILE_LADDER &&
                tilemap_get(map, c, r + 1) != TILE_LADDER) {
                *col = c;
                *row = r;
                return true;
            }
        }
    }
    return false;
}

static void test_climbing_alternates_the_climbing_frames(void)
{
    Rig rig;
    rig_init(&rig, 3);
    int col = 0;
    int row = 0;
    CHECK(rig_find_ladder(&rig, &col, &row));
    rig.game.player.body.pos = (Vec2){ (float)(col * TILE_SIZE + 2),
        (float)((row + 1) * TILE_SIZE) - rig.game.player.body.size.y };
    rig_step(&rig, 0, 5);

    bool seen[4] = { false, false, false, false };
    PlayerFrame last = PF_IDLE_0;
    int changes = 0;
    for (int i = 0; i < 60; i++) {
        rig_step(&rig, BUTTON_UP, 1);
        const PlayerFrame f = rig.anim.frame;
        CHECK(f >= PF_CLIMB_0 && f <= PF_CLIMB_3);
        if (f >= PF_CLIMB_0 && f <= PF_CLIMB_3) {
            seen[f - PF_CLIMB_0] = true;
            /* One step at a time: each frame follows the one before it. */
            CHECK(i == 0 || f == last || f == PF_CLIMB_0 + (last - PF_CLIMB_0 + 1) % 4);
        }
        changes += i > 0 && f != last ? 1 : 0;
        last = f;
    }
    CHECK(seen[0] && seen[1] && seen[2] && seen[3]);
    CHECK(changes >= 3 && changes <= 12);               /* a hand at a time */

    /* Hanging still holds the pose; no pedalling while he is not moving. */
    rig_step(&rig, 0, 5);
    const PlayerFrame held = rig.anim.frame;
    rig_step(&rig, 0, 30);
    CHECK(rig.anim.frame == held);

    /* Both hands are busy: a cane in his grip is not drawn. */
    Vec2 grip;
    CHECK(bernie_held_cane(PF_CLIMB_0, true, &grip) == HELD_NONE);
    CHECK(bernie_held_cane(PF_CLIMB_1, true, &grip) == HELD_NONE);
    CHECK(bernie_held_cane(PF_CLIMB_2, true, &grip) == HELD_NONE);
    CHECK(bernie_held_cane(PF_CLIMB_3, true, &grip) == HELD_NONE);
    game_free(&rig.game);
}

static void test_the_scarf_hangs_down_his_back_on_a_ladder_and_sways(void)
{
    Rig rig;
    rig_init(&rig, 3);
    int col = 0;
    int row = 0;
    CHECK(rig_find_ladder(&rig, &col, &row));
    rig.game.player.body.pos = (Vec2){ (float)(col * TILE_SIZE + 2),
        (float)((row + 1) * TILE_SIZE) - rig.game.player.body.size.y };
    rig_step(&rig, 0, 5);

    float lowest_x = 1e9f;
    float highest_x = -1e9f;
    /* Getting on, the knot slides from his neck to his back, not in one jump. */
    float neck_x = rig.anim.neck.x;
    for (int i = 0; i < 20; i++) {
        rig_step(&rig, BUTTON_UP, 1);
        CHECK(fabsf(rig.anim.neck.x - neck_x) <= 3.0f);
        neck_x = rig.anim.neck.x;
    }
    /* settled into the climb */
    for (int i = 0; i < 90; i++) {
        rig_step(&rig, BUTTON_UP, 1);
        const Player *p = &rig.game.player;
        const float middle = p->body.pos.x + p->body.size.x / 2.0f;
        const BernieAnim *a = &rig.anim;
        CHECK(a->frame >= PF_CLIMB_0 && a->frame <= PF_CLIMB_3);
        /* Tied at his back, just right of the spine, whichever way he faces. */
        CHECK(fabsf(a->neck.x - middle) <= 2.0f);
        /* The tail hangs below the knot and stays on his back. */
        const ScarfNode *tail = &a->scarf[CLIMB_SCARF_NODES - 1];
        CHECK(tail->pos.y > a->neck.y + 4.0f);
        CHECK(fabsf(tail->pos.x - a->neck.x) < 7.0f);
        lowest_x = fminf(lowest_x, tail->pos.x - a->neck.x);
        highest_x = fmaxf(highest_x, tail->pos.x - a->neck.x);
    }
    CHECK(highest_x - lowest_x >= 1.5f);                /* it swings as he climbs */

    /* Hanging still, it settles: no swinging forever. */
    rig_step(&rig, 0, 200);
    const BernieAnim *a = &rig.anim;
    const float rest = a->scarf[CLIMB_SCARF_NODES - 1].pos.x - a->neck.x;
    rig_step(&rig, 0, 10);
    CHECK(fabsf((a->scarf[CLIMB_SCARF_NODES - 1].pos.x - a->neck.x) - rest) < 0.5f);
    game_free(&rig.game);
}

/* ---- The cowlick, the breeze and the shiver ---------------------------- */

static void test_the_cowlick_streams_back_from_a_run(void)
{
    Rig rig;
    rig_init(&rig, 21);
    rig_step(&rig, 0, 30);
    const Tuft at_rest = bernie_tuft(&rig.anim);
    CHECK(at_rest.rows >= 2 && at_rest.rows <= TUFT_MAX_ROWS);
    CHECK(at_rest.dx[0] == 0 && at_rest.dx[1] == 0);

    rig_step(&rig, BUTTON_RIGHT, 40);                   /* running right */
    Tuft t = bernie_tuft(&rig.anim);
    CHECK(t.dx[t.rows - 1] < 0);                        /* the tip trails behind */
    CHECK(t.dx[0] == 0);                                /* rooted at the crown */

    rig_step(&rig, BUTTON_LEFT, 90);                    /* now running left */
    t = bernie_tuft(&rig.anim);
    CHECK(t.dx[t.rows - 1] > 0);
    game_free(&rig.game);
}

static void test_the_cowlick_stands_up_falling_and_is_slapped_by_a_landing(void)
{
    Rig rig;
    rig_init(&rig, 22);
    rig_step(&rig, 0, 30);
    const int rows_at_rest = bernie_tuft(&rig.anim).rows;
    int most = rows_at_rest;
    int fewest = rows_at_rest;
    rig_step(&rig, BUTTON_JUMP, 1);
    for (int i = 0; i < 150; i++) {
        rig_step(&rig, 0, 1);
        const int rows = bernie_tuft(&rig.anim).rows;
        most = rows > most ? rows : most;
        fewest = rows < fewest ? rows : fewest;
    }
    CHECK(most > rows_at_rest || fewest < rows_at_rest);     /* it moved with the jump */
    CHECK(most <= TUFT_MAX_ROWS && fewest >= 2);
    rig_step(&rig, 0, 120);                                  /* and settles again */
    CHECK(bernie_tuft(&rig.anim).rows == rows_at_rest);
    game_free(&rig.game);
}

static void test_no_cowlick_while_he_is_tucked_in_a_somersault(void)
{
    BernieAnim anim;
    bernie_anim_init(&anim, 1);
    anim.frame = PF_SOMERSAULT_3;
    CHECK(bernie_tuft(&anim).rows == 0);
    anim.frame = PF_IDLE_0;
    CHECK(bernie_tuft(&anim).rows >= 2);
}

static void test_the_wind_stirs_the_scarf_and_the_cowlick_at_rest(void)
{
    Rig calm, windy;
    rig_init(&calm, 23);
    rig_init(&windy, 23);
    rig_step(&calm, 0, 120);
    for (int i = 0; i < 120; i++) {
        windy.anim.wind = 0.05f;
        windy.anim.ripple = 0.02f;
        rig_step(&windy, 0, 1);
    }
    const float calm_x = calm.anim.scarf[SCARF_NODES - 1].pos.x - calm.anim.scarf[0].pos.x;
    const float windy_x = windy.anim.scarf[SCARF_NODES - 1].pos.x - windy.anim.scarf[0].pos.x;
    CHECK(windy_x > calm_x + 1.0f);                         /* blown toward +x */
    CHECK(bernie_tuft(&windy.anim).dx[bernie_tuft(&windy.anim).rows - 1] >= 0);
    for (int i = 0; i < SCARF_NODES; i++) {
        CHECK(isfinite(windy.anim.scarf[i].pos.x) && isfinite(windy.anim.scarf[i].pos.y));
    }
    game_free(&calm.game);
    game_free(&windy.game);
}

static void test_a_long_wait_in_the_cold_brings_a_shiver_that_never_moves_him(void)
{
    Rig rig;
    rig_init(&rig, 24);
    const Vec2 spot = rig.game.player.body.pos;
    int shaken = 0;
    bool left = false, right = false;
    for (int t = 0; t < 60 * 6; t++) {                      /* too soon for it */
        rig_step(&rig, 0, 1);
        CHECK(rig.anim.shake_x == 0);
    }
    for (int t = 0; t < 60 * 20; t++) {
        rig_step(&rig, 0, 1);
        const int dx = rig.anim.shake_x;
        CHECK(dx >= -1 && dx <= 1);
        shaken += dx != 0 ? 1 : 0;
        left = left || dx < 0;
        right = right || dx > 0;
    }
    CHECK(shaken > 30 && shaken < 60 * 20 / 2);             /* bursts, not all the time */
    CHECK(left && right);
    CHECK(rig.game.player.body.pos.x == spot.x);            /* presentation only */
    rig_step(&rig, BUTTON_RIGHT, 5);                        /* moving stops it at once */
    CHECK(rig.anim.shake_x == 0);
    game_free(&rig.game);
}

static void test_throwing_snow_uses_the_snowball_frames(void)
{
    Rig rig;
    rig_init(&rig, 16);
    rig_step(&rig, 0, 10);
    CHECK(rig.game.player.on_snow);
    bool wind = false;
    bool swing = false;
    for (int i = 0; i < 40; i++) {
        rig_step(&rig, BUTTON_SNOW, 1);
        wind = wind || rig.anim.frame == PF_SNOW_WIND;
        swing = swing || rig.anim.frame == PF_SNOW_SWING;
    }
    CHECK(wind && swing);
    game_free(&rig.game);
}

static void test_a_scarf_whose_links_sit_on_each_other_does_not_blow_up(void)
{
    ScarfNode nodes[3];
    const Vec2 anchor = { 50.0f, 60.0f };
    for (int i = 0; i < 3; i++) {
        nodes[i].pos = anchor;
        nodes[i].prev = anchor;
    }
    /* A flutter that exactly cancels the sag leaves the first link a zero length long. */
    const float flutter = -0.075f / sinf(0.9f);
    scarf_step(nodes, 3, anchor, flutter, 0.0f, 0.0f);
    for (int i = 0; i < 3; i++) {
        CHECK(isfinite(nodes[i].pos.x) && isfinite(nodes[i].pos.y));
    }
}

void test_bernie_anim(void)
{
    test_the_scarf_hangs_down_his_back_on_a_ladder_and_sways();
    test_climbing_alternates_the_climbing_frames();
    test_standing_idles_breathes_and_blinks();
    test_a_long_wait_taps_a_foot_then_stops();
    test_walk_frame_follows_distance();
    test_running_walks_through_the_whole_gait();
    test_the_jump_goes_rise_apex_fall_then_lands();
    test_the_squash_does_not_hide_a_run();
    test_turning_hard_skids();
    test_a_somersault_turns_through_every_frame_in_order();
    test_the_scarf_follows_the_spinning_ball();
    test_a_cane_in_hand_is_drawn_where_the_hand_is();
    test_a_sword_strike_is_a_snap_back_then_a_fast_cut();
    test_throwing_a_cane_uses_the_cane_frames();
    test_throwing_the_boomerang_uses_its_own_frames();
    test_throwing_in_mid_air_uses_the_air_frames();
    test_ducking_uses_the_duck_frames();
    test_the_scarf_trails_behind_a_run();
    test_the_scarf_hangs_when_he_stands();
    test_the_scarf_stays_tied_and_bounded();
    test_animation_never_changes_the_game();
    test_the_same_game_animates_the_same_way();
    test_every_frame_is_a_valid_id();
    test_the_cowlick_streams_back_from_a_run();
    test_the_cowlick_stands_up_falling_and_is_slapped_by_a_landing();
    test_no_cowlick_while_he_is_tucked_in_a_somersault();
    test_the_wind_stirs_the_scarf_and_the_cowlick_at_rest();
    test_a_long_wait_in_the_cold_brings_a_shiver_that_never_moves_him();
    test_throwing_snow_uses_the_snowball_frames();
    test_a_scarf_whose_links_sit_on_each_other_does_not_blow_up();
}
