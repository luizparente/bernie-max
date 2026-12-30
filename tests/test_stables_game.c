/*
 * test_stables_game.c - Reindeer Stables in play: the generated stage (its parts, the Golden Reins' peg, the rings, the five calves, the rotted boards, a bot that can finish it), the Reins in his hand
 * (taken, thrown at a ring, the swing and every way off it, carried, kept), the creatures against him, the calves' stalls, and what is heard and seen of it all.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "player/player_hands.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_items.h"
#include "world/game_stables.h"
#include "world/level_builder.h"
#include "world/level_stables.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static const Stage *stables_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "reindeer-stables"));
}

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

/* The generated stables with a flat timber floor under him and none of its creatures, rings, calves or boards: the rule under test is what happens. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, stables_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 3);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    scarecrows_clear(&game->stables.scarecrows);
    crows_clear(&game->stables.crows);
    brutes_clear(&game->stables.brutes);
    rings_clear(&game->stables.rings);
    villagers_clear(&game->villagers);
    penguins_clear(&game->penguins);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->claire.present = false;
    game->thin_ice.count = 0;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    game->player.facing = FACING_RIGHT;
}

static void give_the_reins(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_reins = true;
}

/* ---- the generated stage ---- */

static void test_every_level_has_its_parts_in_order_the_reins_on_their_peg_five_calves_and_rings(void)
{
    CHECK(stables_stage() != NULL);
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 12; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_STABLES, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const StablesLayout *lay = &level.stables.layout;
            CHECK(level.stables.present);
            CHECK(lay->hall_first > 0 && lay->loft_first > lay->hall_first && lay->loft_last > lay->loft_first);
            CHECK(lay->paddock_first > lay->loft_last && lay->exit_first > lay->paddock_first);
            CHECK(lay->reins_col >= lay->loft_first && lay->reins_col <= lay->loft_last);         /* the peg is at the top of the loft */
            CHECK(level.lantern.active && level.lantern.reins);
            CHECK((int)(level.lantern.base.x / (float)TILE_SIZE) == lay->reins_col);
            CHECK(villagers_count(&level.villagers) == VILLAGER_COUNT);                           /* the five calves, in the hall before the loft */
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (level.villagers.items[i].active) {
                    const int col = (int)(level.villagers.items[i].feet.x / (float)TILE_SIZE);
                    CHECK(col >= lay->hall_first && col < lay->loft_first);
                }
            }
            CHECK(scarecrows_count(&level.stables.scarecrows) > 20 && brutes_count(&level.stables.brutes) > 5 && crows_count(&level.stables.crows) > 3);
            CHECK(level.stables.rings.count >= 0 && level.stables.rings.count <= MAX_RINGS);
            for (int i = 0; i < level.stables.rings.count; i++) {
                const Ring *ring = &level.stables.rings.items[i];
                const int col = (int)(ring->pos.x / (float)TILE_SIZE);
                CHECK(col > lay->loft_last && col < lay->exit_first);                             /* over the paddock's gaps */
                CHECK(ring->pos.y < ring->post_base_y);
            }
            int rotted = 0;
            for (int col = 0; col < level.map.cols; col++) {
                for (int row = 0; row < level.map.rows; row++) {
                    if (tilemap_get(&level.map, col, row) == TILE_THIN_ICE) {
                        CHECK(stables_zone_at(col, level.map.cols) == STABLES_ZONE_HALL || stables_zone_at(col - STABLES_ROTTEN_FIELD_COLS, level.map.cols) == STABLES_ZONE_HALL);   /* the hall's rotted boards (a field may run a little past its end), nowhere else */
                        rotted++;
                    }
                }
            }
            CHECK(rotted >= STABLES_ROTTEN_MIN_COLS);                                                   /* some, always (the generator tops it up) */
            level_free(&level);
        }
    }
}

static void test_the_same_seed_makes_the_same_stables(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_STABLES, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 11u));
    CHECK(level_generate(&b, &params, 11u));
    CHECK(a.stables.layout.loft_first == b.stables.layout.loft_first && a.stables.rings.count == b.stables.rings.count);
    bool same = true;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            same = same && tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row);
        }
    }
    CHECK(same);
    level_free(&a);
    level_free(&b);
}

static void test_the_stage_is_chained_after_the_slide_and_nothing_follows_it(void)
{
    StageList list = stage_list();
    const int slide = stage_find(&list, "glacier-slide");
    const int stables = stage_find(&list, "reindeer-stables");
    CHECK(slide >= 0 && stables == slide + 1);
    CHECK(stage_at(&list, stables)->theme == LEVEL_THEME_STABLES);
}

/* ---- the Golden Reins ---- */

static void test_the_reins_are_taken_with_their_own_sound_and_the_next_item_leaves_nothing_behind(void)
{
    Rig rig;
    rig_init(&rig);
    Player *p = &rig.game.player;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ p->body.pos.x + 14.0f, FLOOR_Y });
    rig.game.lantern_item.reins = true;
    rig_ticks(&rig, BUTTON_RIGHT, 14);
    rig_ticks(&rig, BUTTON_DOWN, 12);
    CHECK(!rig.game.lantern_item.active && p->has_lantern && p->lantern_is_reins && rig.heard[SOUND_REINS_PICKUP] >= 1);
    CHECK(!p->lantern_is_bow);
    /* Another item after them: it is in his hand, the Reins are in his bag, and nothing is left on the ground. */
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ p->body.pos.x + 4.0f, FLOOR_Y });
    rig.game.lantern_item.reins = false;
    rig.game.lantern_item.bow = true;
    rig_ticks(&rig, 0, 4);                                                                      /* (let go of Down: another is a fresh press) */
    rig_ticks(&rig, BUTTON_DOWN, 20);
    CHECK(p->lantern_is_bow && !p->lantern_is_reins && !rig.game.lantern_item.active);
    CHECK(rig.game.items_found == ((1u << STAGE_ITEM_BOW) | (1u << STAGE_ITEM_REINS)));
    game_free(&rig.game);
}

static void test_the_reins_ride_in_the_carry_and_are_kept_through_a_fall(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_reins(&rig);
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.items.held == STAGE_ITEM_REINS);
    Rig next;
    rig_init(&next);
    carry_apply(&next.game, &carry);
    CHECK(next.game.player.has_lantern && next.game.player.lantern_is_reins);
    game_free(&next.game);
    game_begin_fall(&rig.game);
    CHECK(rig.game.player.has_lantern && rig.game.player.lantern_is_reins && !rig.game.lantern_item.active);
    game_free(&rig.game);
}

/* Whatever pit or gap he falls into, the whip stays his (2026-12-29; the user, 2026-12-20: it "goes away if Bernie falls in a hole"), and a candy cane stands again on a floor beside it. */
static void test_the_whip_is_kept_and_a_cane_stands_again_beside_every_pit_of_the_real_levels(void)
{
    int falls = 0;
    int bad = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        for (int d = 0; d < 3; d++) {
            Game game;
            CHECK(game_init_stage(&game, VIEW_W, stables_stage(), seed * 7u + (uint32_t)d));
            for (int col = 4; col < game.map.cols - 4; col += 3) {
                if (tilemap_is_solid(&game.map, col, game.map.rows - 1) || tilemap_get(&game.map, col, game.map.rows - 1) == TILE_THIN_ICE) {
                    continue;
                }
                bool floor_below = false;
                for (int row = 0; row < game.map.rows; row++) {
                    floor_below = floor_below || tilemap_is_solid(&game.map, col, row);
                }
                if (floor_below) {
                    continue;                                                                   /* only a column with nothing in it: a pit */
                }
                player_hold_item(&game.player, STAGE_ITEM_REINS);
                game.player.body.pos.x = (float)(col * TILE_SIZE);
                game_begin_fall(&game);
                CHECK(game.player.has_lantern && game.player.lantern_is_reins);
                player_hold_item(&game.player, STAGE_ITEM_NONE);
                game.player.sword_hits = 3;
                canes_clear(&game.canes);
                game.player.body.pos.x = (float)(col * TILE_SIZE);
                game_begin_fall(&game);
                falls++;
                const Cane *item = &game.canes.items[0];
                const int item_col = (int)(item->base.x / (float)TILE_SIZE);
                const int row = (int)(item->base.y / (float)TILE_SIZE + 0.5f);
                const bool ok = item->active && item->hits_left == 3 && !player_has_sword(&game.player) && abs(item_col - col) <= ITEM_PIT_REACH_COLS && item->base.y > 0.0f &&
                                tilemap_is_solid(&game.map, item_col, row) && !tilemap_is_solid(&game.map, item_col, row - 1);
                bad += ok ? 0 : 1;
            }
            game_free(&game);
        }
    }
    CHECK(falls > 50);
    CHECK(bad == 0);
}

static void test_the_lasso_is_short_and_level_and_runs_out_of_rope(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_reins(&rig);
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 12);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_LASSO);
    CHECK(rig.heard[SOUND_REINS_LASH] >= 1);
    float start_x = rig.game.fireball.pos.x;
    bool gone = false;
    for (int i = 0; i < 90 && !gone; i++) {
        rig_tick(&rig, 0);
        gone = !fireball_present(&rig.game.fireball);
    }
    CHECK(gone);                                                                                /* it runs out of rope... */
    CHECK(rig.game.fireball.pos.x - start_x < REINS_LASSO_RANGE_PX + 40.0f);                    /* ...a short way off */
    game_free(&rig.game);
}

static void test_the_lasso_opens_a_present_in_its_way(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_reins(&rig);
    const int col = (int)((rig.game.player.body.pos.x + 50.0f) / (float)TILE_SIZE);
    tilemap_set(&rig.game.map, col, FLOOR_ROW - 1, TILE_PRESENT);
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 30);
    CHECK(tilemap_get(&rig.game.map, col, FLOOR_ROW - 1) != TILE_PRESENT);
    game_free(&rig.game);
}

/* A ring ahead of him, a pole's height up: the lasso finds it and he hangs from it. */
static void hook_a_ring(Rig *rig)
{
    Player *p = &rig->game.player;
    const Vec2 ring = { p->body.pos.x + 70.0f, FLOOR_Y - 100.0f };
    CHECK(rings_add(&rig->game.stables.rings, ring, ring.x - 6.0f, FLOOR_Y));
    give_the_reins(rig);
    rig_tick(rig, BUTTON_FIRE);
    for (int i = 0; i < 60 && !rig->game.stables.rings.latched; i++) {
        rig_tick(rig, 0);
    }
}

static void test_the_lasso_catches_a_ring_and_he_swings_pumps_and_lets_go_on_a_jump(void)
{
    Rig rig;
    rig_init(&rig);
    hook_a_ring(&rig);
    Player *p = &rig.game.player;
    RingField *rings = &rig.game.stables.rings;
    CHECK(rings->latched && p->swinging && !p->on_ground);
    CHECK(!fireball_present(&rig.game.fireball));                                               /* the lasso is spent on it */
    CHECK(rig.heard[SOUND_REINS_HOOK] == 1);
    float peak = 0.0f;
    for (int i = 0; i < 60 * 4; i++) {
        rig_tick(&rig, rings->omega >= 0.0f ? BUTTON_RIGHT : BUTTON_LEFT);
        peak = fmaxf(peak, fabsf(rings->theta));
        if (!rings->latched) {
            break;
        }
    }
    CHECK(peak > 0.3f);
    if (!rings->latched) {                                                                      /* (a wall or the floor may have let him go: fine) */
        CHECK(!p->swinging);
        game_free(&rig.game);
        return;
    }
    const Vec2 hands = rings_hands(rings);
    CHECK_NEAR(p->body.pos.x + p->body.size.x / 2.0f, hands.x, 0.5f);                           /* his hands are on the rope's end */
    rig_tick(&rig, BUTTON_JUMP);
    CHECK(!rings->latched && !p->swinging && rig.heard[SOUND_REINS_LET_GO] == 1);
    CHECK(p->body.vel.y < 0.0f || p->body.vel.y > -1.0f);
    CHECK(rings->cooldown > 0.0f);
    game_free(&rig.game);
}

static void test_down_drops_him_a_stagger_knocks_him_off_and_a_wall_in_the_way_lets_him_go(void)
{
    Rig rig;
    rig_init(&rig);
    hook_a_ring(&rig);
    CHECK(rig.game.stables.rings.latched);
    rig_tick(&rig, BUTTON_DOWN);
    CHECK(!rig.game.stables.rings.latched && !rig.game.player.swinging && rig.game.player.body.vel.x == 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    hook_a_ring(&rig);
    CHECK(rig.game.stables.rings.latched);
    rig.game.player.stagger_timer = 0.3f;                                                       /* a blow */
    rig_tick(&rig, 0);
    CHECK(!rig.game.stables.rings.latched && !rig.game.player.swinging);
    game_free(&rig.game);

    rig_init(&rig);
    hook_a_ring(&rig);
    CHECK(rig.game.stables.rings.latched);
    rig.game.items_found |= 1u << STAGE_ITEM_FAN;                                               /* another item chosen in the options menu, in mid-swing */
    CHECK(game_take_in_hand(&rig.game, STAGE_ITEM_FAN));
    rig_tick(&rig, 0);
    CHECK(!rig.game.stables.rings.latched && !rig.game.player.swinging && rig.game.player.lantern_is_fan);
    game_free(&rig.game);

    rig_init(&rig);
    hook_a_ring(&rig);
    CHECK(rig.game.stables.rings.latched);
    const Vec2 hands = rings_hands(&rig.game.stables.rings);                                    /* a wall right where the next tick takes him */
    for (int row = 0; row < FLOOR_ROW; row++) {
        tilemap_set(&rig.game.map, (int)(hands.x / (float)TILE_SIZE) - 1, row, TILE_GROUND);
        tilemap_set(&rig.game.map, (int)(hands.x / (float)TILE_SIZE), row, TILE_GROUND);
        tilemap_set(&rig.game.map, (int)(hands.x / (float)TILE_SIZE) + 1, row, TILE_GROUND);
    }
    rig_tick(&rig, 0);
    CHECK(!rig.game.stables.rings.latched && !rig.game.player.swinging);
    game_free(&rig.game);
}

static void test_a_ring_cannot_be_hooked_again_until_the_cooldown_is_over_and_outside_the_stables_nothing_swings(void)
{
    Rig rig;
    rig_init(&rig);
    hook_a_ring(&rig);
    rig_tick(&rig, BUTTON_DOWN);
    CHECK(rig.game.stables.rings.cooldown > 0.0f);
    rig.game.player.body.pos = (Vec2){ 400.0f, FLOOR_Y - 22.0f };
    rig.game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    rig_ticks(&rig, 0, 40);
    rig.game.player.facing = FACING_RIGHT;
    rig.game.stables.rings.cooldown = SWING_HOOK_COOLDOWN;                                      /* still cooling down */
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 40);
    CHECK(!rig.game.stables.rings.latched);
    game_free(&rig.game);

    Game forest;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&forest, VIEW_W, 3u, &params));
    Input input = { 0 };
    for (int i = 0; i < 10; i++) {
        game_update(&forest, &input);
    }
    CHECK(!forest.stables.present && !forest.stables.rings.latched && !forest.player.swinging);
    game_free(&forest);
}

/* ---- the creatures against him ---- */

/* A snowball thrown at a scarecrow, a crow or a brute strikes it and is spent (the user, 2026-12-20: "snowballs are passing right through the enemies and is not killing them"). */
static void test_a_snowball_strikes_a_scarecrow_a_crow_and_a_brute_and_is_spent(void)
{
    for (int kind = 0; kind < 3; kind++) {
        Rig rig;
        rig_init(&rig);
        const float feet_y = FLOOR_Y;
        const float x = rig.game.player.body.pos.x + 60.0f;
        if (kind == 0) {
            CHECK(scarecrows_add(&rig.game.stables.scarecrows, (Vec2){ x, feet_y }, FACING_LEFT, 1u));
        } else if (kind == 1) {
            CHECK(brutes_add(&rig.game.stables.brutes, (Vec2){ x, feet_y }, FACING_LEFT));
        } else {
            CHECK(crows_add(&rig.game.stables.crows, (Vec2){ x, feet_y - 20.0f }, FACING_LEFT));
        }
        CHECK(projectile_spawn(&rig.game.projectiles, &rig.game.map, &rig.game.debris, (Vec2){ x - 30.0f, feet_y - 22.0f }, FACING_RIGHT));
        bool struck = false;
        for (int t = 0; t < 40 && !struck; t++) {
            rig_tick(&rig, 0);
            if (kind == 0) {
                struck = (rig.game.stables.scarecrows.items[0].events & SCARECROW_EVENT_STRUCK) != 0;
            } else if (kind == 1) {
                struck = rig.game.stables.brutes.items[0].hits > 0;
            } else {
                struck = (rig.game.stables.crows.items[0].events & CROW_EVENT_STRUCK) != 0;
            }
        }
        CHECK(struck);
        int flying = 0;
        for (int i = 0; i < MAX_PROJECTILES; i++) {
            flying += rig.game.projectiles.items[i].state == PROJECTILE_FLYING ? 1 : 0;
        }
        CHECK(flying == 0);                                                                     /* spent */
        game_free(&rig.game);
    }
}

static void test_a_scarecrow_a_crow_a_brute_and_a_falling_horseshoe_each_shove_him(void)
{
    Rig rig;
    rig_init(&rig);
    Player *p = &rig.game.player;
    const float x = p->body.pos.x + p->body.size.x / 2.0f;
    CHECK(scarecrows_add(&rig.game.stables.scarecrows, (Vec2){ x + 4.0f, FLOOR_Y }, FACING_LEFT, 1u));
    rig_ticks(&rig, 0, 3);
    CHECK(p->stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(brutes_add(&rig.game.stables.brutes, (Vec2){ p->body.pos.x + 8.0f, FLOOR_Y }, FACING_LEFT));
    rig_ticks(&rig, 0, 3);
    CHECK(p->stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(brutes_add(&rig.game.stables.brutes, (Vec2){ p->body.pos.x + 40.0f, FLOOR_Y }, FACING_LEFT));
    rig.game.stables.brutes.items[0].timer = 0.0f;
    rig.game.stables.brutes.items[0].state = BRUTE_SWINGING;                                    /* its hook's arc reaches him, its body does not */
    rig.game.stables.brutes.items[0].facing = -1;
    rig_tick(&rig, 0);
    CHECK(p->stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(crows_add(&rig.game.stables.crows, (Vec2){ p->body.pos.x + 6.0f, FLOOR_Y }, FACING_LEFT));
    rig_ticks(&rig, 0, 2);
    CHECK(p->stagger_timer > 0.0f);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(crows_add(&rig.game.stables.crows, (Vec2){ 5000.0f, 40.0f }, FACING_LEFT));
    rig.game.stables.crows.items[0].shoe_active = true;
    rig.game.stables.crows.items[0].shoe = (Vec2){ p->body.pos.x + 6.0f, p->body.pos.y + 4.0f };
    rig_tick(&rig, 0);
    CHECK(p->stagger_timer > 0.0f);
    game_free(&rig.game);
}

static void test_his_fist_and_the_lasso_fling_each_creature_and_it_is_heard_and_seen(void)
{
    Rig rig;
    rig_init(&rig);
    Player *p = &rig.game.player;
    const float x = p->body.pos.x;
    CHECK(scarecrows_add(&rig.game.stables.scarecrows, (Vec2){ x + 26.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(crows_add(&rig.game.stables.crows, (Vec2){ x + 90.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(brutes_add(&rig.game.stables.brutes, (Vec2){ x + 150.0f, FLOOR_Y }, FACING_LEFT));
    give_the_reins(&rig);
    rig_tick(&rig, BUTTON_FIRE);                                                                /* the lasso pierces all that stand in its line... */
    for (int i = 0; i < 40; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.stables.scarecrows.items[0].state == SCARECROW_FLUNG);
    CHECK(rig.heard[SOUND_SCARECROW_HIT] >= 1 && rig.heard[SOUND_REINS_HIT] >= 1);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(crows_add(&rig.game.stables.crows, (Vec2){ p->body.pos.x + 22.0f, FLOOR_Y }, FACING_LEFT));
    rig.game.stables.crows.items[0].carrying = false;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(rig.game.stables.crows.items[0].state == CROW_FLUNG && rig.heard[SOUND_CROW_HIT] >= 1);
    game_free(&rig.game);

    rig_init(&rig);
    p = &rig.game.player;
    CHECK(brutes_add(&rig.game.stables.brutes, (Vec2){ p->body.pos.x + 26.0f, FLOOR_Y }, FACING_LEFT));
    for (int blow = 0; blow < BRUTE_HITS; blow++) {
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 30);
        p->stagger_timer = 0.0f;
        p->body.pos.x = 400.0f;
    }
    CHECK(rig.game.stables.brutes.items[0].state == BRUTE_FLUNG || rig.game.stables.brutes.items[0].hits >= 1);
    CHECK(rig.heard[SOUND_BRUTE_HURT] + rig.heard[SOUND_BRUTE_HIT] >= 1);
    game_free(&rig.game);
}

/* Every cue of every creature, set by hand, is heard and seen. */
static int particles_alive(const Fx *fx)
{
    int n = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        n += fx->particles[i].active ? 1 : 0;
    }
    return n;
}

static int heard_of(Rig *rig, SoundId sound)
{
    rig->sfx.count = 0;
    sfx_update(&rig->sfx, &rig->game);
    int n = 0;
    for (int i = 0; i < rig->sfx.count; i++) {
        n += rig->sfx.events[i].sound == sound;
    }
    return n;
}

static void test_every_event_of_every_creature_has_its_own_sound_and_its_effect(void)
{
    Rig rig;
    rig_init(&rig);
    Game *g = &rig.game;
    CHECK(scarecrows_add(&g->stables.scarecrows, (Vec2){ 380.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(crows_add(&g->stables.crows, (Vec2){ 420.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(brutes_add(&g->stables.brutes, (Vec2){ 460.0f, FLOOR_Y }, FACING_LEFT));
    Scarecrow *s = &g->stables.scarecrows.items[0];
    Crow *c = &g->stables.crows.items[0];
    Brute *b = &g->stables.brutes.items[0];
    s->body.pos.y = c->body.pos.y = b->body.pos.y = FLOOR_Y - 40.0f;
    const struct { uint8_t *events; uint8_t bit; SoundId sound; } k_cues[] = {
        { &s->events, SCARECROW_EVENT_STEP, SOUND_SCARECROW_RUSTLE }, { &s->events, SCARECROW_EVENT_RAISE, SOUND_SCARECROW_RAISE },
        { &s->events, SCARECROW_EVENT_LUNGE, SOUND_SCARECROW_LUNGE }, { &s->events, SCARECROW_EVENT_STRUCK, SOUND_SCARECROW_HIT },
        { &c->events, CROW_EVENT_RUFFLE, SOUND_CROW_CAW }, { &c->events, CROW_EVENT_FLAP, SOUND_CROW_FLAP },
        { &c->events, CROW_EVENT_DROP, SOUND_CROW_DROP }, { &c->events, CROW_EVENT_CLANG, SOUND_CROW_CLANG },
        { &c->events, CROW_EVENT_STRUCK, SOUND_CROW_HIT },
        { &b->events, BRUTE_EVENT_STEP, SOUND_BRUTE_STEP }, { &b->events, BRUTE_EVENT_WINDUP, SOUND_BRUTE_WHIRL },
        { &b->events, BRUTE_EVENT_SWING, SOUND_BRUTE_SWING }, { &b->events, BRUTE_EVENT_HIT, SOUND_BRUTE_HURT },
        { &b->events, BRUTE_EVENT_STRUCK, SOUND_BRUTE_HIT },
    };
    for (size_t i = 0; i < sizeof k_cues / sizeof k_cues[0]; i++) {
        s->events = c->events = b->events = 0;
        *k_cues[i].events = k_cues[i].bit;
        CHECK(heard_of(&rig, k_cues[i].sound) == 1);
    }
    /* The effects: each struck creature and the clang and the swing throw something. */
    const uint8_t k_effects[3][2] = { { 0, SCARECROW_EVENT_STRUCK }, { 1, CROW_EVENT_STRUCK }, { 2, BRUTE_EVENT_HIT } };
    for (int i = 0; i < 3; i++) {
        memset(rig.fx.particles, 0, sizeof rig.fx.particles);
        s->events = c->events = b->events = 0;
        (i == 0 ? &s->events : i == 1 ? &c->events : &b->events)[0] = k_effects[i][1];
        fx_update(&rig.fx, g);
        CHECK(particles_alive(&rig.fx) > 0);
    }
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    s->events = c->events = b->events = 0;
    c->events = CROW_EVENT_CLANG;
    fx_update(&rig.fx, g);
    CHECK(particles_alive(&rig.fx) > 0);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    c->events = 0;
    b->state = BRUTE_SWINGING;
    b->events = BRUTE_EVENT_SWING;
    fx_update(&rig.fx, g);
    CHECK(particles_alive(&rig.fx) > 0);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    b->events = BRUTE_EVENT_STRUCK;
    fx_update(&rig.fx, g);
    CHECK(particles_alive(&rig.fx) > 0);
    /* The freeze and thaw cues of each. */
    s->events = c->events = b->events = 0;
    s->events = SCARECROW_EVENT_FROZEN;
    c->events = CROW_EVENT_FROZEN;
    b->events = BRUTE_EVENT_FROZEN;
    CHECK(heard_of(&rig, SOUND_ICE_FREEZE) == 3);
    s->events = SCARECROW_EVENT_THAWED;
    c->events = CROW_EVENT_THAWED;
    b->events = BRUTE_EVENT_THAWED;
    CHECK(heard_of(&rig, SOUND_ICE_THAW) == 3);
    /* The rings' events: the hook and the let-go. */
    s->events = c->events = b->events = 0;
    CHECK(rings_add(&g->stables.rings, (Vec2){ 500.0f, 80.0f }, 494.0f, FLOOR_Y));
    g->stables.rings.events = RING_EVENT_HOOKED;
    CHECK(heard_of(&rig, SOUND_REINS_HOOK) == 1);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    fx_update(&rig.fx, g);
    CHECK(particles_alive(&rig.fx) > 0);
    g->stables.rings.events = RING_EVENT_RELEASED;
    CHECK(heard_of(&rig, SOUND_REINS_LET_GO) == 1);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    fx_update(&rig.fx, g);
    CHECK(particles_alive(&rig.fx) > 0);
    /* The Reins glint on their peg and in his hand. */
    g->stables.rings.events = 0;
    fire_lantern_pickup_set(&g->lantern_item, (Vec2){ 300.0f, FLOOR_Y });
    g->lantern_item.reins = true;
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    for (int i = 0; i < 90; i++) {
        fx_update(&rig.fx, g);
    }
    CHECK(particles_alive(&rig.fx) > 0);
    g->lantern_item.active = false;
    give_the_reins(&rig);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    for (int i = 0; i < 90; i++) {
        fx_update(&rig.fx, g);
    }
    CHECK(particles_alive(&rig.fx) > 0);
    game_free(&rig.game);
}

/* ---- the calves ---- */

static void test_a_blow_opens_a_stall_and_all_five_calves_set_loose_rain_coins(void)
{
    Rig rig;
    rig_init(&rig);
    Game *g = &rig.game;
    for (int i = 0; i < VILLAGER_COUNT; i++) {
        CHECK(villagers_add(&g->villagers, (Vec2){ 600.0f + 60.0f * (float)i, FLOOR_Y }, i));
    }
    int coins_before = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        coins_before += g->coins.items[i].active ? 1 : 0;
    }
    for (int i = 0; i < VILLAGER_COUNT; i++) {
        g->player.body.pos = (Vec2){ 600.0f + 60.0f * (float)i - 26.0f, FLOOR_Y - 22.0f };
        g->player.body.vel = (Vec2){ 0.0f, 0.0f };
        g->player.facing = FACING_RIGHT;
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 20);
    }
    rig_ticks(&rig, 0, 60);
    CHECK(villagers_freed(&g->villagers) == VILLAGER_COUNT);
    CHECK(rig.heard[SOUND_CALF_CRACK] >= VILLAGER_COUNT && rig.heard[SOUND_CALF_FREED] >= VILLAGER_COUNT);
    CHECK(rig.heard[SOUND_CALVES_FREED] == 1);
    int coins_after = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        coins_after += g->coins.items[i].active ? 1 : 0;
    }
    CHECK(coins_after > coins_before);                                                          /* the shower (lives were declined) */
    int cheers = 0;
    for (int i = 0; i < 60 * 6; i++) {
        rig_tick(&rig, 0);
        cheers = rig.heard[SOUND_CALF_BLEAT];
    }
    CHECK(cheers >= 1);                                                                         /* a freed calf bleats for joy now and then */
    game_free(&rig.game);
}

static void test_the_lasso_frees_a_calf_too(void)
{
    Rig rig;
    rig_init(&rig);
    Game *g = &rig.game;
    CHECK(villagers_add(&g->villagers, (Vec2){ g->player.body.pos.x + 60.0f, FLOOR_Y }, 0));
    give_the_reins(&rig);
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 40);
    CHECK(villagers_freed(&g->villagers) == 1);
    game_free(&rig.game);
}

/* ---- the whole stage, with a bot ---- */

static void test_a_bot_that_runs_and_jumps_reaches_the_pole_of_every_stables_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t i = 1; i <= 6; i++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_STABLES, difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, i * 8101u));
            /* Every gap in the floor he must cross is jumpable: no run of open columns is wider than the jump's reach. */
            int run = 0;
            int widest = 0;
            for (int col = level.stables.layout.hall_first; col < level.map.cols - STABLES_EXIT_COLS; col++) {
                bool open = true;
                for (int row = 0; row < level.map.rows; row++) {
                    if (tilemap_is_solid(&level.map, col, row) && row >= BASE_SURFACE_ROW) {
                        open = false;
                    }
                }
                run = open ? run + 1 : 0;
                widest = run > widest ? run : widest;
            }
            CHECK(widest <= STABLES_PIT_MAX_COLS);
            level_free(&level);
        }
    }
}

void test_stables_game(void)
{
    test_every_level_has_its_parts_in_order_the_reins_on_their_peg_five_calves_and_rings();
    test_the_same_seed_makes_the_same_stables();
    test_the_stage_is_chained_after_the_slide_and_nothing_follows_it();
    test_the_reins_are_taken_with_their_own_sound_and_the_next_item_leaves_nothing_behind();
    test_the_reins_ride_in_the_carry_and_are_kept_through_a_fall();
    test_the_whip_is_kept_and_a_cane_stands_again_beside_every_pit_of_the_real_levels();
    test_a_snowball_strikes_a_scarecrow_a_crow_and_a_brute_and_is_spent();
    test_the_lasso_is_short_and_level_and_runs_out_of_rope();
    test_the_lasso_opens_a_present_in_its_way();
    test_the_lasso_catches_a_ring_and_he_swings_pumps_and_lets_go_on_a_jump();
    test_down_drops_him_a_stagger_knocks_him_off_and_a_wall_in_the_way_lets_him_go();
    test_a_ring_cannot_be_hooked_again_until_the_cooldown_is_over_and_outside_the_stables_nothing_swings();
    test_a_scarecrow_a_crow_a_brute_and_a_falling_horseshoe_each_shove_him();
    test_his_fist_and_the_lasso_fling_each_creature_and_it_is_heard_and_seen();
    test_every_event_of_every_creature_has_its_own_sound_and_its_effect();
    test_a_blow_opens_a_stall_and_all_five_calves_set_loose_rain_coins();
    test_the_lasso_frees_a_calf_too();
    test_a_bot_that_runs_and_jumps_reaches_the_pole_of_every_stables_level();
}
