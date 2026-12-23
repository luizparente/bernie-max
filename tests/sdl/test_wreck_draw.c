/*
 * test_wreck_draw.c - The Icebound Wreck painted: the border tests (no state of a Barnacle Scuttler, Spectral Parrot or Frozen Cannoneer puts ink on the edge of the box it is painted in:
 * nothing is cut off), every prop and every state of the deckhands, the Ghost Bow, the mine's exit, the cargo and the hold drawn, the tiles read as a ship, and a whole scene of the stage painted with all
 * of it in view.
 */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/cannoneer.h"
#include "npc/parrot.h"
#include "npc/scuttler.h"
#include "render/draw_barrels.h"
#include "render/draw_cannoneers.h"
#include "render/draw_deckhands.h"
#include "render/draw_fireball.h"
#include "presentation/fx.h"
#include "render/draw_bow.h"
#include "render/draw_parrots.h"
#include "render/draw_scuttlers.h"
#include "render/draw_wreck_hold.h"
#include "render/draw_icicles.h"
#include "render/draw_wreck_mine_exit.h"
#include "player/player_lantern.h"
#include "render/draw_wreck_movers.h"
#include "render/draw_wreck_props.h"
#include "render/draw_sledge.h"
#include "render/draw_wreck_slide_way.h"
#include "world/game_sledge_off.h"
#include "render/render.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "render/wreck_tiles.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/level_builder.h"
#include "world/stage.h"

#define BIG_W 480
#define BIG_H 224
#define BACKGROUND 0x0e1636u

typedef struct Big {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    Game game;
    bool open;
} Big;

static bool big_open(Big *b)
{
    memset(b, 0, sizeof *b);
    b->surface = SDL_CreateRGBSurfaceWithFormat(0, BIG_W, BIG_H, 32, SDL_PIXELFORMAT_ARGB8888);
    b->renderer = b->surface != NULL ? SDL_CreateSoftwareRenderer(b->surface) : NULL;
    if (b->renderer == NULL || !sprites_create(&b->sheet, b->renderer, BIG_W)) {
        return false;
    }
    const StageList stages = stage_list();
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "icebound-wreck")), 7u)) {
        sprites_destroy(&b->sheet);
        return false;
    }
    b->open = true;
    return true;
}

static void big_close(Big *b)
{
    if (b->open) {
        game_free(&b->game);
        sprites_destroy(&b->sheet);
    }
    SDL_DestroyRenderer(b->renderer);
    SDL_FreeSurface(b->surface);
}

static void big_clear(Big *b)
{
    SDL_SetRenderDrawColor(b->renderer, 14, 22, 54, 255);
    SDL_RenderClear(b->renderer);
}

static int big_ink(const Big *b)
{
    int n = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        n += (((const Uint32 *)b->surface->pixels)[i] & 0xffffffu) != BACKGROUND ? 1 : 0;
    }
    return n;
}

/* The ink outside the rectangle x0..x1, y0..y1 (inclusive). */
static int big_ink_outside(const Big *b, int x0, int y0, int x1, int y1)
{
    int n = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            const bool inside = x >= x0 && x <= x1 && y >= y0 && y <= y1;
            n += !inside && (((const Uint32 *)b->surface->pixels)[y * BIG_W + x] & 0xffffffu) != BACKGROUND ? 1 : 0;
        }
    }
    return n;
}

static void test_no_creature_of_the_wreck_in_any_state_is_cut_off(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 12; step++) {
                const float f = (float)step / 11.0f;
                for (int state = SCUTTLER_SCUTTLING; state <= SCUTTLER_FLUNG; state++) {
                    Scuttler s = { .active = true, .state = (ScuttlerState)state, .facing = facing, .variant = step % 2, .walk_distance = f * 30.0f,
                                   .timer = f * SCUTTLER_TUCK_TIME, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_scuttler_at(b.renderer, &s, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = SCUTTLER_BURIED; state <= SCUTTLER_RISING; state++) {       /* buried (nothing), heaving (a mound), climbing out of the floor */
                    Scuttler s = { .active = true, .state = (ScuttlerState)state, .facing = facing, .variant = step % 2, .walk_distance = f * 30.0f,
                                   .timer = state == SCUTTLER_RISING ? SCUTTLER_RISE_TIME * (0.3f + 0.7f * f) : SCUTTLER_TREMBLE_TIME * f };
                    big_clear(&b);
                    draw_scuttler_at(b.renderer, &s, BIG_W / 2, 150);
                    if (state == SCUTTLER_BURIED) {
                        CHECK(big_ink(&b) == 0);
                    } else {
                        CHECK(!shape_touched_edge());
                        CHECK(big_ink(&b) > 6);
                        CHECK(big_ink_outside(&b, BIG_W / 2 - SCUTTLER_RADIUS, 150 - SCUTTLER_RADIUS * 2, BIG_W / 2 + SCUTTLER_RADIUS, 150) == 0);       /* never below its floor */
                    }
                }
                for (int state = PARROT_PERCHED; state <= PARROT_FLUNG; state++) {
                    Parrot p = { .active = true, .state = (ParrotState)state, .facing = facing, .timer = f * 0.8f, .clock = f * 3.0f, .beats = step,
                                 .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_parrot_at(b.renderer, &p, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = CANNONEER_IDLE; state <= CANNONEER_FLUNG; state++) {
                    Cannoneer c = { .active = true, .state = (CannoneerState)state, .facing = facing, .hits_left = 1 + step % 2, .timer = f * CANNONEER_FUSE_TIME,
                                    .recoil = f * CANNONEER_RECOIL_TIME * 1.5f, .clock = f * 3.0f, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_cannoneer_at(b.renderer, &c, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
            }
        }
    }
    big_close(&b);
}

static void test_every_prop_the_deckhands_and_the_cargo_leave_ink(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int variant = 0; variant < 2; variant++) {
        for (int k = 0; k < WPROP_KIND_COUNT; k++) {
            WreckProp prop = { .active = true, .kind = (WreckPropKind)k, .variant = variant, .ring = 0.2f, .x = 100.0f, .y = 150.0f };
            big_clear(&b);
            draw_wreck_prop_at(b.renderer, &b.sheet, &prop, BIG_W / 2, 150, 1.0f);
            CHECK(big_ink(&b) > 8);
        }
    }
    const VillagerState states[] = { VILLAGER_ICED, VILLAGER_CRACKING, VILLAGER_FREE };
    for (int s = 0; s < 3; s++) {
        for (int v = 0; v < 4; v++) {
            Villager hand = { .active = true, .state = states[s], .variant = v, .timer = 0.3f * (float)s };
            big_clear(&b);
            draw_deckhand_at(b.renderer, &hand, BIG_W / 2, 150, 0.1f * (float)(v + s));
            CHECK(big_ink(&b) > 30);
        }
    }
    /* Nothing of a deckhand lies outside his box (DECKHAND_REACH_X either side, DECKHAND_REACH_UP above his feet): every state x colouring x phase of the hop, the sway and the wave. */
    for (int s = 0; s < 3; s++) {
        for (int v = 0; v < 4; v++) {
            for (int phase = 0; phase < 8; phase++) {
                Villager hand = { .active = true, .state = states[s], .variant = v, .timer = 0.15f * (float)phase };
                big_clear(&b);
                draw_deckhand_at(b.renderer, &hand, BIG_W / 2, 150, 0.17f * (float)phase);
                CHECK(big_ink_outside(&b, BIG_W / 2 - DECKHAND_REACH_X, 150 - DECKHAND_REACH_UP, BIG_W / 2 + DECKHAND_REACH_X, 150) == 0);
            }
        }
    }
    for (int kind = 0; kind < 3; kind++) {                                       /* the cargo: a cask, a ball, a crate; rolling and smashed */
        for (int state = 0; state < 2; state++) {
            Game *game = &b.game;
            memset(game->wreck.barrels.items, 0, sizeof game->wreck.barrels.items);
            game->wreck.barrels.items[0] = (Barrel){ .active = true, .state = state == 0 ? BARREL_ROLLING : BARREL_POPPING, .kind = (BarrelKind)kind, .spin = 1.0f, .timer = 0.1f,
                .body = { .pos = { 200.0f, 140.0f }, .size = { BARREL_SIZE_PX, BARREL_SIZE_PX } } };
            big_clear(&b);
            draw_barrels(b.renderer, &b.sheet, game, 0, BIG_W, 0.5f);
            CHECK(big_ink(&b) > 6);
        }
    }
    Cannonball ball = { .active = true };
    big_clear(&b);
    draw_cannonball_at(b.renderer, &ball, 100, 100);
    CHECK(big_ink(&b) > 10);
    ball.splash = 0.1f;
    big_clear(&b);
    draw_cannonball_at(b.renderer, &ball, 100, 100);
    CHECK(big_ink(&b) > 4);
    ball.splash = 0.3f;
    draw_cannonball_at(b.renderer, &ball, 100, 100);
    big_close(&b);
}

static void test_the_bow_is_drawn_held_flying_stuck_and_as_the_pickup(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    game->player.has_lantern = true;
    game->player.lantern_is_bow = true;
    for (int facing = -1; facing <= 1; facing += 2) {
        game->player.facing = (Facing)facing;
        big_clear(&b);
        draw_held_bow(b.renderer, &b.sheet, &game->player, 0, 0.0f);
        CHECK(big_ink(&b) > 20);
    }
    game->player.lantern_is_bow = false;
    big_clear(&b);
    draw_held_bow(b.renderer, &b.sheet, &game->player, 0, 0.0f);                /* it is not the bow he holds: nothing */
    CHECK(big_ink(&b) == 0);
    Fx fx;
    fx_init(&fx, BIG_W, 1u);
    for (int dir = -1; dir <= 1; dir += 2) {                                    /* the arrow in flight, with its trail, and stuck in a wall fading */
        Fireball *arrow = &game->fireball;
        fireball_clear(arrow);
        CHECK(fireball_launch_kind(arrow, (Vec2){ 200.0f, 100.0f }, dir, FIREBALL_ARROW));
        arrow->fresh = false;
        for (int i = 0; i < 8; i++) {
            fx_update(&fx, game);
        }
        big_clear(&b);
        draw_fireball(b.renderer, &b.sheet, game, &fx, 0, 0.5f);
        CHECK(big_ink(&b) > 15);
        arrow->state = FIREBALL_FLARE;
        arrow->age = FIREBALL_BURST_TIME * 0.5f;
        big_clear(&b);
        draw_fireball(b.renderer, &b.sheet, game, &fx, 0, 0.5f);
        CHECK(big_ink(&b) > 15);
    }
    fireball_clear(&game->fireball);
    FireLanternPickup item = { .active = true, .bow = true, .base = { 200.0f, 150.0f } };
    big_clear(&b);
    draw_bow_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);
    CHECK(big_ink(&b) > 200);                                                   /* a pillar of light, a glow, the bow, an arrow over it, stars */
    item.base.x = 9000.0f;
    big_clear(&b);
    draw_bow_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);                 /* off the screen: nothing */
    CHECK(big_ink(&b) == 0);
    item.base.x = 200.0f;
    item.bow = false;
    big_clear(&b);
    draw_bow_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);                 /* some other item stands there: not this painter's */
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

static void test_the_mine_exit_stands_at_the_far_left_and_is_not_cut_off(void)
{
    Big b;
    CHECK(big_open(&b));
    int floor_y = (SCREEN_H / TILE_SIZE - 2) * TILE_SIZE;
    for (int row = 0; row < b.game.map.rows; row++) {
        if (tilemap_is_solid(&b.game.map, 1, row)) {
            floor_y = row * TILE_SIZE;
            break;
        }
    }
    for (int step = 0; step < 6; step++) {                                      /* the lantern swings: every phase stays in the box */
        big_clear(&b);
        draw_wreck_mine_exit(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.7f * (float)step);
        CHECK(big_ink(&b) > 800);
        CHECK(big_ink_outside(&b, 0, floor_y - 80, MINE_EXIT_REACH_X, floor_y) == 0);
    }
    big_clear(&b);
    draw_wreck_mine_exit(b.renderer, &b.sheet, &b.game, -400, BIG_W, 0.0f);     /* he has walked far on: nothing */
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

/* The user, 2026-12-19: the wreck ends with the sledge. Standing past the pole: the post, the drift, the grooves and the parked sledge, in their boxes at every moment, gone when out of sight;
 * once the stage is won the sledge is where game_sledge_off.h has it, with the two of them on it when they have hopped on. */
static void test_the_sledge_stands_past_the_pole_and_they_ride_off_on_it(void)
{
    Big b;
    CHECK(big_open(&b));
    Fx fx;
    fx_init(&fx, BIG_W, 1u);
    const int pole = BIG_W / 2;
    const int origin = pole - (int)game_goal_x(&b.game);
    const int floor_y = b.game.goal_row * TILE_SIZE;
    for (int step = 0; step < 6; step++) {                                      /* the rag waves: every phase stays in the post's box (+ the sledge's own) */
        big_clear(&b);
        draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin, BIG_W, 0.4f * (float)step);
        const int parked = pole + (int)SLEDGE_OFF_PARKED_PX;                     /* each part is there, asked for by itself */
        CHECK(big_ink(&b) - big_ink_outside(&b, pole + SLIDE_WAY_LEFT_DX, floor_y - SLIDE_WAY_HEIGHT, pole + 38, floor_y - 12) > 450);      /* the post and its board */
        CHECK(big_ink(&b) - big_ink_outside(&b, parked - 18, floor_y - 14, parked + 18, floor_y + 2) > 200);                               /* the sledge */
        const int right = pole + (SLIDE_WAY_LEFT_DX + SLIDE_WAY_WIDTH > (int)SLEDGE_OFF_PARKED_PX + SLEDGE_PICTURE_RADIUS ? SLIDE_WAY_LEFT_DX + SLIDE_WAY_WIDTH : (int)SLEDGE_OFF_PARKED_PX + SLEDGE_PICTURE_RADIUS);
        CHECK(big_ink_outside(&b, pole, floor_y - SLIDE_WAY_HEIGHT, right - 1, floor_y + 2) == 0);      /* the post, the drift, the grooves and the sledge: nothing else */
    }
    big_clear(&b);
    draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin + 5000, BIG_W, 0.0f);   /* off to one side... */
    CHECK(big_ink(&b) == 0);
    draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin - 5000, BIG_W, 0.0f);   /* ...and the other */
    CHECK(big_ink(&b) == 0);

    /* The ride: empty while they hop on, then with both on it (more ink: Bernie and Claire), then further right and gone off the screen. */
    b.game.claire.present = true;
    b.game.clear_ticks = 1;
    big_clear(&b);
    draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin, BIG_W, 0.0f);
    const int empty = big_ink(&b);
    b.game.clear_ticks = (int)(SLEDGE_OFF_BOARD_SECONDS * (float)TICKS_PER_SECOND) + 4;
    CHECK(game_sledge_off_aboard(&b.game));
    big_clear(&b);
    draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin, BIG_W, 0.0f);
    CHECK(big_ink(&b) > empty + 150);
    b.game.clear_ticks = (int)(SLEDGE_OFF_SECONDS * (float)TICKS_PER_SECOND);
    big_clear(&b);
    draw_wreck_slide_way(b.renderer, &b.sheet, &b.game, &fx, origin, BIG_W, 0.0f);
    CHECK(big_ink_outside(&b, pole + SLIDE_WAY_LEFT_DX, floor_y - SLIDE_WAY_HEIGHT, pole + SLIDE_WAY_LEFT_DX + SLIDE_WAY_WIDTH - 1, floor_y) == 0);   /* nothing of the sledge is left in view */
    CHECK(game_sledge_off_pos(&b.game).x + (float)origin > (float)(BIG_W + SLEDGE_PICTURE_RADIUS));
    big_close(&b);
}

static void test_a_barrel_about_to_roll_paints_nothing_at_the_screen_edge(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    memset(game->wreck.barrels.items, 0, sizeof game->wreck.barrels.items);
    game->wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_WARNING, .kind = BARREL_CASK, .timer = 0.5f * BARREL_WARN_TIME };
    CHECK(barrels_warning(&game->wreck.barrels) > 0.0f);
    big_clear(&b);
    draw_barrels(b.renderer, &b.sheet, game, 0, BIG_W, 0.3f);                    /* the user took a dark patch there for a glitch: it is heard, not painted */
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

static void test_the_hoists_the_booms_and_the_icicles_are_painted_where_he_stands_on_them(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    movers_clear(&game->workshop.movers);
    CHECK(movers_add(&game->workshop.movers, MOVER_LIFT, (Vec2){ 100.0f, 150.0f }, (Vec2){ 100.0f, 90.0f }, (float)(MOVER_LIFT_COLS * TILE_SIZE), 0.0f));
    big_clear(&b);
    draw_wreck_movers(b.renderer, &b.sheet, game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b) > 400);                                                    /* a crate and its two ropes up to the top of the screen */
    const Mover *lift = &game->workshop.movers.items[0];
    CHECK(big_ink_outside(&b, (int)lift->pos.x - 2, 0, (int)(lift->pos.x + lift->width) + 1, (int)(lift->pos.y) + (int)MOVER_THICK + WRECK_MOVER_BODY_PX) == 0);
    CHECK(big_ink_outside(&b, 0, (int)lift->pos.y, BIG_W, (int)(lift->pos.y) + (int)MOVER_THICK + WRECK_MOVER_BODY_PX) > 0);   /* (the ropes go up) */
    /* What he stands on is where it is painted: the top row of the planks is the lift's top. */
    const SDL_Surface *surf = b.surface;
    CHECK((((const Uint32 *)surf->pixels)[((int)lift->pos.y) * BIG_W + (int)lift->pos.x + 10] & 0xffffffu) != BACKGROUND);
    CHECK((((const Uint32 *)surf->pixels)[((int)lift->pos.y - 1) * BIG_W + (int)lift->pos.x + 10] & 0xffffffu) == BACKGROUND);
    movers_clear(&game->workshop.movers);
    CHECK(movers_add(&game->workshop.movers, MOVER_CATWALK, (Vec2){ 60.0f, 150.0f }, (Vec2){ 200.0f, 150.0f }, (float)(MOVER_CATWALK_COLS * TILE_SIZE), 0.0f));
    CHECK(movers_add(&game->workshop.movers, MOVER_CATWALK, (Vec2){ 9000.0f, 150.0f }, (Vec2){ 9100.0f, 150.0f }, (float)(MOVER_CATWALK_COLS * TILE_SIZE), 0.0f));    /* far off: nothing */
    for (int step = 0; step < 3; step++) {                                       /* along its travel: always painted, always over its own line */
        movers_update(&game->workshop.movers);
        big_clear(&b);
        draw_wreck_movers(b.renderer, &b.sheet, game, 0, BIG_W, 0.0f);
        CHECK(big_ink(&b) > 250);
    }
    for (int i = 0; i < 400; i++) {
        movers_update(&game->workshop.movers);
    }
    big_clear(&b);
    draw_wreck_movers(b.renderer, &b.sheet, game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b) > 250);
    game->wreck.present = false;
    big_clear(&b);
    draw_wreck_movers(b.renderer, &b.sheet, game, 0, BIG_W, 0.0f);              /* not on another stage: the workshop paints its own */
    CHECK(big_ink(&b) == 0);
    game->wreck.present = true;
    icicles_clear(&game->wreck.icicles);
    CHECK(icicles_add(&game->wreck.icicles, 240.0f, 100.0f, true, 1));
    CHECK(icicles_add(&game->wreck.icicles, 9000.0f, 100.0f, false, 0));
    big_clear(&b);
    draw_icicle_field(b.renderer, &game->wreck.icicles, 0, BIG_W);
    CHECK(big_ink(&b) > 40);
    game->wreck.icicles.items[0].state = ICICLE_SHAKING;
    game->wreck.icicles.items[0].timer = 0.1f;
    big_clear(&b);
    draw_icicle_field(b.renderer, &game->wreck.icicles, 0, BIG_W);
    CHECK(big_ink(&b) > 40);
    game->wreck.icicles.items[0].state = ICICLE_SHATTERED;
    big_clear(&b);
    draw_icicle_field(b.renderer, &game->wreck.icicles, 0, BIG_W);              /* shattered: gone */
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

static void test_the_held_bow_sits_a_pixel_nearer_his_body_than_his_hand(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    game->player.has_lantern = true;
    game->player.lantern_is_bow = true;
    for (int facing = -1; facing <= 1; facing += 2) {
        game->player.facing = (Facing)facing;
        big_clear(&b);
        draw_held_bow(b.renderer, &b.sheet, &game->player, 0, 0.0f);
        const Vec2 hand = player_lantern_hand(&game->player);
        int edge = facing > 0 ? BIG_W : -1;                                      /* the ink's edge that faces him: its left when he faces right */
        for (int y = 0; y < BIG_H; y++) {
            for (int x = 0; x < BIG_W; x++) {
                if ((((const Uint32 *)b.surface->pixels)[y * BIG_W + x] & 0xffffffu) == 0x0c1218u) {                      /* the bow's own outline (the glow is not it) */
                    edge = facing > 0 ? (x < edge ? x : edge) : (x > edge ? x : edge);
                }
            }
        }
        CHECK(edge == (int)lroundf(hand.x) - (facing > 0 ? 1 : 0));                 /* each a pixel nearer his torso than it was (right: 64 -> 63, left: 47 -> 48) */
    }
    big_close(&b);
}

static void test_the_tiles_read_as_a_ship_and_the_bay(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 12, 14));
    for (int col = 0; col < 12; col++) {
        tilemap_set(&map, col, 12, TILE_ICE);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    for (int col = 6; col < 12; col++) {                                         /* a deck two rows over the bay's ice: a ship column */
        tilemap_set(&map, col, 10, TILE_ICE);
        tilemap_set(&map, col, 11, TILE_GROUND);
    }
    tilemap_set(&map, 2, 12, TILE_THIN_ICE);
    tilemap_set(&map, 3, 11, TILE_BRICK);
    tilemap_set(&map, 3, 10, TILE_BRICK);
    tilemap_set(&map, 4, 11, TILE_PRESENT);
    tilemap_set(&map, 7, 7, TILE_SHELF);
    tilemap_set(&map, 8, 7, TILE_SHELF);
    tilemap_set(&map, 9, 7, TILE_SHELF);
    tilemap_set(&map, 1, 12, TILE_EMPTY);
    tilemap_set(&map, 1, 13, TILE_EMPTY);
    tilemap_set(&map, 1, 8, TILE_SHELF);                                         /* a plank over the black water: a floating barrel */
    tilemap_set(&map, 10, 8, TILE_LADDER);
    tilemap_set(&map, 10, 9, TILE_LADDER);
    CHECK(!wreck_column_is_ship(&map, 2) && wreck_column_is_ship(&map, 8) && !wreck_column_is_ship(&map, 100));
    CHECK(wreck_tile_sprite(&map, 8, 10) >= SPRITE_WRECK_DECK_0 && wreck_tile_sprite(&map, 8, 10) < SPRITE_WRECK_HULL_0);
    CHECK(wreck_tile_sprite(&map, 8, 11) >= SPRITE_WRECK_HULL_0 && wreck_tile_sprite(&map, 8, 11) < SPRITE_WRECK_CRATE_0);
    CHECK(wreck_tile_sprite(&map, 5, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 5, 13) >= SPRITE_LAKE_DEEP_0);          /* the bay: the lake's ice */
    CHECK(wreck_tile_sprite(&map, 2, 12) >= SPRITE_LAKE_ICE_0);
    CHECK(wreck_tile_sprite(&map, 3, 11) >= SPRITE_WRECK_CRATE_0 && wreck_tile_sprite(&map, 4, 11) >= SPRITE_WRECK_CHEST_0);
    CHECK(wreck_tile_sprite(&map, 7, 7) == SPRITE_WRECK_YARD_0 && wreck_tile_sprite(&map, 8, 7) == SPRITE_WRECK_YARD_0 + 1 && wreck_tile_sprite(&map, 9, 7) == SPRITE_WRECK_YARD_0 + 2);
    CHECK(wreck_tile_sprite(&map, 1, 8) == SPRITE_WRECK_BARREL_0);
    CHECK(wreck_tile_sprite(&map, 10, 8) == SPRITE_WRECK_NET_0 + 2 && wreck_tile_sprite(&map, 10, 9) >= SPRITE_WRECK_NET_0);
    CHECK(wreck_tile_sprite(&map, 0, 5) == SPRITE_COUNT);
    tilemap_set(&map, 8, 10, TILE_GROUND);                                       /* ground with a crate standing on it shows the deck's top, not the hull under it... */
    tilemap_set(&map, 8, 9, TILE_BRICK);
    CHECK(wreck_tile_sprite(&map, 8, 10) >= SPRITE_WRECK_DECK_0 && wreck_tile_sprite(&map, 8, 10) < SPRITE_WRECK_HULL_0);
    CHECK(wreck_tile_sprite(&map, 8, 11) >= SPRITE_WRECK_HULL_0 && wreck_tile_sprite(&map, 8, 11) < SPRITE_WRECK_CRATE_0);          /* ...and ground under ground is still hull */
    tilemap_set(&map, 5, 12, TILE_GROUND);                                       /* the same in the bay: the ice's top under a chest */
    tilemap_set(&map, 5, 11, TILE_PRESENT);
    CHECK(wreck_tile_sprite(&map, 5, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 5, 12) < SPRITE_LAKE_DEEP_0);
    tilemap_set(&map, 5, 10, TILE_BRICK);                                        /* (a stack of two over bay ground is still the bay) */
    CHECK(wreck_tile_sprite(&map, 5, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 5, 12) < SPRITE_LAKE_DEEP_0);
    tilemap_set(&map, 4, 10, TILE_BRICK);                                        /* a chest with a crate on it, over the bay's ice (as in the screenshots)... */
    CHECK(!wreck_column_is_ship(&map, 4));                                       /* ...does not make the column a ship... */
    CHECK(wreck_tile_sprite(&map, 4, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 4, 12) < SPRITE_LAKE_DEEP_0);               /* ...so its ice is the bay's ice, snow-topped... */
    CHECK(wreck_tile_sprite(&map, 4, 13) >= SPRITE_LAKE_DEEP_0);                                                                    /* ...and what is under it is deep ice, not dark hull */
    tilemap_set(&map, 0, 9, TILE_BRICK);                                         /* a block up in the air over the bay: the same */
    tilemap_set(&map, 0, 12, TILE_ICE);
    tilemap_set(&map, 0, 13, TILE_GROUND);
    CHECK(!wreck_column_is_ship(&map, 0));
    CHECK(wreck_tile_sprite(&map, 0, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 0, 13) >= SPRITE_LAKE_DEEP_0);
    tilemap_free(&map);
}

/* The user, 2026-12-19 (twice): "the ground changed after I broke some boxes... uniformity is key". The ground's picture depends on where it is, never on what stands on it. */
static void test_breaking_a_crate_or_chest_never_changes_the_ground_under_it(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 10, 14));
    for (int col = 0; col < 10; col++) {
        tilemap_set(&map, col, 12, TILE_ICE);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    for (int col = 0; col < 10; col += 9) {                                      /* a ship at each end... */
        for (int c = col; c < col + 1; c++) {
            tilemap_set(&map, c, 10, TILE_ICE);
            tilemap_set(&map, c, 11, TILE_GROUND);
        }
    }
    for (int col = 2; col < 8; col++) {                                          /* ...bay ground a block stands on (or hangs over) in the middle... */
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    tilemap_set(&map, 3, 11, TILE_BRICK);
    tilemap_set(&map, 4, 11, TILE_PRESENT);
    tilemap_set(&map, 5, 9, TILE_BRICK);                                         /* (hanging a tile up) */
    SpriteId before[10][14];
    for (int col = 0; col < 10; col++) {
        for (int row = 0; row < 14; row++) {
            before[col][row] = wreck_tile_sprite(&map, col, row);
        }
    }
    for (int col = 2; col < 8; col++) {                                          /* the bay's ground, whatever is over it, is the bay's ice on top and deep ice under it */
        CHECK(before[col][12] >= SPRITE_LAKE_ICE_0 && before[col][12] < SPRITE_LAKE_DEEP_0 && before[col][13] >= SPRITE_LAKE_DEEP_0);
    }
    tilemap_set(&map, 3, 11, TILE_EMPTY);                                        /* he breaks them */
    tilemap_set(&map, 4, 11, TILE_EMPTY);
    tilemap_set(&map, 5, 9, TILE_EMPTY);
    for (int col = 0; col < 10; col++) {
        for (int row = 12; row < 14; row++) {
            CHECK(wreck_tile_sprite(&map, col, row) == before[col][row]);
        }
    }
    /* A hatch is the exception: the plate under a deck's opening, between two ship columns, stays deep ice. */
    CHECK(wreck_column_is_ship(&map, 0) && wreck_column_is_ship(&map, 9));
    for (int col = 1; col < 9; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    CHECK(wreck_tile_sprite(&map, 4, 12) >= SPRITE_LAKE_DEEP_0);
    tilemap_set(&map, 8, 12, TILE_ICE);                                          /* (ice at one end: a patch, not a hatch) */
    tilemap_set(&map, 9, 12, TILE_ICE);
    CHECK(wreck_tile_sprite(&map, 4, 12) >= SPRITE_LAKE_ICE_0 && wreck_tile_sprite(&map, 4, 12) < SPRITE_LAKE_DEEP_0);
    tilemap_free(&map);
}

/* On the real levels: no ground that is a surface is drawn as hull or as deep ice (a dark block with no snow on it): hull only has ground or ice (or the hold's walls) over it. */
static void test_no_surface_of_a_generated_wreck_is_bare_hull(void)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "icebound-wreck"));
    int surfaces = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        Game game;
        CHECK(game_init_stage(&game, BIG_W, stage, seed));
        const TileMap *map = &game.map;
        for (int col = 0; col < map->cols; col++) {
            for (int row = 1; row < map->rows; row++) {
                if (tilemap_get(map, col, row) != TILE_GROUND) {
                    continue;
                }
                const TileType above = tilemap_get(map, col, row - 1);
                const SpriteId id = wreck_tile_sprite(map, col, row);
                const bool hull = id >= SPRITE_WRECK_HULL_0 && id < SPRITE_WRECK_CRATE_0;
                const bool block = above == TILE_BRICK || above == TILE_PRESENT;
                const bool deck_air = row <= BASE_SURFACE_ROW - WRECK_DECK_ELEVATION && !tile_type_is_solid(above);
                if (block || deck_air) {
                    surfaces++;
                    CHECK(!hull);
                    CHECK(!(id >= SPRITE_LAKE_DEEP_0 && id < SPRITE_LAKE_DEEP_0 + LAKE_ICE_LOOKS * 4));
                }
            }
        }
        game_free(&game);
    }
    CHECK(surfaces > 100);
}

/* On the real levels, the same: take every crate and chest out of the map and not one ground, ice or plate tile is drawn differently (what he sees after breaking them is what he saw before). */
static void test_every_block_of_every_generated_wreck_can_go_without_changing_a_tile_of_ground(void)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "icebound-wreck"));
    int under_blocks = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        Game game;
        CHECK(game_init_stage(&game, BIG_W, stage, seed));
        TileMap *map = &game.map;
        SpriteId *before = (SpriteId *)malloc((size_t)(map->cols * map->rows) * sizeof *before);
        CHECK(before != NULL);
        for (int col = 0; col < map->cols; col++) {
            for (int row = 0; row < map->rows; row++) {
                before[col * map->rows + row] = wreck_tile_sprite(map, col, row);
            }
        }
        for (int col = 0; col < map->cols; col++) {
            for (int row = 0; row < map->rows; row++) {
                const TileType type = tilemap_get(map, col, row);
                if (type == TILE_BRICK || type == TILE_PRESENT) {
                    tilemap_set(map, col, row, TILE_EMPTY);
                }
            }
        }
        for (int col = 0; col < map->cols; col++) {
            for (int row = 1; row < map->rows; row++) {
                const TileType type = tilemap_get(map, col, row);
                if (type == TILE_GROUND || type == TILE_ICE || type == TILE_THIN_ICE) {
                    CHECK(wreck_tile_sprite(map, col, row) == before[col * map->rows + row]);
                    under_blocks++;
                }
            }
        }
        free(before);
        game_free(&game);
    }
    CHECK(under_blocks > 1000);
}

static void test_the_whole_stage_is_painted_with_its_hold_creatures_and_props_in_view(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    Fx fx;
    fx_init(&fx, BIG_W, 1);
    const WreckLayout *lay = &game->wreck.layout;
    const int cols[] = { 3, lay->gangway_first, lay->deck_first + 10, lay->wheel_col - 6, lay->hold_first + 2, lay->stern_first + 6, game->goal_col - 8 };
    for (int i = 0; i < 7; i++) {
        game->camera.x = (float)(cols[i] * TILE_SIZE);
        game_place_player(game, (Vec2){ game->camera.x + 100.0f, 12.0f * TILE_SIZE }, FACING_RIGHT);
        game->wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_ROLLING, .kind = BARREL_CASK, .body = { .pos = { game->camera.x + 160.0f, 150.0f }, .size = { BARREL_SIZE_PX, BARREL_SIZE_PX } } };
        game->wreck.barrels.items[1] = (Barrel){ .active = true, .state = BARREL_WARNING };
        game->wreck.barrels.wait = 0.0f;
        big_clear(&b);
        render_world(b.renderer, &b.sheet, game, &fx);
        CHECK(big_ink(&b) > 3000);
        draw_wreck_hold(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W);
    }
    game->wreck.present = false;                                                  /* a level that is not the wreck draws none of it */
    draw_wreck_hold(b.renderer, &b.sheet, game, 0, BIG_W);
    big_close(&b);
}

void test_the_wreck_drawn(void)
{
    test_no_creature_of_the_wreck_in_any_state_is_cut_off();
    test_every_prop_the_deckhands_and_the_cargo_leave_ink();
    test_the_bow_is_drawn_held_flying_stuck_and_as_the_pickup();
    test_the_mine_exit_stands_at_the_far_left_and_is_not_cut_off();
    test_the_sledge_stands_past_the_pole_and_they_ride_off_on_it();
    test_a_barrel_about_to_roll_paints_nothing_at_the_screen_edge();
    test_the_hoists_the_booms_and_the_icicles_are_painted_where_he_stands_on_them();
    test_the_held_bow_sits_a_pixel_nearer_his_body_than_his_hand();
    test_the_tiles_read_as_a_ship_and_the_bay();
    test_breaking_a_crate_or_chest_never_changes_the_ground_under_it();
    test_every_block_of_every_generated_wreck_can_go_without_changing_a_tile_of_ground();
    test_no_surface_of_a_generated_wreck_is_bare_hull();
    test_the_whole_stage_is_painted_with_its_hold_creatures_and_props_in_view();
}
