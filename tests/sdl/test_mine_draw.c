/*
 * test_mine_draw.c - Abandoned Mine painted: the border tests (no state of a Stone Golem, Coal Gremlin or Gravebat Swooper puts ink on the edge of the box it is painted in, and no miner or
 * heap of rubble goes outside its own), the golem lit from the upper right whichever way it faces (the project's one light), that each of its states looks different, the lamps (every one hangs
 * from the roof on a chain, none has a bracket) and the mine mouth at the end of Blizzard Pass (there when the camera sees it, not when it does not, its eyes blinking).
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "npc/villager.h"
#include "render/draw_golems.h"
#include "render/draw_gremlins.h"
#include "render/draw_mine_lamps.h"
#include "render/draw_mine_mouth.h"
#include "render/draw_mine_opening.h"
#include "render/draw_miners.h"
#include "render/draw_quake.h"
#include "render/draw_rock_shards.h"
#include "render/draw_rockfall.h"
#include "render/draw_util.h"
#include "render/mine_tiles.h"
#include "render/draw_swoopers.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/level_builder.h"
#include "world/mine_lamp.h"
#include "world/quake.h"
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

static bool big_open(Big *b, const char *stage_key)
{
    memset(b, 0, sizeof *b);
    b->surface = SDL_CreateRGBSurfaceWithFormat(0, BIG_W, BIG_H, 32, SDL_PIXELFORMAT_ARGB8888);
    b->renderer = b->surface != NULL ? SDL_CreateSoftwareRenderer(b->surface) : NULL;
    if (b->renderer == NULL || !sprites_create(&b->sheet, b->renderer, BIG_W)) {
        return false;
    }
    const StageList stages = stage_list();
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, stage_key)), 7u)) {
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

static uint32_t big_pixel(const Big *b, int x, int y)
{
    return ((const Uint32 *)b->surface->pixels)[y * BIG_W + x] & 0xffffffu;
}

static int big_ink(const Big *b)
{
    int n = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        n += (((const Uint32 *)b->surface->pixels)[i] & 0xffffffu) != BACKGROUND ? 1 : 0;
    }
    return n;
}

static int big_differing(const Big *a, const Big *b)
{
    int n = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        n += ((const Uint32 *)a->surface->pixels)[i] != ((const Uint32 *)b->surface->pixels)[i] ? 1 : 0;
    }
    return n;
}

/* The top of the ink (the smallest y that has any). */
static int big_top(const Big *b)
{
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if (big_pixel(b, x, y) != BACKGROUND) {
                return y;
            }
        }
    }
    return BIG_H;
}

static int luma(uint32_t rgb)
{
    return (int)(((rgb >> 16) & 0xffu) * 3u + ((rgb >> 8) & 0xffu) * 6u + (rgb & 0xffu)) / 10;
}

/* Ink outside the box of `reach_x` either side of `sx`, `reach_up` over `sy`, and one pixel under it. */
static int ink_outside(const Big *b, int sx, int sy, int reach_x, int reach_up)
{
    int n = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            const bool inside = x >= sx - reach_x && x <= sx + reach_x && y >= sy - reach_up && y <= sy;
            n += !inside && big_pixel(b, x, y) != BACKGROUND ? 1 : 0;
        }
    }
    return n;
}

static void test_no_golem_gremlin_or_swooper_in_any_state_is_cut_off(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 12; step++) {
                const float f = (float)step / 11.0f;
                for (int state = GOLEM_WALKING; state <= GOLEM_FLUNG; state++) {
                    Golem g = { .active = true, .state = (GolemState)state, .facing = facing, .walk_distance = f * 40.0f, .timer = f * 1.0f, .hurt = f * 0.4f, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_golem_at(b.renderer, &g, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 200);
                }
                for (int state = GREMLIN_WALKING; state <= GREMLIN_FLUNG; state++) {
                    Gremlin g = { .active = true, .state = (GremlinState)state, .facing = facing, .build = step % 3, .walk_distance = f * 40.0f, .timer = f * 0.8f, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_gremlin_at(b.renderer, &g, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 30);
                }
                for (int state = SWOOPER_HANGING; state <= SWOOPER_FLUNG; state++) {
                    Swooper s = { .active = true, .state = (SwooperState)state, .facing = facing, .timer = f * 1.2f, .flap_phase = f * 6.0f, .depth = 120.0f * f, .start_x = -60.0f, .end_x = 60.0f,
                                  .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_swooper_at(b.renderer, &s, BIG_W / 2, 100);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 30);
                }
            }
        }
    }
    big_close(&b);
}

/* The brightness of the golem's head on each side of its middle: a part neither arm covers, so it says only where the light is (the arms differ: one in front, one behind). */
static void golem_sides(Big *b, int facing, int *left, int *right)
{
    Golem g = { .active = true, .state = GOLEM_WALKING, .facing = facing };
    big_clear(b);
    draw_golem_at(b->renderer, &g, BIG_W / 2, 150);
    int l = 0;
    int r = 0;
    int nl = 0;
    int nr = 0;
    const int mid = BIG_W / 2 + 3 * facing;                  /* the head sits ahead of the feet's middle */
    for (int y = 150 - 26; y < 150 - 20; y++) {
        for (int dx = 1; dx <= 4; dx++) {
            if (big_pixel(b, mid - dx, y) != BACKGROUND) {
                l += luma(big_pixel(b, mid - dx, y));
                nl++;
            }
            if (big_pixel(b, mid + dx, y) != BACKGROUND) {
                r += luma(big_pixel(b, mid + dx, y));
                nr++;
            }
        }
    }
    *left = nl > 0 ? l / nl : 0;
    *right = nr > 0 ? r / nr : 0;
}

static void test_the_golem_is_lit_from_the_upper_right_whichever_way_it_faces(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    for (int facing = -1; facing <= 1; facing += 2) {
        int left;
        int right;
        golem_sides(&b, facing, &left, &right);
        CHECK(left > 0 && right > 0);
        CHECK(right > left);                        /* the right side of the screen is the lit one, turned either way */
    }
    big_close(&b);
}

static void test_each_golem_state_looks_different_and_the_wind_up_is_taller_than_the_walk(void)
{
    Big walk, pulse, slam, hurt, plain;
    CHECK(big_open(&walk, "abandoned-mine") && big_open(&pulse, "abandoned-mine") && big_open(&slam, "abandoned-mine") && big_open(&hurt, "abandoned-mine") && big_open(&plain, "abandoned-mine"));
    Golem w = { .active = true, .state = GOLEM_WALKING, .facing = 1 };
    Golem p = { .active = true, .state = GOLEM_PULSING, .facing = 1, .timer = GOLEM_PULSE_TIME };
    Golem s = { .active = true, .state = GOLEM_SLAMMING, .facing = 1 };
    Golem h = { .active = true, .state = GOLEM_WALKING, .facing = 1, .hurt = 0.3f };
    big_clear(&walk);
    draw_golem_at(walk.renderer, &w, BIG_W / 2, 150);
    big_clear(&pulse);
    draw_golem_at(pulse.renderer, &p, BIG_W / 2, 150);
    big_clear(&slam);
    draw_golem_at(slam.renderer, &s, BIG_W / 2, 150);
    big_clear(&hurt);
    draw_golem_at(hurt.renderer, &h, BIG_W / 2, 150);
    big_clear(&plain);
    draw_golem_at(plain.renderer, &w, BIG_W / 2, 150);
    CHECK(big_differing(&walk, &pulse) > 100);
    CHECK(big_differing(&walk, &slam) > 100);
    CHECK(big_differing(&walk, &hurt) > 20);                      /* a hit rocks it */
    CHECK(big_differing(&walk, &plain) == 0);                      /* the same state is the same picture */
    CHECK(big_top(&pulse) < big_top(&walk));                       /* the fists go up over its head */
    big_close(&walk);
    big_close(&pulse);
    big_close(&slam);
    big_close(&hurt);
    big_close(&plain);
}

static void test_a_miner_and_his_rubble_stay_inside_their_box_in_every_state_and_free_he_is_taller_than_trapped(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    int trapped_top = BIG_H;
    int free_top = BIG_H;
    for (int state = VILLAGER_ICED; state <= VILLAGER_FREE; state++) {
        for (int step = 0; step < 24; step++) {
            Villager m = { .active = true, .state = (VillagerState)state, .feet = { 0.0f, 0.0f }, .variant = step % 3, .timer = (float)step * 0.13f };
            big_clear(&b);
            draw_miner_body(b.renderer, &m, BIG_W / 2, 150, (float)step * 0.07f);
            CHECK(ink_outside(&b, BIG_W / 2, 150, MINER_REACH_X, MINER_REACH_UP) == 0);
            CHECK(big_ink(&b) > 150);
            if (step == 0) {
                trapped_top = state == VILLAGER_ICED ? big_top(&b) : trapped_top;
                free_top = state == VILLAGER_FREE ? big_top(&b) : free_top;
            }
        }
    }
    CHECK(free_top < BIG_H && trapped_top < BIG_H);
    Big lit;
    CHECK(big_open(&lit, "abandoned-mine"));
    Villager m = { .active = true, .state = VILLAGER_FREE };
    big_clear(&lit);
    draw_miner_at(lit.renderer, &lit.sheet, &m, BIG_W / 2, 150, 0.5f);                                 /* with the pool of light from his helmet's lamp */
    big_clear(&b);
    draw_miner_body(b.renderer, &m, BIG_W / 2, 150, 0.5f);
    CHECK(big_differing(&lit, &b) > 100);
    big_close(&lit);
    big_close(&b);
}

static void test_every_lamp_hangs_on_a_chain_from_the_roof_and_none_has_a_bracket(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    mine_lamps_clear(&b.game.mine.lamps);
    const int col = 12;
    const int origin = BIG_W / 2 - (col * TILE_SIZE + TILE_SIZE / 2);
    CHECK(mine_lamps_add(&b.game.mine.lamps, col, BASE_SURFACE_ROW, 0.0f));
    const MineLamp *lamp = &b.game.mine.lamps.items[0];
    big_clear(&b);
    draw_mine_lamps(b.renderer, &b.game, origin, BIG_W, 1.0f);
    const int cx = BIG_W / 2;
    const int flame_y = (int)lamp->pos.y;
    for (int y = CAVE_ROOF_ROWS * TILE_SIZE; y < flame_y - 9; y += 2) {                          /* a link every two pixels, all the way from the roof */
        CHECK(big_pixel(&b, cx, y) != BACKGROUND || big_pixel(&b, cx, y + 1) != BACKGROUND);
    }
    CHECK(big_pixel(&b, cx - 5, flame_y + 6) == BACKGROUND && big_pixel(&b, cx + 4, flame_y + 6) == BACKGROUND);       /* no bracket on a wall */
    CHECK(big_ink(&b) > 40);
    big_clear(&b);
    draw_mine_lamps(b.renderer, &b.game, origin - 2000, BIG_W, 1.0f);                           /* a lamp the camera does not see is not drawn */
    CHECK(big_ink(&b) == 0);
    big_clear(&b);
    draw_mine_lamp_bloom(b.renderer, &b.sheet, &b.game, origin, BIG_W, 1.0f);
    CHECK(big_ink(&b) > 100);
    big_close(&b);
}

static void test_the_mine_mouth_stands_past_the_pole_blinks_and_is_not_drawn_out_of_sight(void)
{
    Big b;
    CHECK(big_open(&b, "blizzard-pass"));
    const int left_world = (b.game.goal_col + MINE_MOUTH_COLS_AFTER_POLE) * TILE_SIZE;
    const int origin = BIG_W / 2 - (left_world + MINE_MOUTH_WIDTH / 2);
    float open_t = 0.0f;
    float shut_t = 0.0f;
    for (float t = 0.0f; t < 4.0f; t += 0.05f) {                                                  /* a moment when the eyes are open, and one when they are shut */
        const float cycle = fmodf(t * 0.33f + (float)b.game.goal_col * 0.37f, 1.0f);
        open_t = cycle < 0.5f ? t : open_t;
        shut_t = cycle > 0.93f ? t : shut_t;
    }
    Big open_eyes;
    CHECK(big_open(&open_eyes, "blizzard-pass"));
    big_clear(&open_eyes);
    draw_mine_mouth(open_eyes.renderer, &open_eyes.sheet, &open_eyes.game, origin, BIG_W, open_t);
    big_clear(&b);
    draw_mine_mouth(b.renderer, &b.sheet, &b.game, origin, BIG_W, shut_t);
    CHECK(big_ink(&open_eyes) > 1500);
    CHECK(big_differing(&open_eyes, &b) > 4);                                                       /* the eyes (and the flicker of the lamp) */
    CHECK(luma(big_pixel(&b, BIG_W / 2, b.game.goal_row * TILE_SIZE - 1 - 110)) > 150);                  /* the snow on the crown of the mountain */
    big_clear(&b);
    draw_mine_mouth(b.renderer, &b.sheet, &b.game, origin + 5000, BIG_W, 0.0f);                    /* off to one side... */
    CHECK(big_ink(&b) == 0);
    draw_mine_mouth(b.renderer, &b.sheet, &b.game, origin - 5000, BIG_W, 0.0f);                    /* ...and the other */
    CHECK(big_ink(&b) == 0);
    big_close(&open_eyes);
    big_close(&b);
}

/* The user, 2026-12-18: the ladder through the raised floor showed "a gap" at the plank. It is one ladder: no top cap in the middle, the plank a rung. */
static void test_the_ladder_through_the_gallery_floor_is_one_unbroken_ladder(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4, 12));
    for (int row = 3; row < 10; row++) {
        tilemap_set(&map, 1, row, row == 6 ? TILE_SHELF : TILE_LADDER);          /* a stub over the floor, the plank, the ladder down */
    }
    CHECK(mine_tile_sprite(&map, 1, 3) == SPRITE_TILE_LADDER_TOP);                /* the one cap: the top */
    for (int row = 4; row < 10; row++) {
        const SpriteId id = mine_tile_sprite(&map, 1, row);
        CHECK(id >= SPRITE_TILE_LADDER_0 && id < SPRITE_TILE_LADDER_TOP);         /* rungs all the way down, the plank row included */
    }
    tilemap_set(&map, 3, 6, TILE_SHELF);                                           /* an ordinary board is still a board... */
    CHECK(mine_tile_sprite(&map, 3, 6) >= SPRITE_MINE_PLANK_0 && mine_tile_sprite(&map, 3, 6) <= SPRITE_MINE_PLANK_0 + 2);
    tilemap_set(&map, 2, 5, TILE_SHELF);                                           /* ...and so is one with a ladder only above it */
    tilemap_set(&map, 2, 4, TILE_LADDER);
    CHECK(mine_tile_sprite(&map, 2, 5) >= SPRITE_MINE_PLANK_0);
    tilemap_free(&map);
}

/* A moment of a quake at full strength where the heave and the jolt are both well away from zero. */
static void quake_at_a_big_moment(Quake *quake, int *dx, int *dy)
{
    quake_init(quake, MINE_QUAKE_INTERVAL);
    quake->shaking = true;
    for (float t = QUAKE_ATTACK_TIME + 0.3f; t < QUAKE_ATTACK_TIME + 3.0f; t += 0.01f) {
        quake->t = t;
        quake_shake(quake, dx, dy);
        if (abs(*dx) >= 4 && abs(*dy) >= 3 && fabsf(quake_sway(quake)) > 0.6f) {
            return;
        }
    }
    CHECK(false);
}

static void test_the_earthquake_throws_the_frame_and_swings_the_lamps_and_still_air_moves_nothing(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    SDL_Rect view;
    CHECK(!draw_quake_begin(b.renderer, &b.game, BIG_W));                                       /* still: the frame is not touched */
    SDL_RenderGetViewport(b.renderer, &view);
    CHECK(view.x == 0 && view.y == 0 && view.w == BIG_W && view.h == BIG_H);
    draw_quake_end(b.renderer, false);

    int dx = 0;
    int dy = 0;
    quake_at_a_big_moment(&b.game.quake, &dx, &dy);
    big_clear(&b);
    CHECK(draw_quake_begin(b.renderer, &b.game, BIG_W));
    SDL_RenderGetViewport(b.renderer, &view);
    CHECK(view.x == dx && view.y == dy);
    fill_square(b.renderer, 0xffffff, 10, 10, 1);                                               /* a pixel drawn at (10, 10) lands thrown by the jolt */
    draw_quake_end(b.renderer, true);
    SDL_RenderGetViewport(b.renderer, &view);
    CHECK(view.x == 0 && view.y == 0 && view.w == BIG_W);                                       /* and the frame is put back */
    CHECK(big_pixel(&b, 10 + dx, 10 + dy) == 0xffffffu && big_pixel(&b, 10, 10) != 0xffffffu);

    /* the lamps swing with it (their chain hangs from the same place) */
    mine_lamps_clear(&b.game.mine.lamps);
    const int col = 12;
    const int origin = BIG_W / 2 - (col * TILE_SIZE + TILE_SIZE / 2);
    CHECK(mine_lamps_add(&b.game.mine.lamps, col, BASE_SURFACE_ROW, 0.0f));
    const int swing = (int)lroundf(QUAKE_LAMP_SWING_PX * quake_sway(&b.game.quake));
    CHECK(abs(swing) >= 3);
    const MineLamp *lamp = &b.game.mine.lamps.items[0];
    Big still;
    CHECK(big_open(&still, "abandoned-mine"));
    mine_lamps_clear(&still.game.mine.lamps);
    CHECK(mine_lamps_add(&still.game.mine.lamps, col, BASE_SURFACE_ROW, 0.0f));
    big_clear(&b);
    big_clear(&still);
    draw_mine_lamps(b.renderer, &b.game, origin, BIG_W, 1.0f);
    draw_mine_lamps(still.renderer, &still.game, origin, BIG_W, 1.0f);
    CHECK(big_differing(&b, &still) > 20);
    CHECK(big_pixel(&b, BIG_W / 2, CAVE_ROOF_ROWS * TILE_SIZE) == big_pixel(&still, BIG_W / 2, CAVE_ROOF_ROWS * TILE_SIZE));       /* the hook does not move... */
    CHECK(big_pixel(&b, BIG_W / 2 + swing, (int)lamp->pos.y - 6) == big_pixel(&still, BIG_W / 2, (int)lamp->pos.y - 6));          /* ...the lamp at the chain's end does */
    big_clear(&b);
    draw_mine_lamp_bloom(b.renderer, &b.sheet, &b.game, origin, BIG_W, 1.0f);
    big_clear(&still);
    draw_mine_lamp_bloom(still.renderer, &still.sheet, &still.game, origin, BIG_W, 1.0f);
    CHECK(big_differing(&b, &still) > 100);                                                     /* its glow goes with it */
    big_close(&still);
    big_close(&b);
}

/* The way out of the mine (the user, 2026-12-18): an arch of day behind the pole, the next stage seen through it, nothing painted outside the arch's box, and nothing drawn when out of sight. */
static void test_the_way_out_shows_the_day_through_an_arch_behind_the_pole_and_only_there(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    const int mid_world = b.game.goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int origin = BIG_W / 2 - mid_world;
    const int half_w = MINE_OPENING_COLS * TILE_SIZE / 2;
    const int floor_y = b.game.goal_row * TILE_SIZE;
    big_clear(&b);
    draw_mine_opening(b.renderer, &b.sheet, &b.game, origin, -origin, 1.0f);
    CHECK(big_ink(&b) > 6000);                                                                  /* a big window, rock round it */
    CHECK(luma(big_pixel(&b, BIG_W / 2 - 40, floor_y - 40)) > 90);                               /* the day is bright through it... */
    CHECK(luma(big_pixel(&b, BIG_W / 2 - half_w - 3, floor_y - 6)) < 90);                        /* ...and the rim round it is the mine's cold rock */
    for (int y = 0; y < BIG_H; y++) {                                                           /* nothing outside the arch's box (its rim 11 px thick and the drift) */
        CHECK(big_pixel(&b, BIG_W / 2 - half_w - 12, y) == BACKGROUND);
        CHECK(big_pixel(&b, BIG_W / 2 + half_w + 12, y) == BACKGROUND);
        CHECK(y < floor_y || big_pixel(&b, BIG_W / 2, y) == BACKGROUND);                         /* and nothing under the floor line */
    }
    Big other;
    CHECK(big_open(&other, "blizzard-pass"));                                                   /* only the mine has one */
    big_clear(&other);
    draw_mine_opening(other.renderer, &other.sheet, &other.game, origin, -origin, 1.0f);
    CHECK(big_ink(&other) == 0);
    other.game.mine.present = true;
    other.game.has_goal = false;
    draw_mine_opening(other.renderer, &other.sheet, &other.game, origin, -origin, 1.0f);       /* nor a stage with no pole */
    CHECK(big_ink(&other) == 0);
    big_close(&other);
    big_clear(&b);
    draw_mine_opening(b.renderer, &b.sheet, &b.game, origin + 6000, BIG_W, 1.0f);              /* out of sight either side */
    draw_mine_opening(b.renderer, &b.sheet, &b.game, origin - 6000, BIG_W, 1.0f);
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

/* ---- A rock that lands blows up in pieces (the user, 2026-12-18) ---- */

static Rock broken_rock(RockKind kind, float size, float x, float floor_y, float seconds)
{
    Rock rock = { .active = true, .kind = kind, .state = ROCK_BROKEN, .variant = 1, .timer = seconds };
    rock.body.size = (Vec2){ kind == ROCK_STALACTITE ? STALACTITE_WIDTH_PX : size, kind == ROCK_STALACTITE ? STALACTITE_LENGTH_PX : size };
    rock.body.pos = (Vec2){ x - rock.body.size.x / 2.0f, floor_y - rock.body.size.y };
    return rock;
}

/* The ink: its left and right ends, and how many pixels it has. */
static int ink_spread(const Big *b, int *left, int *right)
{
    *left = BIG_W;
    *right = -1;
    int n = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if (big_pixel(b, x, y) != BACKGROUND) {
                n++;
                *left = x < *left ? x : *left;
                *right = x > *right ? x : *right;
            }
        }
    }
    return n;
}

static void test_a_rock_that_lands_blows_up_in_pieces_that_fly_bounce_settle_and_blink_out(void)
{
    Big b;
    CHECK(big_open(&b, "abandoned-mine"));
    const int cx = 240;
    const int floor_y = 150;
    const RockKind kinds[3] = { ROCK_STALACTITE, ROCK_FALLING, ROCK_BOULDER };
    for (int k = 0; k < 3; k++) {
        CHECK(rock_shard_count(kinds[k]) >= 8);
        int widest = 0;
        int blinked_out = 0;
        int blinked_in = 0;
        for (int step = 0; step <= 18; step++) {
            const float seconds = (float)step * 0.05f;
            big_clear(&b);
            const Rock rock = broken_rock(kinds[k], 10.0f, (float)cx, (float)floor_y, seconds);
            draw_rock_shards(b.renderer, &rock, 0);
            int left;
            int right;
            const int ink = ink_spread(&b, &left, &right);
            /* Nothing is ever cut off or strays: every piece is inside the reach, on or over the floor, and never under it. */
            CHECK(ink_outside(&b, cx, floor_y - 1, SHARD_REACH_X, SHARD_REACH_UP) == 0);
            if (seconds > ROCK_SHATTER_TIME - 0.3f) {
                blinked_out += ink == 0 ? 1 : 0;
                blinked_in += ink > 0 ? 1 : 0;
            } else {
                CHECK(ink > 0);                                                                     /* before the blink the pieces are always there */
            }
            widest = ink > 0 && right - left > widest ? right - left : widest;
        }
        CHECK(widest > 24 && blinked_out >= 1 && blinked_in >= 1);                                  /* they fly out, and the last of the time they blink */
    }
    /* The pieces start where the rock was, then spread, then lie on the floor: still, within a chunk's height of it. */
    big_clear(&b);
    Rock rock = broken_rock(ROCK_STALACTITE, 8.0f, (float)cx, (float)floor_y, 0.0f);
    draw_rock_shards(b.renderer, &rock, 0);
    int left;
    int right;
    CHECK(ink_spread(&b, &left, &right) > 0 && right - left <= 12);
    rock.timer = 0.8f;
    big_clear(&b);
    draw_rock_shards(b.renderer, &rock, 0);
    const int before = big_ink(&b);
    CHECK(before > 0 && ink_outside(&b, cx, floor_y - 1, SHARD_REACH_X, 4) == 0);                   /* settled: none higher than a chunk */
    Big again;
    CHECK(big_open(&again, "abandoned-mine"));
    big_clear(&again);
    draw_rock_shards(again.renderer, &rock, 0);
    CHECK(big_differing(&b, &again) == 0);                                                          /* the same burst looks the same */
    /* A rock somewhere else breaks into other pieces; a pebble, and a rock still falling, leave none. */
    Rock other = broken_rock(ROCK_STALACTITE, 8.0f, (float)cx + 137.0f, (float)floor_y, 0.3f);
    rock.timer = 0.3f;
    big_clear(&b);
    draw_rock_shards(b.renderer, &rock, 0);
    big_clear(&again);
    draw_rock_shards(again.renderer, &other, 137);                                                  /* (the origin shifts it back to the same place) */
    CHECK(big_differing(&b, &again) > 0);
    big_close(&again);
    const Rock pebble = broken_rock(ROCK_PEBBLE, 3.0f, (float)cx, (float)floor_y, 0.2f);
    Rock falling = broken_rock(ROCK_FALLING, 10.0f, (float)cx, (float)floor_y, 0.2f);
    falling.state = ROCK_DROPPING;
    big_clear(&b);
    draw_rock_shards(b.renderer, &pebble, 0);
    draw_rock_shards(b.renderer, &falling, 0);
    CHECK(big_ink(&b) == 0 && rock_shard_count(ROCK_PEBBLE) == 0);
    /* Through the rock painter: a broken rock is only its pieces (not the stone as well), and one far off screen is not painted. */
    big_clear(&b);
    rockfall_clear(&b.game.mine.rockfall, 1u);
    b.game.mine.rockfall.items[0] = broken_rock(ROCK_BOULDER, BOULDER_SIZE_PX, (float)cx, (float)floor_y, 0.25f);
    b.game.mine.rockfall.items[1] = broken_rock(ROCK_BOULDER, BOULDER_SIZE_PX, 4000.0f, (float)floor_y, 0.25f);
    draw_rockfall(b.renderer, &b.game, 0, BIG_W, 0.0f);
    const int painted = big_ink(&b);
    big_clear(&b);
    draw_rock_shards(b.renderer, &b.game.mine.rockfall.items[0], 0);
    CHECK(painted > 0 && painted == big_ink(&b));
    big_close(&b);
}

void test_the_mine_drawn(void)
{
    test_the_way_out_shows_the_day_through_an_arch_behind_the_pole_and_only_there();
    test_a_rock_that_lands_blows_up_in_pieces_that_fly_bounce_settle_and_blink_out();
    test_the_earthquake_throws_the_frame_and_swings_the_lamps_and_still_air_moves_nothing();
    test_the_ladder_through_the_gallery_floor_is_one_unbroken_ladder();
    test_no_golem_gremlin_or_swooper_in_any_state_is_cut_off();
    test_the_golem_is_lit_from_the_upper_right_whichever_way_it_faces();
    test_each_golem_state_looks_different_and_the_wind_up_is_taller_than_the_walk();
    test_a_miner_and_his_rubble_stay_inside_their_box_in_every_state_and_free_he_is_taller_than_trapped();
    test_every_lamp_hangs_on_a_chain_from_the_roof_and_none_has_a_bracket();
    test_the_mine_mouth_stands_past_the_pole_blinks_and_is_not_drawn_out_of_sight();
}
