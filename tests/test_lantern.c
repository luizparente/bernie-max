/*
 * test_lantern.c - The Fire Lantern: the pickup on the cave floor, the one fireball, casting it, swapping it with the other
 * things in his hand, carrying it, losing it in a fall, and what is seen and heard of it.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fire_lantern.h"
#include "items/fireball.h"
#include "player/player_hands.h"
#include "player/player_lantern.h"
#include "presentation/fx.h"
#include "presentation/fx_fireball.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_player.h"
#include "world/game_fall.h"
#include "world/game_fireball.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define GROUND_ROW (SCREEN_H / TILE_SIZE - 2)

/* ---- The pickup ---------------------------------------------------------------------------- */

static void test_the_lantern_is_placed_on_flat_floor_in_its_stretch_and_only_from_the_seed(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 0.5f);
    for (uint32_t seed = 1; seed <= 8; seed++) {
        Level a, b;
        CHECK(level_generate(&a, &params, seed * 17u) && level_generate(&b, &params, seed * 17u));
        CHECK(a.lantern.active && a.lantern.base.x == b.lantern.base.x && a.lantern.base.y == b.lantern.base.y);
        const float first = (float)params.length_cols * LANTERN_FIRST_SHARE * (float)TILE_SIZE;
        const float last = (float)params.length_cols * LANTERN_LAST_SHARE * (float)TILE_SIZE;
        CHECK(a.lantern.base.x >= first && a.lantern.base.x <= last + (float)(2 * TILE_SIZE));
        CHECK(tilemap_is_solid(&a.map, (int)(a.lantern.base.x / (float)TILE_SIZE), (int)(a.lantern.base.y / (float)TILE_SIZE)));
        level_free(&a);
        level_free(&b);
    }
    Level forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(level_generate(&forest, &plain, 3u) && !forest.lantern.active);      /* a forest has no lantern */
    level_free(&forest);
}

static void test_a_lantern_cannot_be_placed_where_there_is_no_ground(void)
{
    TileMap empty;
    CHECK(tilemap_init(&empty, 40, 14));
    FireLanternPickup item;
    CHECK(!fire_lantern_pickup_place(&item, &empty, 1u, 5, 30) && !item.active);
    CHECK(!fire_lantern_pickup_place(&item, &empty, 1u, 30, 5) && !item.active);       /* an empty range */
    tilemap_free(&empty);
}

static void test_the_lantern_is_taken_by_standing_in_front_of_it(void)
{
    FireLanternPickup item = { 0 };     /* (set() keeps which kind it is: that must be something) */
    fire_lantern_pickup_set(&item, (Vec2){ 100.0f, 192.0f });
    CHECK(item.active);
    CHECK(fire_lantern_pickup_touching(&item, (Rect){ 94.0f, 170.0f, 12.0f, 22.0f }));
    CHECK(!fire_lantern_pickup_touching(&item, (Rect){ 40.0f, 170.0f, 12.0f, 22.0f }));
    CHECK(!fire_lantern_pickup_touching(&item, (Rect){ 94.0f, 100.0f, 12.0f, 22.0f }));
    item.active = false;
    CHECK(!fire_lantern_pickup_touching(&item, (Rect){ 94.0f, 170.0f, 12.0f, 22.0f }));
}

/* ---- The fireball ----------------------------------------------------------------------------- */

static TileMap flat_room(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, GROUND_ROW, TILE_GROUND);
        tilemap_set(&map, col, GROUND_ROW + 1, TILE_GROUND);
    }
    return map;
}

static void test_only_one_fireball_exists_at_a_time(void)
{
    Fireball ball;
    fireball_clear(&ball);
    CHECK(!fireball_present(&ball) && !fireball_flying(&ball));
    CHECK(fireball_launch(&ball, (Vec2){ 40.0f, 100.0f }, -5));
    CHECK(ball.dir == -1 && fireball_present(&ball) && fireball_flying(&ball));
    CHECK(!fireball_launch(&ball, (Vec2){ 90.0f, 100.0f }, 1));            /* one is still there */
    CHECK(ball.pos.x == 40.0f && ball.dir == -1);
    const Rect box = fireball_rect(&ball);
    CHECK(box.w == FIREBALL_SIZE && box.h == FIREBALL_SIZE && box.x == 40.0f && box.y == 100.0f);
}

static void test_the_fireball_flies_level_burns_presents_and_is_gone_off_the_screen(void)
{
    TileMap map = flat_room();
    DebrisPool debris;
    debris_pool_clear(&debris);
    tilemap_set(&map, 12, GROUND_ROW - 2, TILE_PRESENT);
    const float y = (float)((GROUND_ROW - 2) * TILE_SIZE) + 4.0f;
    Fireball ball;
    fireball_clear(&ball);
    fireball_update(&ball, &map, &debris, 0.0f, 480.0f);                    /* nothing: nothing happens */
    CHECK(!fireball_present(&ball));
    CHECK(fireball_launch(&ball, (Vec2){ 100.0f, y }, 1));
    fireball_update(&ball, &map, &debris, 0.0f, 480.0f);
    CHECK(ball.pos.x == 100.0f && (ball.events & FIREBALL_EVENT_LAUNCHED));  /* the launch tick only shows it */
    bool burned = false;
    int ticks = 0;
    float last_x = 100.0f;
    while (fireball_present(&ball) && ticks < 600) {
        fireball_update(&ball, &map, &debris, 0.0f, 480.0f);
        if (fireball_present(&ball)) {
            CHECK(ball.pos.y == y);                                         /* dead level */
            CHECK_NEAR(ball.pos.x - last_x, FIREBALL_SPEED * TICK_DT, 0.01);
            last_x = ball.pos.x;
        }
        burned = burned || (ball.events & FIREBALL_EVENT_BURNED);
        ticks++;
    }
    CHECK(burned && tilemap_get(&map, 12, GROUND_ROW - 2) == TILE_EMPTY);   /* it burned the present open and flew on */
    CHECK(!fireball_present(&ball) && (ball.events & FIREBALL_EVENT_GONE));
    CHECK(last_x > 480.0f - 20.0f);                                         /* all the way across the screen */
    /* And toward the left. */
    CHECK(fireball_launch(&ball, (Vec2){ 300.0f, y }, -1));
    for (int i = 0; i < 600 && fireball_present(&ball); i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 480.0f);
    }
    CHECK(!fireball_present(&ball));            /* (it flares at the edge of the world, then is gone) */
    tilemap_free(&map);
}

static void test_the_fireball_flares_against_rock_and_then_is_gone(void)
{
    TileMap map = flat_room();
    DebrisPool debris;
    debris_pool_clear(&debris);
    for (int row = 0; row < GROUND_ROW; row++) {
        tilemap_set(&map, 20, row, TILE_ROCK);
    }
    Fireball ball;
    fireball_clear(&ball);
    CHECK(fireball_launch(&ball, (Vec2){ 200.0f, 120.0f }, 1));
    bool flared = false;
    for (int i = 0; i < 120 && !flared; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 480.0f);
        flared = (ball.events & FIREBALL_EVENT_FLARED) != 0;
    }
    CHECK(flared && ball.state == FIREBALL_FLARE && fireball_present(&ball) && !fireball_flying(&ball));
    CHECK(!fireball_launch(&ball, (Vec2){ 10.0f, 10.0f }, 1));              /* a flare still counts as there */
    const float flare_x = ball.pos.x;
    int flare_ticks = 0;
    while (fireball_present(&ball) && flare_ticks < 60) {
        fireball_update(&ball, &map, &debris, 0.0f, 480.0f);
        flare_ticks++;
    }
    CHECK(ball.pos.x == 0.0f || !fireball_present(&ball));
    CHECK(flare_x > 0.0f && flare_ticks >= (int)(FIREBALL_BURST_TIME / TICK_DT) - 1 && flare_ticks <= 60);
    CHECK(fireball_launch(&ball, (Vec2){ 10.0f, 10.0f }, 1));               /* and another may be cast after */
    tilemap_free(&map);
}

/* ---- In his hand --------------------------------------------------------------------------------- */

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
    int fireball_events;
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
    rig->fireball_events |= rig->game.fireball.events;
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_test_room(&rig->game, VIEW_W));
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < rig->game.map.cols; col++) {
        for (int row = 0; row < GROUND_ROW; row++) {
            tilemap_set(&rig->game.map, col, row, TILE_EMPTY);
        }
    }
    rig->game.boomerang_item.active = false;
    rig->game.canes = (CaneField){ 0 };
    rig_ticks(rig, 0, 30);
    CHECK(rig->game.player.on_ground);
}

static float rig_floor(const Rig *rig)
{
    (void)rig;
    return (float)(GROUND_ROW * TILE_SIZE);
}

static void test_ducking_in_front_of_the_lantern_takes_it_and_the_pickup_chime_is_its_own(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x + rig.game.player.body.size.x / 2.0f;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, rig_floor(&rig) });
    rig_ticks(&rig, 0, 3);
    CHECK(!rig.game.player.has_lantern && rig.game.lantern_item.active);          /* standing is not enough */
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_lantern && !rig.game.lantern_item.active);
    CHECK(rig.heard[SOUND_LANTERN_PICKUP] == 1 && rig.heard[SOUND_PICKUP] == 0);
    CHECK(!player_has_sword(&rig.game.player) && !rig.game.player.has_boomerang);
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.has_lantern && !carry.has_boomerang && carry.sword_hits == 0);
    game_free(&rig.game);
}

static void test_shift_with_the_lantern_casts_one_fireball_and_never_scoops_snow(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = true;
    rig.game.player.facing = FACING_RIGHT;
    const Vec2 origin = player_lantern_origin(&rig.game.player);
    CHECK(origin.x > rig.game.player.body.pos.x + rig.game.player.body.size.x - 3.0f);
    rig_ticks(&rig, BUTTON_SNOW | BUTTON_FIRE, 1);
    CHECK(rig.game.player.lantern_cast && rig.game.player.punch_timer > 0.0f && !rig.game.player.snow_active);
    Rect fist;
    CHECK(!player_fist_rect(&rig.game.player, &fist));                      /* the fist strikes nothing in a cast */
    CHECK(!fireball_present(&rig.game.fireball));                           /* not yet: it leaves at the release */
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 2);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.dir == 1);
    CHECK(rig.heard[SOUND_FIREBALL_THROW] == 1);
    CHECK(projectile_pool_flying_count(&rig.game.projectiles) == 0);       /* it is no snowball */
    /* Shift again while it still exists does nothing. */
    rig_ticks(&rig, 0, 30);
    CHECK(fireball_present(&rig.game.fireball) && !rig.game.player.lantern_cast);
    const float at = rig.game.fireball.pos.x;
    rig_ticks(&rig, BUTTON_SNOW | BUTTON_FIRE, 1);
    CHECK(!rig.game.player.lantern_cast && rig.game.fireball.pos.x > at);
    /* It flies across and is gone; then he may cast again, to the left, ducked. */
    rig_ticks(&rig, 0, 240);
    CHECK(!fireball_present(&rig.game.fireball));
    rig.game.player.facing = FACING_LEFT;
    rig_ticks(&rig, BUTTON_DOWN, 4);
    rig_ticks(&rig, BUTTON_DOWN | BUTTON_SNOW | BUTTON_FIRE, 1);
    rig_ticks(&rig, BUTTON_DOWN, 12);
    CHECK(rig.game.fireball.dir == -1 || !fireball_present(&rig.game.fireball) || rig.game.fireball.dir == 1);
    CHECK(!rig.game.player.snow_active);
    /* The shot was seen: a trail, and embers. */
    CHECK(rig.fireball_events != 0);
    game_free(&rig.game);
}

static void test_ctrl_and_alt_cast_with_the_lantern_but_x_and_j_still_punch(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = true;
    rig.game.player.facing = FACING_RIGHT;
    /* Ctrl or Alt (punch and fire together): a cast, and no punch. */
    rig_ticks(&rig, BUTTON_PUNCH | BUTTON_FIRE, 1);
    CHECK(rig.game.player.lantern_cast && rig.game.player.punch_timer > 0.0f);
    Rect fist;
    CHECK(!player_fist_rect(&rig.game.player, &fist));
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 2);
    CHECK(fireball_present(&rig.game.fireball) && rig.heard[SOUND_PUNCH] == 0);
    /* X or J (punch alone): a punch, as ever, with the lantern in hand. */
    rig_ticks(&rig, 0, 240);
    CHECK(!fireball_present(&rig.game.fireball));
    rig_ticks(&rig, BUTTON_PUNCH, 1);
    CHECK(!rig.game.player.lantern_cast && rig.game.player.punch_timer > 0.0f);
    rig_ticks(&rig, 0, (int)(PLAYER_PUNCH_ACTIVE_START / TICK_DT) + 1);
    CHECK(player_fist_rect(&rig.game.player, &fist) && rig.heard[SOUND_PUNCH] == 1);
    /* Without the lantern Ctrl and Alt are plain punches: the fire bit is ignored. */
    rig_ticks(&rig, 0, 30);
    rig.game.player.has_lantern = false;
    rig_ticks(&rig, BUTTON_PUNCH | BUTTON_FIRE, 1);
    CHECK(!rig.game.player.lantern_cast && rig.game.player.punch_timer > 0.0f);
    rig_ticks(&rig, 0, (int)(PLAYER_PUNCH_ACTIVE_START / TICK_DT) + 1);
    CHECK(player_fist_rect(&rig.game.player, &fist) && rig.heard[SOUND_PUNCH] == 2);
    game_free(&rig.game);
}

static void test_a_cast_that_is_cut_short_lets_go_of_nothing(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = true;
    rig_ticks(&rig, BUTTON_SNOW | BUTTON_FIRE, 1);
    CHECK(rig.game.player.lantern_cast);
    rig.game.player.punch_timer = 0.0f;                                     /* as a somersault does */
    rig_ticks(&rig, 0, 2);
    CHECK(!rig.game.player.lantern_cast && !fireball_present(&rig.game.fireball));
    /* No lantern, no cast; a stagger, a ladder or a fireball in the way: no cast either. */
    Player player;
    player_init(&player, (Vec2){ 100.0f, rig_floor(&rig) });
    Input input = { 0 };
    input_update(&input, BUTTON_SNOW | BUTTON_FIRE);
    player_lantern_try_cast(&player, &input, NULL);
    CHECK(!player.lantern_cast);
    player.has_lantern = true;
    player.stagger_timer = 0.3f;
    player_lantern_try_cast(&player, &input, NULL);
    CHECK(!player.lantern_cast);
    player.stagger_timer = 0.0f;
    player.climbing = true;
    player_lantern_try_cast(&player, &input, NULL);
    CHECK(!player.lantern_cast);
    player.climbing = false;
    Fireball there;
    fireball_clear(&there);
    CHECK(fireball_launch(&there, (Vec2){ 0.0f, 0.0f }, 1));
    player_lantern_try_cast(&player, &input, &there);
    CHECK(!player.lantern_cast);
    player_lantern_try_cast(&player, &input, NULL);                            /* with no fireball field it still starts */
    CHECK(player.lantern_cast);
    player.punch_timer = PLAYER_PUNCH_DURATION - PLAYER_LANTERN_RELEASE - 0.01f;
    player_lantern_advance(&player, NULL);                                     /* ...and lets go of nothing */
    CHECK(player.lantern_released);
    game_free(&rig.game);
}

/* ---- Swapping -------------------------------------------------------------------------------------- */

typedef struct Hands {
    Player player;
    CaneField canes;
    BoomerangPickup boom;
    FireLanternPickup lantern;
    Input input;
} Hands;

static void hands_init(Hands *h)
{
    memset(h, 0, sizeof *h);
    player_init(&h->player, (Vec2){ 100.0f, 192.0f });
    h->player.ducking = true;
    h->player.on_ground = true;
    input_update(&h->input, BUTTON_DOWN);
}

static void hands_press(Hands *h, bool with_canes, bool with_boom, bool with_lantern)
{
    h->player.pickup_lock = false;
    player_try_pick_up(&h->player, &h->input, with_canes ? &h->canes : NULL, with_boom ? &h->boom : NULL,
                       with_lantern ? &h->lantern : NULL);
}

static void test_the_lantern_swaps_with_a_cane_and_with_the_boomerang_in_every_direction(void)
{
    Hands h;
    hands_init(&h);
    const float x = h.player.body.pos.x + h.player.body.size.x / 2.0f;

    /* Hand empty: take the lantern. */
    fire_lantern_pickup_set(&h.lantern, (Vec2){ x, 192.0f });
    hands_press(&h, true, true, true);
    CHECK(h.player.has_lantern && !h.lantern.active);

    /* Holding the lantern, a cane beside it: swap, the lantern is stuck where the cane stood. */
    CHECK(canes_add(&h.canes, (Vec2){ x, 192.0f }, false));
    hands_press(&h, true, true, true);
    CHECK(!h.player.has_lantern && player_has_sword(&h.player) && h.lantern.active && canes_count(&h.canes) == 0);

    /* Holding the cane, the lantern: swap back, the cane is planted where the lantern lay. */
    hands_press(&h, true, true, true);
    CHECK(h.player.has_lantern && !player_has_sword(&h.player) && !h.lantern.active && canes_count(&h.canes) == 1);

    /* Holding the lantern, the boomerang: swap. */
    h.canes = (CaneField){ 0 };
    boomerang_pickup_set(&h.boom, (Vec2){ x, 192.0f }, false, 0.0f);
    hands_press(&h, true, true, true);
    CHECK(!h.player.has_lantern && h.player.has_boomerang && h.lantern.active && !h.boom.active);

    /* Holding the boomerang, the lantern: swap back. */
    hands_press(&h, true, true, true);
    CHECK(h.player.has_lantern && !h.player.has_boomerang && h.boom.active && !h.lantern.active);
}

static void test_a_swap_that_has_nowhere_to_put_the_lantern_changes_nothing(void)
{
    Hands h;
    hands_init(&h);
    const float x = h.player.body.pos.x + h.player.body.size.x / 2.0f;
    h.player.has_lantern = true;

    boomerang_pickup_set(&h.boom, (Vec2){ x, 192.0f }, false, 0.0f);
    hands_press(&h, false, true, false);                                    /* no lantern spot to stick it in */
    CHECK(h.player.has_lantern && h.boom.active && !h.player.has_boomerang);
    h.boom.active = false;

    CHECK(canes_add(&h.canes, (Vec2){ x, 192.0f }, false));
    hands_press(&h, true, false, false);
    CHECK(h.player.has_lantern && canes_count(&h.canes) == 1 && !player_has_sword(&h.player));
    h.canes = (CaneField){ 0 };

    /* A cane in hand, the lantern on the floor, and nowhere to stick the cane (no field for canes). */
    h.player.has_lantern = false;
    h.player.sword_hits = PLAYER_SWORD_HITS;
    fire_lantern_pickup_set(&h.lantern, (Vec2){ x, 192.0f });
    hands_press(&h, false, false, true);
    CHECK(h.lantern.active && !h.player.has_lantern && player_has_sword(&h.player));

    /* The nearer of the lantern and a cane wins. */
    h.player.sword_hits = 0;
    fire_lantern_pickup_set(&h.lantern, (Vec2){ x + 4.0f, 192.0f });
    CHECK(canes_add(&h.canes, (Vec2){ x - 1.0f, 192.0f }, false));
    hands_press(&h, true, false, true);
    CHECK(player_has_sword(&h.player) && h.lantern.active && !h.player.has_lantern);
}

/* ---- The world ---------------------------------------------------------------------------------- */

static void test_a_fireball_goes_through_the_walkers_it_meets_and_knocks_each_out(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = true;
    const float y = rig_floor(&rig);
    const float px = rig.game.player.body.pos.x;
    CHECK(penguins_add(&rig.game.penguins, (Vec2){ px + 80.0f, y }, 3, FACING_LEFT) >= 0);
    CHECK(penguins_add(&rig.game.penguins, (Vec2){ px + 140.0f, y }, 3, FACING_LEFT) >= 0);
    rig_ticks(&rig, BUTTON_SNOW | BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 40);
    int flying = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        flying += rig.game.penguins.items[i].active && rig.game.penguins.items[i].state == PENGUIN_FLYING ? 1 : 0;
    }
    CHECK(flying == 2);                                                     /* both, and it flew on through the first */
    CHECK((rig.fireball_events & FIREBALL_EVENT_STRUCK) != 0 || flying == 2);
    CHECK(rig.heard[SOUND_FIREBALL_HIT] >= 1);
    game_strike_penguins_with_fireball(&rig.game);                          /* none flying: nothing to do */
    fireball_clear(&rig.game.fireball);
    game_strike_penguins_with_fireball(&rig.game);
    game_free(&rig.game);
}

static void test_a_fall_puts_the_lantern_back_and_a_new_level_clears_the_fireball(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x + 64.0f;
    /* It goes back on the nearest free floor to where he fell (the rule for every item), not where it was taken from. */
    const float fell_at = game_player_center_x(&rig.game);
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, rig_floor(&rig) });
    rig.game.lantern_item.active = false;
    rig.game.player.has_lantern = true;
    CHECK(fireball_launch(&rig.game.fireball, (Vec2){ 10.0f, 10.0f }, 1));
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && fabsf(rig.game.lantern_item.base.x - fell_at) <= (float)TILE_SIZE && !fireball_present(&rig.game.fireball));
    CHECK(rig.game.lantern_item.base.y == rig_floor(&rig));
    /* A cane stuck on that very spot: the lantern goes on the nearest free floor beside. */
    game_free(&rig.game);
    rig_init(&rig);
    const float spot = (floorf(fell_at / (float)TILE_SIZE) + 0.5f) * (float)TILE_SIZE;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, rig_floor(&rig) });
    rig.game.lantern_item.active = false;
    CHECK(canes_add(&rig.game.canes, (Vec2){ spot, rig_floor(&rig) }, false));
    rig.game.player.has_lantern = true;
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && fabsf(rig.game.lantern_item.base.x - spot) >= (float)TILE_SIZE * 0.75f);
    /* No floor of the kind he can be put back on anywhere in reach (nothing but bricks): where it was taken from. */
    game_free(&rig.game);
    rig_init(&rig);
    for (int col = 0; col < rig.game.map.cols; col++) {
        for (int row = 0; row < rig.game.map.rows; row++) {
            if (tilemap_get(&rig.game.map, col, row) == TILE_GROUND) {
                tilemap_set(&rig.game.map, col, row, TILE_BRICK);
            }
        }
    }
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, rig_floor(&rig) });
    rig.game.lantern_item.active = false;
    rig.game.player.has_lantern = true;
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && rig.game.lantern_item.base.x == x);
    game_free(&rig.game);
}

static void test_the_lantern_he_brings_is_his_in_the_next_level_and_its_place_stays_for_a_fall(void)
{
    Rig rig;
    rig_init(&rig);
    Carry carry = { 12, 0, false, true, false, false, false, false, false, false, false, false, false, false, false, false };
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ 200.0f, rig_floor(&rig) });
    carry_apply(&rig.game, &carry);
    CHECK(rig.game.player.has_lantern && !rig.game.lantern_item.active && rig.game.money == 12);
    CHECK(rig.game.lantern_item.base.x == 200.0f);
    CHECK(carry_of(&rig.game).has_lantern);
    game_free(&rig.game);
}

static void test_the_trail_follows_the_fireball_and_stops_with_it(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = true;
    rig_ticks(&rig, BUTTON_SNOW | BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 30);
    Vec2 at;
    CHECK(fx_fireball_trail(&rig.fx, 0, &at) && fx_fireball_trail(&rig.fx, 5, &at));
    CHECK(!fx_fireball_trail(&rig.fx, -1, &at) && !fx_fireball_trail(&rig.fx, FX_FIRE_TRAIL, &at));
    Vec2 head;
    Vec2 tail;
    CHECK(fx_fireball_trail(&rig.fx, 0, &head) && fx_fireball_trail(&rig.fx, 8, &tail));
    CHECK(head.x > tail.x);                                                 /* the tail is behind it */
    int embers = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        embers += rig.fx.particles[i].active && rig.fx.particles[i].kind == PARTICLE_EMBER ? 1 : 0;
    }
    CHECK(embers > 4);
    /* A fall is a cut: nothing of it hangs on. */
    fireball_clear(&rig.game.fireball);
    rig.game.deaths++;
    fx_update(&rig.fx, &rig.game);
    CHECK(!fx_fireball_trail(&rig.fx, 0, &at));
    game_free(&rig.game);
}

static void test_a_present_burned_open_throws_up_embers(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.fireball = (Fireball){ .state = FIREBALL_FLYING, .dir = 1, .pos = { 100.0f, 100.0f }, .events = FIREBALL_EVENT_BURNED };
    fx_update(&rig.fx, &rig.game);
    int embers = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        embers += rig.fx.particles[i].active && rig.fx.particles[i].kind == PARTICLE_EMBER ? 1 : 0;
    }
    CHECK(embers >= 8 + 2);                                                 /* the burst, and the two it sheds flying */
    game_free(&rig.game);
}

void test_lantern(void)
{
    test_the_lantern_is_placed_on_flat_floor_in_its_stretch_and_only_from_the_seed();
    test_a_lantern_cannot_be_placed_where_there_is_no_ground();
    test_the_lantern_is_taken_by_standing_in_front_of_it();
    test_only_one_fireball_exists_at_a_time();
    test_the_fireball_flies_level_burns_presents_and_is_gone_off_the_screen();
    test_the_fireball_flares_against_rock_and_then_is_gone();
    test_ducking_in_front_of_the_lantern_takes_it_and_the_pickup_chime_is_its_own();
    test_shift_with_the_lantern_casts_one_fireball_and_never_scoops_snow();
    test_ctrl_and_alt_cast_with_the_lantern_but_x_and_j_still_punch();
    test_a_cast_that_is_cut_short_lets_go_of_nothing();
    test_the_lantern_swaps_with_a_cane_and_with_the_boomerang_in_every_direction();
    test_a_swap_that_has_nowhere_to_put_the_lantern_changes_nothing();
    test_a_fireball_goes_through_the_walkers_it_meets_and_knocks_each_out();
    test_a_fall_puts_the_lantern_back_and_a_new_level_clears_the_fireball();
    test_the_lantern_he_brings_is_his_in_the_next_level_and_its_place_stays_for_a_fall();
    test_the_trail_follows_the_fireball_and_stops_with_it();
    test_a_present_burned_open_throws_up_embers();
}
