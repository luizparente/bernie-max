/*
 * test_icy_sword.c - The Icy Sword and the ice it makes (items/icy_sword.h, world/game_icy_sword.h, npc/freeze.h and the freeze of
 * penguins, worms, bats and the worms in the floor): where it lies, picking it up, never wearing, never thrown, what a swing does.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/icy_sword.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/freeze.h"
#include "npc/penguin.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_icy_sword.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_Y ((float)((LEVEL_ROWS - 2) * TILE_SIZE))

static void test_one_icy_sword_lies_on_open_floor_in_every_lake_level(void)
{
    for (uint32_t seed = 1; seed <= 30; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 97u));
        int swords = 0;
        for (int i = 0; i < MAX_CANES; i++) {
            const Cane *cane = &level.canes.items[i];
            if (!cane->active) {
                continue;
            }
            CHECK(cane_is_icy(cane));
            swords++;
            const float share = cane->base.x / (float)(params.length_cols * TILE_SIZE);
            CHECK(share >= ICY_SWORD_FIRST_SHARE - 0.02f && share <= ICY_SWORD_LAST_SHARE + 0.06f);        /* 10-30% in (a good spot may be a little on) */
            const int col = (int)floorf(cane->base.x / (float)TILE_SIZE);
            const TileType under = tilemap_get(&level.map, col, (int)floorf(cane->base.y / (float)TILE_SIZE));
            CHECK(under == TILE_ICE || under == TILE_GROUND);
        }
        CHECK(swords == 1);
        level_free(&level);
    }
}

static void test_placement_finds_a_spot_or_says_so(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, LEVEL_ROWS));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, LEVEL_ROWS - 2, col >= 20 && col < 30 ? TILE_THIN_ICE : TILE_ICE);
        tilemap_set(&map, col, LEVEL_ROWS - 1, TILE_GROUND);
    }
    CaneField canes;
    canes_clear(&canes);
    CHECK(icy_sword_place(&canes, &map, 3u, 22, 27) == false);          /* only thin ice there: no place, nothing planted */
    CHECK(canes.items[0].active == false);
    CHECK(icy_sword_place(&canes, &map, 3u, 10, 40));                    /* the stretch wraps round to a good spot */
    CHECK(cane_is_icy(&canes.items[0]) && canes.items[0].base.y == FLOOR_Y);
    canes_clear(&canes);
    tilemap_set(&map, 45, LEVEL_ROWS - 3, TILE_BRICK);                  /* something on the floor: not a free floor under it */
    CHECK(icy_sword_place(&canes, &map, 3u, 44, 46) == false);
    /* A pit beside the floor: not level ground (and a column with no floor at all has no surface row). */
    canes_clear(&canes);
    for (int row = 0; row < LEVEL_ROWS; row++) {
        tilemap_set(&map, 51, row, TILE_EMPTY);
    }
    CHECK(icy_sword_place(&canes, &map, 3u, 50, 52) == false);
    /* A ladder in the air over a good spot: not solid, but not open air either. */
    canes_clear(&canes);
    tilemap_set(&map, 11, LEVEL_ROWS - 4, TILE_LADDER);
    CHECK(icy_sword_place(&canes, &map, 3u, 11, 11) == false);
    tilemap_free(&map);
    const Cane plain = { .active = true, .hits_left = 5 };
    CHECK(!cane_is_icy(&plain));
}

typedef struct Rig {
    Game game;
    Input input;
} Rig;

static void rig_init(Rig *rig)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
    CHECK(game_init(&rig->game, VIEW_W, 31u, &params));
    penguins_clear(&rig->game.penguins);
    gulls_clear(&rig->game.gulls);
    sealions_clear(&rig->game.sealions);
    bats_clear(&rig->game.bats);
    burrowers_clear(&rig->game.burrowers);
    canes_clear(&rig->game.canes);
    rig->input = (Input){ 0 };
}

static void rig_ticks(Rig *rig, uint32_t buttons, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        input_update(&rig->input, buttons);
        game_update(&rig->game, &rig->input);
    }
}

/* He is standing at column `col` on the bank/ice at the spawn's floor. */
static void put_him(Rig *rig, float x)
{
    rig->game.player.body.pos.x = x;
    rig->game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    rig_ticks(rig, 0u, 30);
}

static void test_ducking_in_front_of_it_gives_him_a_sword_that_never_wears_and_cannot_be_thrown(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x + 40.0f;
    const float floor = rig.game.player.body.pos.y + rig.game.player.body.size.y;
    CHECK(canes_plant(&rig.game.canes, (Vec2){ x + 6.0f, floor }, false, 0.0f, ICY_SWORD_HITS, -1) >= 0);
    put_him(&rig, x);
    rig_ticks(&rig, BUTTON_DOWN, 30);
    CHECK(player_has_sword(&rig.game.player) && player_sword_is_icy(&rig.game.player));
    CHECK(!rig.game.canes.items[0].active || canes_count(&rig.game.canes) == 0);
    /* Shift does not throw it. */
    rig_ticks(&rig, 0u, 10);
    rig_ticks(&rig, BUTTON_SNOW, 40);
    rig_ticks(&rig, 0u, 20);
    CHECK(player_sword_is_icy(&rig.game.player) && projectile_pool_flying_count(&rig.game.projectiles) == 0);
    /* Smashing a present does not wear it: a swing with a block in reach. */
    const int col = (int)floorf((rig.game.player.body.pos.x + rig.game.player.body.size.x + 4.0f) / (float)TILE_SIZE);
    tilemap_set(&rig.game.map, col, (int)floorf((floor - 8.0f) / (float)TILE_SIZE), TILE_PRESENT);
    rig.game.player.facing = FACING_RIGHT;
    for (int i = 0; i < 3; i++) {
        rig_ticks(&rig, BUTTON_PUNCH, 1);
        rig_ticks(&rig, 0u, 30);
    }
    CHECK(rig.game.player.sword_hits == ICY_SWORD_HITS);
    /* It is one of his items: it goes with him to the next place as one, and a candy cane after it leaves nothing behind. */
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.items.held == STAGE_ITEM_ICY_SWORD && carry.items.found == 1u << STAGE_ITEM_ICY_SWORD && carry.sword_hits == 0);
    canes_clear(&rig.game.canes);
    CHECK(canes_add(&rig.game.canes, (Vec2){ rig.game.player.body.pos.x + 6.0f, floor }, false));
    rig_ticks(&rig, 0u, 20);
    rig_ticks(&rig, BUTTON_DOWN, 30);
    CHECK(rig.game.player.sword_hits == PLAYER_SWORD_HITS && canes_count(&rig.game.canes) == 0);
    CHECK(rig.game.items_found == 1u << STAGE_ITEM_ICY_SWORD);
    game_free(&rig.game);
}

static void test_grabbing_it_with_shift_keeps_it_instead_of_throwing_it(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = rig.game.player.body.pos.x + 40.0f;
    const float floor = rig.game.player.body.pos.y + rig.game.player.body.size.y;
    CHECK(canes_plant(&rig.game.canes, (Vec2){ x + 6.0f, floor }, false, 0.0f, ICY_SWORD_HITS, -1) >= 0);
    put_him(&rig, x);
    rig_ticks(&rig, BUTTON_SNOW, 50);
    rig_ticks(&rig, 0u, 40);
    CHECK(player_sword_is_icy(&rig.game.player));
    CHECK(projectile_pool_flying_count(&rig.game.projectiles) == 0);
    game_free(&rig.game);
}

/* A swing in front of him: puts a creature in reach and holds the sword out for a punch. */
static void swing(Rig *rig)
{
    rig->game.player.sword_hits = ICY_SWORD_HITS;
    rig->game.player.facing = FACING_RIGHT;
    rig_ticks(rig, BUTTON_PUNCH, 1);
    rig_ticks(rig, 0u, 8);
}

static void test_a_swing_freezes_penguins_for_five_seconds_instead_of_throwing_them(void)
{
    Rig rig;
    rig_init(&rig);
    put_him(&rig, rig.game.player.body.pos.x);
    const Body *body = &rig.game.player.body;
    const Vec2 feet = { body->pos.x + body->size.x + 14.0f, body->pos.y + body->size.y };
    const int index = penguins_add(&rig.game.penguins, feet, 3, FACING_LEFT);
    CHECK(index == 0);
    const float at = rig.game.penguins.items[0].body.pos.x;
    rig.game.penguins.items[0].frozen = 0.0f;
    swing(&rig);
    Penguin *penguin = &rig.game.penguins.items[0];
    CHECK(penguin->frozen > 0.0f && penguin->state == PENGUIN_WALKING);
    CHECK(fabsf(penguin->body.pos.x - at) < 6.0f);                      /* not thrown away */
    CHECK(penguins_touching(&rig.game.penguins, body_rect(body)) < 0);   /* a block of ice hurts nothing */
    rig_ticks(&rig, 0u, (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND) - 20);
    CHECK(penguin->frozen > 0.0f && fabsf(penguin->body.pos.x - at) < 6.0f);
    bool thawed = false;
    for (int i = 0; i < 60 && !thawed; i++) {
        rig_ticks(&rig, 0u, 1);
        thawed = (penguin->events & PENGUIN_EVENT_THAWED) != 0;
    }
    CHECK(thawed && penguin->frozen == 0.0f);
    /* A flying one cannot be frozen; a normal blow breaks the ice. */
    CHECK(penguins_freeze(&rig.game.penguins, penguin_rect(penguin)) == 1);
    CHECK(penguins_freeze(&rig.game.penguins, penguin_rect(penguin)) == 0);
    CHECK(penguins_freeze(&rig.game.penguins, (Rect){ 0.0f, 0.0f, 3.0f, 3.0f }) == 0);
    CHECK(penguins_strike(&rig.game.penguins, penguin_rect(penguin), 1) == 1 && penguin->frozen == 0.0f && penguin->state == PENGUIN_FLYING);
    CHECK(penguins_freeze(&rig.game.penguins, penguin_rect(penguin)) == 0);
    game_free(&rig.game);
}

static void test_a_swing_freezes_bats_burrowers_gulls_and_sealions_too(void)
{
    Rig rig;
    rig_init(&rig);
    put_him(&rig, rig.game.player.body.pos.x);
    const Body *body = &rig.game.player.body;
    const float front = body->pos.x + body->size.x + 8.0f;
    const float mid = body->pos.y + body->size.y - 12.0f;
    CHECK(bats_add(&rig.game.bats, (Vec2){ front, mid + BAT_ROOST_INSET_PX }, 3u));      /* asleep in a roof that is just there */
    rig.game.bats.items[0].waker.awakens = false;
    rig.game.bats.items[0].waker.late_riser = false;
    CHECK(gulls_add(&rig.game.gulls, (Vec2){ front + 4.0f, mid }, 3u));
    rig.game.gulls.items[0].cruise_time = 0.0f;
    CHECK(sealions_add_sleeper(&rig.game.sealions, (Vec2){ front + 20.0f, body->pos.y + body->size.y }, 3u) == 0);
    CHECK(burrowers_add(&rig.game.burrowers, (Vec2){ front + 2.0f, body->pos.y + body->size.y }, 3u));
    rig.game.burrowers.items[0].phase = BURROWER_GRAB;
    rig.game.burrowers.items[0].time = 0.0f;
    swing(&rig);
    CHECK(rig.game.bats.items[0].frozen > 0.0f);
    CHECK(rig.game.gulls.items[0].frozen > 0.0f);
    CHECK(rig.game.sealions.items[0].frozen > 0.0f);
    CHECK(rig.game.burrowers.items[0].frozen > 0.0f);
    /* Frozen: harmless, and held. */
    CHECK(bats_touching(&rig.game.bats, body_rect(body)) < 0 && burrowers_touching(&rig.game.burrowers, body_rect(body)) < 0);
    const Vec2 held = rig.game.bats.items[0].pos;
    rig_ticks(&rig, 0u, 60);
    CHECK(rig.game.bats.items[0].pos.x == held.x && rig.game.bats.items[0].pos.y == held.y);
    /* Thawed: events, and they carry on; a blow breaks the ice. */
    rig_ticks(&rig, 0u, (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND));
    CHECK(rig.game.bats.items[0].frozen == 0.0f && rig.game.burrowers.items[0].frozen == 0.0f);
    CHECK(bats_freeze(&rig.game.bats, bat_rect(&rig.game.bats.items[0])) == 1);
    CHECK(bats_freeze(&rig.game.bats, bat_rect(&rig.game.bats.items[0])) == 0);
    CHECK(bats_strike(&rig.game.bats, bat_rect(&rig.game.bats.items[0]), 1) == 1 && rig.game.bats.items[0].frozen == 0.0f);
    CHECK(bats_freeze(&rig.game.bats, bat_rect(&rig.game.bats.items[0])) == 0);          /* a struck bat is not frozen */
    CHECK(burrowers_freeze(&rig.game.burrowers, burrower_rect(&rig.game.burrowers.items[0])) <= 1);
    Burrower *worm = &rig.game.burrowers.items[0];
    worm->phase = BURROWER_GRAB;
    worm->frozen = 0.0f;
    CHECK(burrowers_freeze(&rig.game.burrowers, burrower_rect(worm)) == 1 && (worm->events & BURROWER_EVENT_FROZEN));
    CHECK(burrowers_strike(&rig.game.burrowers, burrower_rect(worm)) == 1 && worm->frozen == 0.0f);
    CHECK(burrowers_freeze(&rig.game.burrowers, (Rect){ 0.0f, 0.0f, 2.0f, 2.0f }) == 0);
    game_free(&rig.game);
}

static void test_no_sword_no_freeze_and_a_plain_cane_still_wears(void)
{
    Rig rig;
    rig_init(&rig);
    put_him(&rig, rig.game.player.body.pos.x);
    const Body *body = &rig.game.player.body;
    const Vec2 feet = { body->pos.x + body->size.x + 14.0f, body->pos.y + body->size.y };
    CHECK(penguins_add(&rig.game.penguins, feet, 3, FACING_LEFT) == 0);
    game_update_icy_sword(&rig.game);                                   /* nothing in his hand */
    CHECK(rig.game.penguins.items[0].frozen == 0.0f);
    rig.game.player.sword_hits = 3;                                     /* a candy cane, three hits left */
    rig.game.player.facing = FACING_RIGHT;
    rig_ticks(&rig, BUTTON_PUNCH, 1);
    rig_ticks(&rig, 0u, 8);
    CHECK(rig.game.penguins.items[0].frozen == 0.0f && rig.game.penguins.items[0].state == PENGUIN_FLYING);
    CHECK(rig.game.player.sword_hits == 2 && !player_sword_is_icy(&rig.game.player));
    game_free(&rig.game);
}

/* The Icy Sword is his for good (2026-12-29): the water does not take it. A candy cane goes back on the nearest floor to where he sank, here the ice, with the wear it had. */
static void test_the_water_takes_a_candy_cane_to_the_ice_nearest_where_he_sank_but_not_the_sword(void)
{
    Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
    CHECK(game_init(&game, VIEW_W, 7, &params));
    const int before = canes_count(&game.canes);
    const float sank_at = 100.0f * (float)TILE_SIZE;
    game.player.sword_hits = ICY_SWORD_HITS;
    game_begin_lava_fall(&game, sank_at);
    CHECK(player_sword_is_icy(&game.player) && canes_count(&game.canes) == before);
    game.player.sword_hits = 2;
    game_begin_lava_fall(&game, sank_at);
    CHECK(!player_has_sword(&game.player) && canes_count(&game.canes) == before + 1);
    int found = 0;
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game.canes.items[i];
        if (cane->active && cane->hits_left == 2 && fabsf(cane->base.x - sank_at) <= (float)(3 * TILE_SIZE)) {
            found++;
            const int col = (int)floorf(cane->base.x / (float)TILE_SIZE);
            CHECK(tilemap_get(&game.map, col, (int)floorf(cane->base.y / (float)TILE_SIZE)) == TILE_ICE);
        }
    }
    CHECK(found == 1);
    game_free(&game);
}

/* The class rule (2026-12-20): a blow that lands bounces him, the Icy Sword's too. */
static void test_a_blade_that_lands_bounces_him_like_any_blow(void)
{
    Rig rig;
    rig_init(&rig);
    put_him(&rig, rig.game.player.body.pos.x);
    const Body *body = &rig.game.player.body;
    const Vec2 feet = { body->pos.x + body->size.x + 14.0f, body->pos.y + body->size.y };
    CHECK(penguins_add(&rig.game.penguins, feet, 3, FACING_LEFT) == 0);
    rig.game.player.sword_hits = ICY_SWORD_HITS;
    rig.game.player.facing = FACING_RIGHT;
    rig_ticks(&rig, BUTTON_PUNCH, 1);
    float highest = 0.0f;
    const float start_y = rig.game.player.body.pos.y;
    for (int i = 0; i < 10; i++) {
        rig_ticks(&rig, 0u, 1);
        highest = fmaxf(highest, start_y - rig.game.player.body.pos.y);
    }
    CHECK(rig.game.penguins.items[0].frozen > 0.0f && highest > 1.0f);        /* it froze, and he rose off the ice */
    game_free(&rig.game);
}

void test_icy_sword(void)
{
    test_the_water_takes_a_candy_cane_to_the_ice_nearest_where_he_sank_but_not_the_sword();
    test_one_icy_sword_lies_on_open_floor_in_every_lake_level();
    test_placement_finds_a_spot_or_says_so();
    test_ducking_in_front_of_it_gives_him_a_sword_that_never_wears_and_cannot_be_thrown();
    test_grabbing_it_with_shift_keeps_it_instead_of_throwing_it();
    test_a_swing_freezes_penguins_for_five_seconds_instead_of_throwing_them();
    test_a_swing_freezes_bats_burrowers_gulls_and_sealions_too();
    test_no_sword_no_freeze_and_a_plain_cane_still_wears();
    test_a_blade_that_lands_bounces_him_like_any_blow();
}
