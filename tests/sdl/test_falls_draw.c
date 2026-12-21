/*
 * test_falls_draw.c - Arctic Falls painted: the border tests (no state of a Frost Penguin Trooper or a Walrus Bruiser puts ink on the edge of the box it is painted in: nothing is cut off, and nothing is
 * stretched: the art is the same pixels every tick), the camp's furniture standing ON the floor line (the user, 2026-12-20: the old hut floated), every geyser state inside its reach, and every ice ledge
 * piece drawn (a platform he can stand on is always seen).
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "render/backdrop_falls.h"
#include "render/draw_falls_props.h"
#include "render/draw_geysers.h"
#include "render/draw_troopers.h"
#include "render/draw_walruses.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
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
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "arctic-falls")), 7u)) {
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
    SDL_SetRenderDrawColor(b->renderer, (BACKGROUND >> 16) & 0xff, (BACKGROUND >> 8) & 0xff, BACKGROUND & 0xff, 255);
    SDL_RenderClear(b->renderer);
}

static bool inked(const Big *b, int x, int y)
{
    return (((const Uint32 *)b->surface->pixels)[y * BIG_W + x] & 0xffffffu) != BACKGROUND;
}

static int big_ink_outside(const Big *b, int x0, int y0, int x1, int y1)
{
    int n = 0;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            const bool inside = x >= x0 && x <= x1 && y >= y0 && y <= y1;
            n += !inside && inked(b, x, y) ? 1 : 0;
        }
    }
    return n;
}

static void test_no_trooper_or_walrus_in_any_state_is_cut_off(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 10; step++) {
                const float f = (float)step / 9.0f;
                for (int state = TROOPER_MARCHING; state <= TROOPER_FLUNG; state++) {
                    Trooper t = { .active = true, .state = (TrooperState)state, .facing = facing, .variant = step % 3, .walk_distance = f * 30.0f, .timer = f * 0.6f,
                                  .frozen = (float)frozen * 5.0f };
                    t.body.size = (Vec2){ 20.0f, 22.0f };
                    big_clear(&b);
                    draw_trooper_at(b.renderer, &t, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 40);
                }
                for (int state = WALRUS_PLODDING; state <= WALRUS_FLUNG; state++) {
                    Walrus w = { .active = true, .state = (WalrusState)state, .facing = facing, .variant = step % 2, .hits_left = 2 - step % 2, .walk_distance = f * 30.0f,
                                 .timer = f * 0.9f, .frozen = (float)frozen * 5.0f };
                    w.body.size = (Vec2){ 40.0f, 26.0f };
                    big_clear(&b);
                    draw_walrus_at(b.renderer, &w, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 60);
                }
            }
        }
    }
    big_close(&b);
}

/* Every prop is drawn from its base line up: not one pixel on or under the floor line, something painted on the row just over it, and nothing past its reach. */
static void test_every_prop_of_the_camp_stands_on_the_floor_line(void)
{
    Big b;
    CHECK(big_open(&b));
    const int floor_y = 160;
    for (int kind = 0; kind < FPROP_KIND_COUNT; kind++) {
        for (int step = 0; step < 6; step++) {
            falls_props_clear(&b.game.falls.props);
            CHECK(falls_props_add(&b.game.falls.props, (FallsPropKind)kind, (float)(BIG_W / 2), (float)floor_y));
            b.game.camera.x = 0.0f;
            big_clear(&b);
            draw_falls_props(b.renderer, &b.sheet, &b.game, 0, BIG_W, (float)step * 0.7f);
            int bottom = -1;
            int top = BIG_H;
            for (int y = 0; y < BIG_H; y++) {
                for (int x = 0; x < BIG_W; x++) {
                    if (inked(&b, x, y)) {
                        bottom = y > bottom ? y : bottom;
                        top = y < top ? y : top;
                    }
                }
            }
            CHECK(bottom == floor_y - 1);                                   /* it rests ON the line: its lowest pixel is the row above it */
            CHECK(top > floor_y - FALLS_PROP_REACH_UP);
            CHECK(big_ink_outside(&b, BIG_W / 2 - FALLS_PROP_REACH_X, 0, BIG_W / 2 + FALLS_PROP_REACH_X, floor_y - 1) == 0);
        }
    }
    falls_props_clear(&b.game.falls.props);                                 /* off the screen: nothing; not in this stage: nothing */
    CHECK(falls_props_add(&b.game.falls.props, FPROP_HUT, -500.0f, (float)floor_y));
    big_clear(&b);
    draw_falls_props(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink_outside(&b, 0, 0, 0, 0) == 0);
    b.game.falls.present = false;
    falls_props_clear(&b.game.falls.props);
    CHECK(falls_props_add(&b.game.falls.props, FPROP_HUT, (float)(BIG_W / 2), (float)floor_y));
    draw_falls_props(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink_outside(&b, 0, 0, 0, 0) == 0);
    big_close(&b);
}

/* A geyser at every moment of its cycle: bubbling (more and higher as it grows) and erupting (shooting up, full, sinking): its mound on the floor line and nothing beyond its reach or over its tallest jet. */
static void test_every_moment_of_a_geyser_stays_in_its_reach(void)
{
    Big b;
    CHECK(big_open(&b));
    const int floor_y = 170;
    int widest = 0;
    for (int state = GEYSER_RESTING; state <= GEYSER_ERUPTING; state++) {
        for (int step = 0; step < 24; step++) {
            geysers_clear(&b.game.falls.geysers);
            CHECK(geysers_add(&b.game.falls.geysers, (float)(BIG_W / 2), (float)floor_y, 0.0f));
            Geyser *g = &b.game.falls.geysers.items[0];
            g->state = (GeyserState)state;
            g->timer = (state == GEYSER_ERUPTING ? GEYSER_ERUPT_TIME : GEYSER_BUBBLE_TIME) * (float)step / 23.0f;
            big_clear(&b);
            draw_geysers(b.renderer, &b.sheet, &b.game, 0, BIG_W, (float)step * 0.13f);
            CHECK(big_ink_outside(&b, BIG_W / 2 - GEYSER_DRAW_REACH_PX, floor_y - GEYSER_HEIGHT_ROWS * TILE_SIZE - 36, BIG_W / 2 + GEYSER_DRAW_REACH_PX, floor_y - 1) == 0);
            int row_ink = 0;
            for (int x = 0; x < BIG_W; x++) {
                row_ink += inked(&b, x, floor_y - 1) ? 1 : 0;
            }
            widest = row_ink > widest ? row_ink : widest;
            CHECK(row_ink > 0);                                             /* the mound is always there */
        }
    }
    CHECK(widest > 8);
    b.game.falls.present = false;
    big_clear(&b);
    draw_geysers(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink_outside(&b, 0, 0, 0, 0) == 0);
    big_close(&b);
}

/* The ice ledge is drawn: a one-way plank of three tiles shows a left end, a stretch and a right end, none of them empty. */
static void test_a_ledge_of_ice_planks_is_drawn_in_every_piece(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int piece = 0; piece < FALLS_LEDGE_PIECES; piece++) {
        big_clear(&b);
        const SDL_Rect to = { 100, 100, TILE_SIZE, TILE_SIZE };
        SDL_RenderCopy(b.renderer, b.sheet.atlas, &b.sheet.rects[SPRITE_FALLS_LEDGE_0 + piece], &to);
        int ink = 0;
        for (int y = 100; y < 100 + TILE_SIZE; y++) {
            for (int x = 100; x < 100 + TILE_SIZE; x++) {
                ink += inked(&b, x, y) ? 1 : 0;
            }
        }
        CHECK(ink > 90);
        CHECK(big_ink_outside(&b, 100, 100, 100 + TILE_SIZE - 1, 100 + TILE_SIZE - 1) == 0);
    }
    big_close(&b);
}

void test_the_falls_drawn(void)
{
    test_no_trooper_or_walrus_in_any_state_is_cut_off();
    test_every_prop_of_the_camp_stands_on_the_floor_line();
    test_every_moment_of_a_geyser_stays_in_its_reach();
    test_a_ledge_of_ice_planks_is_drawn_in_every_piece();
}
