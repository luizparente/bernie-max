/*
 * test_pass_draw.c - Blizzard Pass painted: the border tests (no state of a Bone Wanderer, Swordsman or Archer, nor the Winter Staff planted or in his hand, puts ink on the
 * edge of the box it is painted in: nothing is cut off), that each state differs from the next, the fog (dithered, drifting, under everything), and that a rope bridge longer than the
 * screen is drawn along the whole of it whichever way the camera looks (the user's "invisible platform": a bridge only began to be drawn at its first plank, so a camera in the middle of
 * the long graveyard bridge saw nothing and he walked on air).
 */
#include <stdint.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/fire_lantern.h"
#include "npc/archer.h"
#include "npc/swordsman.h"
#include "npc/wanderer.h"
#include "player/player.h"
#include "render/draw_archers.h"
#include "render/draw_bell_ring.h"
#include "render/draw_bell_staff.h"
#include "render/draw_pass_front.h"
#include "render/draw_pass_props.h"
#include "render/draw_pass_fog.h"
#include "render/draw_rope_bridges.h"
#include "render/draw_swordsmen.h"
#include "render/draw_wanderers.h"
#include "render/pass_tiles.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/stage.h"
#include "world/wind.h"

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
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "blizzard-pass")), 7u)) {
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

static int big_height(const Big *a)
{
    int top = BIG_H;
    int bottom = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if (big_pixel(a, x, y) != BACKGROUND) {
                top = y < top ? y : top;
                bottom = y > bottom ? y : bottom;
            }
        }
    }
    return bottom >= top ? bottom - top + 1 : 0;
}

static void test_a_struck_skeleton_falls_to_pieces_lies_and_knits_together_whole_every_time(void)
{
    Big b;
    Big standing;
    CHECK(big_open(&b) && big_open(&standing));
    int lowest = 99999;
    int stands = 0;
    for (int kind = 0; kind < 3; kind++) {
        for (int facing = -1; facing <= 1; facing += 2) {
            for (int step = 0; step <= 30; step++) {
                const float timer = (float)step * 0.1f;                                    /* 0 .. 3 s after the blow */
                big_clear(&b);
                if (kind == 0) {
                    Wanderer w = { .active = true, .state = WANDERER_COLLAPSED, .facing = facing, .timer = timer };
                    draw_wanderer_at(b.renderer, &w, BIG_W / 2, 150);
                } else if (kind == 1) {
                    Swordsman s = { .active = true, .state = SWORDSMAN_COLLAPSED, .facing = facing, .timer = timer };
                    draw_swordsman_at(b.renderer, &s, BIG_W / 2, 150);
                } else {
                    Archer a = { .active = true, .state = ARCHER_COLLAPSED, .facing = facing, .timer = timer };
                    draw_archer_at(b.renderer, &a, BIG_W / 2, 150);
                }
                CHECK(!shape_touched_edge());                                              /* the flying pieces and the heap stay inside the box too */
                CHECK(shape_pixel_count() > 20);
                const int height = big_height(&b);
                if (step == 0 || step == 29) {
                    stands += height > 28 ? 1 : 0;                                         /* whole at the blow and whole again at the end */
                }
                if (step == 15) {
                    lowest = height < lowest ? height : lowest;                            /* in pieces in the middle: far lower than that */
                    CHECK(height < 20);
                }
            }
        }
    }
    CHECK(stands == 3 * 2 * 2);
    CHECK(lowest > 4);
    big_close(&b);
    big_close(&standing);
}

static void test_no_skeleton_in_any_state_is_cut_off(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 12; step++) {
                const float f = (float)step / 11.0f;
                for (int state = WANDERER_PILE; state <= WANDERER_COLLAPSED; state++) {
                    Wanderer w = { .active = true, .state = (WandererState)state, .facing = facing, .walk_distance = f * 40.0f, .timer = f * 0.8f,
                                   .chasing = step % 2 == 0, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_wanderer_at(b.renderer, &w, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = SWORDSMAN_ADVANCING; state <= SWORDSMAN_COLLAPSED; state++) {
                    Swordsman s = { .active = true, .state = (SwordsmanState)state, .facing = facing, .walk_distance = f * 40.0f, .timer = f * 0.5f,
                                    .push = (f - 0.5f) * 120.0f, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_swordsman_at(b.renderer, &s, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = ARCHER_WATCHING; state <= ARCHER_COLLAPSED; state++) {
                    Archer a = { .active = true, .state = (ArcherState)state, .feet = { 0.0f, 0.0f }, .facing = facing, .timer = f * 1.0f, .recoil = f * 0.4f,
                                 .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_archer_at(b.renderer, &a, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
            }
        }
    }
    big_close(&b);
}

static void test_a_walking_skeleton_differs_from_a_heap_and_a_chasing_one_glares(void)
{
    Big a, b, c;
    CHECK(big_open(&a) && big_open(&b) && big_open(&c));
    Wanderer pile = { .active = true, .state = WANDERER_PILE, .facing = 1 };
    Wanderer walking = { .active = true, .state = WANDERER_WALKING, .facing = 1, .walk_distance = 6.0f };
    Wanderer chasing = walking;
    chasing.chasing = true;
    big_clear(&a);
    big_clear(&b);
    big_clear(&c);
    draw_wanderer_at(a.renderer, &pile, 240, 150);
    draw_wanderer_at(b.renderer, &walking, 240, 150);
    draw_wanderer_at(c.renderer, &chasing, 240, 150);
    CHECK(big_ink(&a) > 20);
    CHECK(big_ink(&b) > big_ink(&a));                        /* a standing skeleton is a lot taller than its heap */
    CHECK(big_differing(&b, &c) > 4);                        /* the eyes burn when it has noticed him */
    big_close(&a);
    big_close(&b);
    big_close(&c);
}

static void test_the_staff_is_whole_planted_and_in_hand_and_glows_cyan(void)
{
    Big b;
    CHECK(big_open(&b));
    FireLanternPickup item = { .active = true, .bell = true };
    item.base.x = 200.0f;
    item.base.y = 160.0f;
    for (int step = 0; step < 10; step++) {
        big_clear(&b);
        draw_bell_item(b.renderer, &b.sheet, &item, 0, BIG_W, (float)step * 0.37f);
        CHECK(!shape_touched_edge());
        CHECK(big_ink(&b) > 100);
    }
    int cyan = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            const uint32_t p = big_pixel(&b, x, y);
            cyan += (p & 0xff) > 0xc0 && ((p >> 8) & 0xff) > 0xc0 && ((p >> 16) & 0xff) < 0xc0 ? 1 : 0;
        }
    }
    CHECK(cyan > 12);                                        /* the cage is full of cyan light */

    FireLanternPickup off = item;                            /* not active, or not the staff: nothing is drawn */
    off.active = false;
    big_clear(&b);
    draw_bell_item(b.renderer, &b.sheet, &off, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b) == 0);
    off.active = true;
    off.bell = false;
    draw_bell_item(b.renderer, &b.sheet, &off, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b) == 0);
    off.bell = true;
    off.base.x = 900.0f;                                     /* far off the screen */
    draw_bell_item(b.renderer, &b.sheet, &off, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b) == 0);

    Player player;
    memset(&player, 0, sizeof player);
    player.body.pos.x = 240.0f;
    player.body.pos.y = 150.0f;
    player.facing = FACING_RIGHT;
    player.has_lantern = true;
    player.lantern_is_bell = true;
    for (int facing = 0; facing < 2; facing++) {
        player.facing = facing ? FACING_LEFT : FACING_RIGHT;
        for (int mode = 0; mode < 4; mode++) {
            player.cannon_charging = mode == 1 || mode == 2;
            player.cannon_charge = mode == 1 ? BELL_CHARGE_TIME * 0.5f : BELL_CHARGE_TIME;
            player.lantern_cast = mode == 3;
            player.punch_timer = PLAYER_PUNCH_DURATION * 0.5f;
            big_clear(&b);
            draw_held_bell(b.renderer, &b.sheet, &player, 0, 0.3f * (float)mode);
            CHECK(!shape_touched_edge());
            CHECK(big_ink(&b) > 100);
        }
    }
    player.has_lantern = false;
    big_clear(&b);
    draw_held_bell(b.renderer, &b.sheet, &player, 0, 0.0f);
    CHECK(big_ink(&b) == 0);
    player.has_lantern = true;
    player.lantern_is_bell = false;
    draw_held_bell(b.renderer, &b.sheet, &player, 0, 0.0f);
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

static void test_the_fog_is_dithered_rolls_left_and_thickens_in_a_gust(void)
{
    for (int bank = 0; bank < PASS_FOG_BANKS; bank++) {
        for (int i = 0; i < 40; i++) {
            const float d = pass_fog_density(bank, (float)i * 37.0f, (float)i * 0.3f);
            CHECK(d >= 0.0f && d <= 1.0f);
        }
    }
    Big a, b, c;
    CHECK(big_open(&a) && big_open(&b) && big_open(&c));
    big_clear(&a);
    big_clear(&b);
    big_clear(&c);
    draw_pass_fog(a.renderer, &a.game, 100, BIG_W, 1.0f);
    draw_pass_fog(b.renderer, &b.game, 100, BIG_W, 4.0f);                 /* later: the mist has rolled on */
    draw_pass_fog(c.renderer, &c.game, 700, BIG_W, 1.0f);                 /* elsewhere along the pass */
    CHECK(big_ink(&a) > 2000);                                           /* it is there... */
    CHECK(big_ink(&a) < BIG_W * BIG_H * 3 / 4);                          /* ...but a few banks, not a wall */
    CHECK(big_differing(&a, &b) > 500);
    CHECK(big_differing(&a, &c) > 500);
    for (int y = 0; y < 60; y++) {
        for (int x = 0; x < BIG_W; x++) {
            CHECK(big_pixel(&a, x, y) == BACKGROUND);                     /* none up in the sky: it lies among the mountains' feet */
        }
    }
    /* the same place and moment, calm and in a gust: the gust is thicker */
    Big calm, gust;
    CHECK(big_open(&calm) && big_open(&gust));
    float quiet = -1.0f;
    float howling = -1.0f;
    for (float t = 0.0f; t < 90.0f && (quiet < 0.0f || howling < 0.0f); t += 0.05f) {
        calm.game.pass.wind.time = t;
        if (wind_warning(&calm.game.pass.wind) == 0.0f && quiet < 0.0f) {
            quiet = t;
        }
        if (wind_warning(&calm.game.pass.wind) > 0.9f && howling < 0.0f) {
            howling = t;
        }
    }
    CHECK(quiet >= 0.0f && howling >= 0.0f);
    calm.game.pass.wind.time = quiet;
    gust.game.pass.wind.time = howling;
    big_clear(&calm);
    big_clear(&gust);
    draw_pass_fog(calm.renderer, &calm.game, 100, BIG_W, 1.0f);
    draw_pass_fog(gust.renderer, &gust.game, 100, BIG_W, 1.0f);
    CHECK(big_ink(&gust) > big_ink(&calm));
    big_close(&calm);
    big_close(&gust);
    big_close(&a);
    big_close(&b);
    big_close(&c);
}

/* The longest rope bridge of the level: its first and last column and its row. */
static bool longest_bridge(const Game *game, int *first_out, int *last_out, int *row_out)
{
    int best = 0;
    for (int row = 0; row < game->map.rows; row++) {
        for (int col = 0; col < game->map.cols; col++) {
            int first;
            int last;
            if (tilemap_get(&game->map, col, row) == TILE_SHELF && pass_shelf_is_bridge(&game->map, col, row, &first, &last) && col == first && last - first + 1 > best) {
                best = last - first + 1;
                *first_out = first;
                *last_out = last;
                *row_out = row;
            }
        }
    }
    return best > 0;
}

static void test_a_rope_bridge_longer_than_the_screen_is_drawn_whichever_way_the_camera_looks(void)
{
    Big b;
    CHECK(big_open(&b));
    int first = 0;
    int last = 0;
    int row = 0;
    CHECK(longest_bridge(&b.game, &first, &last, &row));
    CHECK((last - first + 1) * TILE_SIZE > BIG_W);                        /* the graveyard's route is wider than the screen: that is the case that failed */
    const int middle = ((first + last) / 2) * TILE_SIZE;
    const int views[] = { first * TILE_SIZE - 100, middle - BIG_W / 2, last * TILE_SIZE - BIG_W + 100 };
    for (int v = 0; v < COUNT(views); v++) {
        big_clear(&b);
        draw_rope_bridges(b.renderer, &b.sheet, &b.game, -views[v], BIG_W, 0.5f);
        int covered = 0;
        int columns = 0;
        for (int x = 0; x < BIG_W; x++) {
            const int wx = views[v] + x;
            if (wx < first * TILE_SIZE || wx >= (last + 1) * TILE_SIZE) {
                continue;
            }
            columns++;
            bool planks = false;
            for (int y = row * TILE_SIZE; y < row * TILE_SIZE + 6; y++) {
                planks = planks || big_pixel(&b, x, y) != BACKGROUND;
            }
            covered += planks ? 1 : 0;
        }
        CHECK(columns > 100);
        CHECK(covered == columns);                                        /* every column the bridge stands over has its planks: no invisible floor */
    }
    big_close(&b);
}

/* The staff is the same size planted in the snow and in his hand (the user: "make sure the size of the staff doesnt change when bernie picks it up"), and its head is small: an apple. */
static void test_the_staff_is_the_same_size_planted_and_in_hand_and_its_head_is_an_apple(void)
{
    Big a, b;
    CHECK(big_open(&a) && big_open(&b));
    FireLanternPickup item = { .active = true, .bell = true };
    item.base.x = 240.0f;
    item.base.y = 160.0f;
    big_clear(&a);
    draw_bell_item(a.renderer, &a.sheet, &item, 0, BIG_W, 0.0f);
    const int planted = shape_pixel_count();
    Player player;
    memset(&player, 0, sizeof player);
    player.body.pos.x = 240.0f;
    player.body.pos.y = 150.0f;
    player.facing = FACING_RIGHT;
    player.has_lantern = true;
    player.lantern_is_bell = true;
    big_clear(&b);
    draw_held_bell(b.renderer, &b.sheet, &player, 0, 0.0f);
    const int held = shape_pixel_count();
    CHECK(planted > 60 && planted == held);                                  /* the very same painting */
    int top = BIG_H;
    int bottom = 0;
    for (int y = 0; y < BIG_H; y++) {                                        /* the head: the rows of the lattice, above the shaft (it is wider than the shaft) */
        for (int x = 0; x < BIG_W; x++) {
            const uint32_t p = big_pixel(&a, x, y);
            if (p == 0x10163a || p == BACKGROUND) {
                continue;
            }
            top = y < top ? y : top;
            bottom = y > bottom ? y : bottom;
        }
    }
    CHECK(bottom - top >= 20);                                               /* a staff about as tall as he is... */
    big_close(&a);
    big_close(&b);
}

static void test_the_bell_bubble_is_round_round_him_and_only_while_it_lasts(void)
{
    Big b;
    CHECK(big_open(&b));
    big_clear(&b);
    draw_bell_calm(b.renderer, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_ink(&b) == 0);                                                 /* none when there is no bubble */
    wind_calm(&b.game.pass.wind, 240.0f, 112.0f, 2.0f);
    big_clear(&b);
    draw_bell_calm(b.renderer, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_ink(&b) > 300);
    int above = 0;
    int below = 0;
    int far = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if (big_pixel(&b, x, y) == BACKGROUND) {
                continue;
            }
            above += y < 112 - 40 ? 1 : 0;
            below += y > 112 + 40 ? 1 : 0;
            far += (x - 240) * (x - 240) + (y - 112) * (y - 112) > 60 * 60 ? 1 : 0;
        }
    }
    CHECK(above > 20 && below > 20);                                         /* round: it reaches above him and below... */
    CHECK(far == 0);                                                         /* ...and no further than its radius */
    big_clear(&b);
    draw_bell_calm(b.renderer, &b.game, -2000, BIG_W, 1.0f);                 /* far off the screen: nothing */
    CHECK(big_ink(&b) == 0);
    b.game.pass.wind.calm_left = 0.2f;                                       /* thinning out in its last moments */
    big_clear(&b);
    draw_bell_calm(b.renderer, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_ink(&b) > 0);
    big_close(&b);
}

static void test_the_banners_are_whole_three_colours_and_stream_with_the_wind(void)
{
    Big a, b;
    CHECK(big_open(&a) && big_open(&b));
    for (int variant = 0; variant < PASS_PROP_VARIANTS; variant++) {
        for (int step = 0; step < 6; step++) {
            for (int w = 0; w < 2; w++) {
                big_clear(&a);
                draw_pass_prop_at(a.renderer, &a.sheet, PROP_BANNER, variant, 240, 160, (float)step * 0.6f, (float)w);
                int left = BIG_W;
                int right = 0;
                int top = BIG_H;
                for (int y = 0; y < BIG_H; y++) {
                    for (int x = 0; x < BIG_W; x++) {
                        if (big_pixel(&a, x, y) != BACKGROUND) {
                            left = x < left ? x : left;
                            right = x > right ? x : right;
                            top = y < top ? y : top;
                        }
                    }
                }
                CHECK(left >= 240 - 24 && right <= 240 + 24);                /* inside the margin the props are culled at (draw_pass_props.c) */
                CHECK(top >= 160 - 46);
                CHECK(big_ink(&a) > 200);
            }
        }
    }
    big_clear(&a);
    big_clear(&b);
    draw_pass_prop_at(a.renderer, &a.sheet, PROP_BANNER, 0, 240, 160, 1.0f, 0.0f);
    draw_pass_prop_at(b.renderer, &b.sheet, PROP_BANNER, 0, 240, 160, 1.0f, 1.0f);
    CHECK(big_differing(&a, &b) > 20);                                       /* it streams further in a gale */
    big_clear(&b);
    draw_pass_prop_at(b.renderer, &b.sheet, PROP_BANNER, 1, 240, 160, 1.0f, 0.0f);
    CHECK(big_differing(&a, &b) > 100);                                      /* and each colour is its own */
    big_close(&a);
    big_close(&b);
}

static void test_nothing_dark_stands_in_the_top_corners(void)
{
    Big b;
    CHECK(big_open(&b));
    big_clear(&b);
    draw_pass_front(b.renderer, &b.sheet, &b.game, 100, BIG_W, 1.0f);
    for (int y = 0; y < 60; y++) {
        for (int x = 0; x < BIG_W; x++) {
            CHECK(big_pixel(&b, x, y) == BACKGROUND);                        /* the crags and rags that stained the corners (the user, 2026-12-14) are gone */
        }
    }
    big_close(&b);
}

void test_the_pass_drawn(void)
{
    test_no_skeleton_in_any_state_is_cut_off();
    test_a_struck_skeleton_falls_to_pieces_lies_and_knits_together_whole_every_time();
    test_a_walking_skeleton_differs_from_a_heap_and_a_chasing_one_glares();
    test_the_staff_is_whole_planted_and_in_hand_and_glows_cyan();
    test_the_fog_is_dithered_rolls_left_and_thickens_in_a_gust();
    test_a_rope_bridge_longer_than_the_screen_is_drawn_whichever_way_the_camera_looks();
    test_the_staff_is_the_same_size_planted_and_in_hand_and_its_head_is_an_apple();
    test_the_bell_bubble_is_round_round_him_and_only_while_it_lasts();
    test_the_banners_are_whole_three_colours_and_stream_with_the_wind();
    test_nothing_dark_stands_in_the_top_corners();
}
