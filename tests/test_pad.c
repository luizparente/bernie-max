/*
 * test_pad.c - The USB controller: what its inputs mean (core/padmap) and how its one attack
 * button picks the attack (player/player_attack).
 */
#include <string.h>

#include "core/input.h"
#include "core/padmap.h"
#include "core/tuning.h"
#include "player/player.h"
#include "player/player_attack.h"
#include "test.h"

static PadReading reading(int x, int y, int hat, uint32_t buttons)
{
    return (PadReading){ x, y, (uint8_t)hat, buttons };
}

static uint32_t bit(int number)
{
    return 1u << number;
}

/* ---- The bindings -------------------------------------------------------- */

static void test_buttons_of_the_pad(void)
{
    /* The numbers measured on the real pad: B 0, A 1, Select 8, Start 9. */
    PadReading idle = reading(0, 0, 0, 0u);
    CHECK(padmap_buttons(&idle) == 0u);
    PadReading b = reading(0, 0, 0, bit(0));
    CHECK(padmap_buttons(&b) == (uint32_t)BUTTON_JUMP);
    PadReading a = reading(0, 0, 0, bit(1));
    CHECK(padmap_buttons(&a) == (uint32_t)BUTTON_ATTACK);
    PadReading select = reading(0, 0, 0, bit(8));
    CHECK(padmap_buttons(&select) == (uint32_t)BUTTON_CONFIRM);
    PadReading start = reading(0, 0, 0, bit(9));
    CHECK(padmap_buttons(&start) == 0u);                /* Start is an event, not a held button */
    CHECK(padmap_is_start(9));
    CHECK(!padmap_is_start(8) && !padmap_is_start(0) && !padmap_is_start(1));

    /* The other buttons of a twelve-button pad do nothing, and two at once both count. */
    PadReading others = reading(0, 0, 0, bit(2) | bit(3) | bit(4) | bit(5) | bit(6) | bit(7) | bit(10) | bit(11) | bit(31));
    CHECK(padmap_buttons(&others) == 0u);
    PadReading both = reading(0, 0, 0, bit(0) | bit(1));
    CHECK(padmap_buttons(&both) == (uint32_t)(BUTTON_JUMP | BUTTON_ATTACK));
}

static void test_directions_from_axes(void)
{
    /* Full push, as the real pad reports (+-32767): each way, and its opposite stays off. */
    PadReading left = reading(-32767, 0, 0, 0u);
    CHECK(padmap_buttons(&left) == (uint32_t)BUTTON_LEFT);
    PadReading right = reading(32767, 0, 0, 0u);
    CHECK(padmap_buttons(&right) == (uint32_t)BUTTON_RIGHT);
    PadReading up = reading(0, -32767, 0, 0u);
    CHECK(padmap_buttons(&up) == (uint32_t)(BUTTON_UP | BUTTON_JUMP));    /* Up climbs and jumps, as the keyboard's Up does */
    PadReading down = reading(0, 32767, 0, 0u);
    CHECK(padmap_buttons(&down) == (uint32_t)BUTTON_DOWN);
    PadReading diagonal = reading(32767, -32767, 0, bit(0));
    CHECK(padmap_buttons(&diagonal) == (uint32_t)(BUTTON_RIGHT | BUTTON_UP | BUTTON_JUMP));
    PadReading corner = reading(-32768, 32767, 0, 0u);
    CHECK(padmap_buttons(&corner) == (uint32_t)(BUTTON_LEFT | BUTTON_DOWN));
}

static void test_the_resting_pad_is_not_a_push(void)
{
    /* The pad measured: it rests at about +-130 off centre, and a push has to be firm. */
    PadReading resting = reading(-129, 128, 0, 0u);
    CHECK(padmap_buttons(&resting) == 0u);
    PadReading just_short_left = reading(-PAD_AXIS_THRESHOLD + 1, 0, 0, 0u);
    CHECK(padmap_buttons(&just_short_left) == 0u);
    PadReading just_left = reading(-PAD_AXIS_THRESHOLD, 0, 0, 0u);
    CHECK(padmap_buttons(&just_left) == (uint32_t)BUTTON_LEFT);
    PadReading just_short_right = reading(PAD_AXIS_THRESHOLD - 1, 0, 0, 0u);
    CHECK(padmap_buttons(&just_short_right) == 0u);
    PadReading just_right = reading(PAD_AXIS_THRESHOLD, 0, 0, 0u);
    CHECK(padmap_buttons(&just_right) == (uint32_t)BUTTON_RIGHT);
    PadReading just_short_up = reading(0, -PAD_AXIS_THRESHOLD + 1, 0, 0u);
    CHECK(padmap_buttons(&just_short_up) == 0u);
    PadReading just_up = reading(0, -PAD_AXIS_THRESHOLD, 0, 0u);
    CHECK(padmap_buttons(&just_up) == (uint32_t)(BUTTON_UP | BUTTON_JUMP));
    PadReading just_short_down = reading(0, PAD_AXIS_THRESHOLD - 1, 0, 0u);
    CHECK(padmap_buttons(&just_short_down) == 0u);
    PadReading just_down = reading(0, PAD_AXIS_THRESHOLD, 0, 0u);
    CHECK(padmap_buttons(&just_down) == (uint32_t)BUTTON_DOWN);
}

static void test_directions_from_a_hat(void)
{
    /* A pad that reports its direction pad as a hat works as well. */
    PadReading up = reading(0, 0, PAD_HAT_UP, 0u);
    CHECK(padmap_buttons(&up) == (uint32_t)(BUTTON_UP | BUTTON_JUMP));
    PadReading right = reading(0, 0, PAD_HAT_RIGHT, 0u);
    CHECK(padmap_buttons(&right) == (uint32_t)BUTTON_RIGHT);
    PadReading down = reading(0, 0, PAD_HAT_DOWN, 0u);
    CHECK(padmap_buttons(&down) == (uint32_t)BUTTON_DOWN);
    PadReading left = reading(0, 0, PAD_HAT_LEFT, 0u);
    CHECK(padmap_buttons(&left) == (uint32_t)BUTTON_LEFT);
    PadReading corner = reading(0, 0, PAD_HAT_UP | PAD_HAT_RIGHT, 0u);
    CHECK(padmap_buttons(&corner) == (uint32_t)(BUTTON_UP | BUTTON_JUMP | BUTTON_RIGHT));
}

/* ---- The one attack button ----------------------------------------------- */

static Player stood_on(bool snow)
{
    Player player;
    player_init(&player, (Vec2){ 100.0f, 100.0f });
    player.on_ground = true;
    player.on_snow = snow;
    return player;
}

/* What A turns into, on a fresh press. */
static uint32_t first_press(const Player *player)
{
    AttackPad pad = { 0u, 0 };
    return attack_resolve(&pad, player, BUTTON_ATTACK);
}

static void test_a_punches_with_nothing_to_use(void)
{
    const Player bare = stood_on(false);
    CHECK(first_press(&bare) == (uint32_t)BUTTON_PUNCH);
    CHECK(first_press(NULL) == (uint32_t)BUTTON_PUNCH);         /* the menus, the map, the pause menu: A chooses */
}

static void test_a_throws_snow_where_there_is_snow(void)
{
    const Player on_snow = stood_on(true);
    CHECK(first_press(&on_snow) == (uint32_t)BUTTON_SNOW);
    /* ...but a menu has no player, so no snow. */
    CHECK(first_press(NULL) == (uint32_t)BUTTON_PUNCH);
}

static void test_a_uses_the_item_in_his_hand(void)
{
    const uint32_t shift = (uint32_t)(BUTTON_SNOW | BUTTON_FIRE);

    /* The Fire Lantern (and so the Pop Cannon and the Yo-Yo, which sit in its slot): on snow or off it. */
    for (int snow = 0; snow < 2; snow++) {
        Player lantern = stood_on(snow != 0);
        lantern.has_lantern = true;
        CHECK(first_press(&lantern) == shift);
        lantern.lantern_is_cannon = true;
        CHECK(first_press(&lantern) == shift);
        lantern.lantern_is_cannon = false;
        lantern.lantern_is_yoyo = true;
        CHECK(first_press(&lantern) == shift);

        Player boomerang = stood_on(snow != 0);
        boomerang.has_boomerang = true;
        boomerang.boomerang.flying = false;
        CHECK(first_press(&boomerang) == shift);
    }

    /* A boomerang that is away is not in his hand: snow or a punch, as with nothing. */
    Player away = stood_on(true);
    away.has_boomerang = true;
    away.boomerang.flying = true;
    CHECK(first_press(&away) == (uint32_t)BUTTON_SNOW);
    away.on_snow = false;
    CHECK(first_press(&away) == (uint32_t)BUTTON_PUNCH);
}

static void test_a_swings_a_sword(void)
{
    /* A cane in his hand is swung (a punch), on snow too: Shift would throw it away. */
    for (int snow = 0; snow < 2; snow++) {
        Player sword = stood_on(snow != 0);
        sword.sword_hits = 3;
        CHECK(first_press(&sword) == (uint32_t)BUTTON_PUNCH);
    }
}

static void test_the_choice_is_kept_while_a_is_held(void)
{
    AttackPad pad = { 0u, 0 };
    Player player = stood_on(true);

    /* Pressed on snow: snow, for as long as it stays down, wherever he walks. */
    CHECK(attack_resolve(&pad, &player, BUTTON_ATTACK) == (uint32_t)BUTTON_SNOW);
    player.on_snow = false;
    player.has_lantern = true;
    CHECK(attack_resolve(&pad, &player, BUTTON_ATTACK | BUTTON_RIGHT) ==
          (uint32_t)(BUTTON_SNOW | BUTTON_RIGHT));

    /* Let go, and the next press looks again: the lantern. */
    CHECK(attack_resolve(&pad, &player, BUTTON_RIGHT) == (uint32_t)BUTTON_RIGHT);
    CHECK(pad.mode == 0u && !pad.down);
    CHECK(attack_resolve(&pad, &player, BUTTON_ATTACK) == (uint32_t)(BUTTON_SNOW | BUTTON_FIRE));
    player.has_lantern = false;
    CHECK(attack_resolve(&pad, &player, BUTTON_ATTACK) == (uint32_t)(BUTTON_SNOW | BUTTON_FIRE));
    CHECK(attack_resolve(&pad, &player, 0u) == 0u);
    CHECK(attack_resolve(&pad, &player, BUTTON_ATTACK) == (uint32_t)BUTTON_PUNCH);
}

static void test_other_buttons_pass_through(void)
{
    AttackPad pad = { 0u, 0 };
    const Player bare = stood_on(false);
    const uint32_t others = BUTTON_LEFT | BUTTON_JUMP | BUTTON_CONFIRM | BUTTON_DOWN;
    CHECK(attack_resolve(&pad, &bare, others) == others);
    CHECK(attack_resolve(&pad, &bare, others | BUTTON_ATTACK) == (others | BUTTON_PUNCH));
    /* The keyboard's own attack buttons are untouched by it. */
    CHECK(attack_resolve(&pad, &bare, BUTTON_SNOW | BUTTON_FIRE) == (uint32_t)(BUTTON_SNOW | BUTTON_FIRE));
}

/* ---- What it does in the game --------------------------------------------- */

static const char *const k_floor[] = {
    "................", "................", "................", "................",
    "................", "................", "................", "................",
    "................", "................", "................", ".P..............",
    "################", "################",
};

typedef struct Rig {
    TileMap map;
    Player player;
    CaneField canes;
    PenguinField penguins;
    ProjectilePool projectiles;
    DebrisPool debris;
    Input input;
    AttackPad pad;
} Rig;

static void rig_init(Rig *rig)
{
    Vec2 spawn;
    CHECK(tilemap_load_ascii(&rig->map, k_floor, 14, &spawn));
    player_init(&rig->player, spawn);
    canes_clear(&rig->canes);
    penguins_clear(&rig->penguins);
    projectile_pool_clear(&rig->projectiles);
    debris_pool_clear(&rig->debris);
    rig->input = (Input){ 0, 0, 0 };
    rig->pad = (AttackPad){ 0u, 0 };
}

/* One tick with A (and whatever else) held, as main.c does it. */
static void rig_tick(Rig *rig, uint32_t held)
{
    input_update(&rig->input, attack_resolve(&rig->pad, &rig->player, held));
    player_update(&rig->player, &rig->input, &rig->map, &rig->canes, NULL, NULL, &rig->penguins,
                  &rig->projectiles, &rig->debris, NULL);
}

static void test_a_throws_a_snowball_in_the_game(void)
{
    Rig rig;
    rig_init(&rig);
    for (int i = 0; i < 5; i++) {
        rig_tick(&rig, 0u);                     /* settles */
    }
    CHECK(rig.player.on_snow);
    rig_tick(&rig, BUTTON_ATTACK);
    CHECK(rig.player.snow_active);              /* the scoop-and-throw cycle began */
    CHECK(rig.player.punch_timer == 0.0f);      /* ...and not a punch */
    tilemap_free(&rig.map);
}

static void test_a_punches_in_the_game_without_snow(void)
{
    Rig rig;
    rig_init(&rig);
    rig.player.snowless = true;                 /* the house, the cave: no snow to scoop */
    for (int i = 0; i < 5; i++) {
        rig_tick(&rig, 0u);
    }
    CHECK(!rig.player.on_snow);
    rig_tick(&rig, BUTTON_ATTACK);
    CHECK(rig.player.punch_timer > 0.0f);
    CHECK(!rig.player.snow_active);
    tilemap_free(&rig.map);
}

static void test_a_throws_the_boomerang_in_the_game(void)
{
    Rig rig;
    rig_init(&rig);
    rig.player.has_boomerang = true;
    for (int i = 0; i < 5; i++) {
        rig_tick(&rig, 0u);
    }
    CHECK(rig.player.on_snow);                  /* on snow, and still the boomerang goes: items come first */
    rig_tick(&rig, BUTTON_ATTACK);
    CHECK(rig.player.boom_active);
    CHECK(!rig.player.snow_active);
    tilemap_free(&rig.map);
}

static void test_a_swings_the_sword_in_the_game(void)
{
    Rig rig;
    rig_init(&rig);
    rig.player.sword_hits = 3;
    for (int i = 0; i < 5; i++) {
        rig_tick(&rig, 0u);
    }
    rig_tick(&rig, BUTTON_ATTACK);
    CHECK(rig.player.punch_timer > 0.0f);       /* swung, on snow, not thrown */
    CHECK(!rig.player.snow_active);
    CHECK(player_has_sword(&rig.player));
    tilemap_free(&rig.map);
}

void test_pad(void)
{
    test_buttons_of_the_pad();
    test_directions_from_axes();
    test_the_resting_pad_is_not_a_push();
    test_directions_from_a_hat();
    test_a_punches_with_nothing_to_use();
    test_a_throws_snow_where_there_is_snow();
    test_a_uses_the_item_in_his_hand();
    test_a_swings_a_sword();
    test_the_choice_is_kept_while_a_is_held();
    test_other_buttons_pass_through();
    test_a_throws_a_snowball_in_the_game();
    test_a_punches_in_the_game_without_snow();
    test_a_throws_the_boomerang_in_the_game();
    test_a_swings_the_sword_in_the_game();
}
