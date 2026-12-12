/*
 * test_tumble_draw.c - A struck enemy goes off the screen spinning (render/tumble.h): the turn moves whole pixels onto whole pixels, every painter of the six that are thrown away
 * obeys it to the last pixel, and every drawing loop puts a flung creature through it (the user, 2026-12-12: "the spring clown should go off screen spinning when hit. every enemy
 * should").
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/chugger.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/jumper.h"
#include "npc/sniper.h"
#include "npc/trundler.h"
#include "render/draw_chuggers.h"
#include "render/draw_crushers.h"
#include "render/draw_grunts.h"
#include "render/draw_jumpers.h"
#include "render/draw_snipers.h"
#include "render/draw_trundlers.h"
#include "render/draw_util.h"
#include "render/tumble.h"
#include "world/game.h"
#include "sdl_check.h"

#define SIDE     200
#define SENTINEL 0x00ff00ffu
#define FEET_X   100
#define FEET_Y   140
#define PIVOT_X  100
#define PIVOT_Y  118

typedef struct Surf {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
} Surf;

static bool surf_open(Surf *s)
{
    s->surface = SDL_CreateRGBSurfaceWithFormat(0, SIDE, SIDE, 32, SDL_PIXELFORMAT_ARGB8888);
    s->renderer = s->surface != NULL ? SDL_CreateSoftwareRenderer(s->surface) : NULL;
    return s->renderer != NULL;
}

static void surf_clear(Surf *s)
{
    SDL_SetRenderDrawColor(s->renderer, 255, 0, 255, 255);
    SDL_RenderClear(s->renderer);
}

static void surf_close(Surf *s)
{
    SDL_DestroyRenderer(s->renderer);
    SDL_FreeSurface(s->surface);
}

static uint32_t at(const Surf *s, int x, int y)
{
    if (x < 0 || y < 0 || x >= SIDE || y >= SIDE) {
        return SENTINEL;
    }
    return ((const Uint32 *)s->surface->pixels)[y * SIDE + x] & 0xffffffu;
}

static int ink_of(const Surf *s)
{
    int ink = 0;
    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            ink += at(s, x, y) != SENTINEL ? 1 : 0;
        }
    }
    return ink;
}

/* Where the pixel cell (x, y) goes when the picture is turned `quarters` clockwise about the corner (px, py): worked out here from the geometry, not from tumble.c. */
static void turned_cell(int quarters, int px, int py, int x, int y, int *ox, int *oy)
{
    const int dx = x - px;
    const int dy = y - py;
    switch (quarters & 3) {
    case 1:
        *ox = px - dy - 1;
        *oy = py + dx;
        break;
    case 2:
        *ox = px - dx - 1;
        *oy = py - dy - 1;
        break;
    case 3:
        *ox = px + dy;
        *oy = py - dx - 1;
        break;
    default:
        *ox = x;
        *oy = y;
        break;
    }
}

/* True when `turned` is `upright` turned `quarters` clockwise about (px, py): every pixel on its cell, in its colour, and not one more. */
static bool is_the_turn_of(const Surf *upright, const Surf *turned, int px, int py, int quarters)
{
    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            if (at(upright, x, y) == SENTINEL) {
                continue;
            }
            int ox;
            int oy;
            turned_cell(quarters, px, py, x, y, &ox, &oy);
            if (at(turned, ox, oy) != at(upright, x, y)) {
                return false;
            }
        }
    }
    return ink_of(upright) == ink_of(turned) && ink_of(upright) > 20;
}

static void test_a_quarter_turn_moves_whole_pixels_onto_whole_pixels(void)
{
    CHECK(!tumble_active());
    const SDL_Rect same = tumble_rect((SDL_Rect){ 5, 6, 7, 8 });
    CHECK(same.x == 5 && same.y == 6 && same.w == 7 && same.h == 8);                  /* no turn in force: nothing moves */
    for (int quarters = 0; quarters < 8; quarters++) {                                /* (4 and up wrap round) */
        tumble_begin(50, 60, quarters);
        CHECK(tumble_active());
        const SDL_Rect run = tumble_rect((SDL_Rect){ 55, 62, 3, 1 });
        const int turns = quarters & 3;
        CHECK((turns % 2 == 1) ? (run.w == 1 && run.h == 3) : (run.w == 3 && run.h == 1));          /* a turn on its side stands a run on end */
        for (int i = 0; i < 3; i++) {                                                 /* each cell of the run goes where the geometry says */
            int ox;
            int oy;
            turned_cell(turns, 50, 60, 55 + i, 62, &ox, &oy);
            CHECK(ox >= run.x && ox < run.x + run.w && oy >= run.y && oy < run.y + run.h);
        }
        tumble_end();
        CHECK(!tumble_active());
    }
}

static void test_the_quarters_a_flung_creature_has_made_follow_its_flight_and_its_direction(void)
{
    CHECK(tumble_quarters(0.0f, 1.0f) == 0 && tumble_quarters(0.0f, -1.0f) == 0);
    CHECK(tumble_quarters(1.5f / FLING_TUMBLE_RATE, 1.0f) == 1);                      /* thrown right: it turns clockwise... */
    CHECK(tumble_quarters(2.5f / FLING_TUMBLE_RATE, 1.0f) == 2);
    CHECK(tumble_quarters(3.5f / FLING_TUMBLE_RATE, 1.0f) == 3);
    CHECK(tumble_quarters(4.5f / FLING_TUMBLE_RATE, 1.0f) == 0);                      /* ...a full turn comes round to the start */
    CHECK(tumble_quarters(1.5f / FLING_TUMBLE_RATE, -1.0f) == 3);                     /* thrown left: anticlockwise */
    CHECK(tumble_quarters(2.5f / FLING_TUMBLE_RATE, -1.0f) == 2);
    CHECK(tumble_quarters(4.5f / FLING_TUMBLE_RATE, -1.0f) == 0);
}

/* Draws the six flung creatures upright through their own painters, then each under every turn: it must be the same picture, turned. */
static void test_every_painter_of_a_thrown_enemy_obeys_the_turn_pixel_for_pixel(void)
{
    Surf upright = { 0 };
    Surf turned = { 0 };
    CHECK(surf_open(&upright) && surf_open(&turned));
    Trundler soldier = { .active = true, .state = TRUNDLER_FLUNG, .facing = 1, .coat = 1, .timer = 0.4f };
    Grunt grunt = { .active = true, .state = GRUNT_FLUNG, .facing = -1, .colour = 2, .timer = 0.4f };
    Crusher crusher = { .active = true, .state = CRUSHER_FLUNG, .facing = 1, .hp = 1, .timer = 0.4f };
    Jumper clown = { .active = true, .state = JUMPER_KNOCKED, .colour = 1, .timer = 0.4f };
    Chugger engine = { .active = true, .state = CHUGGER_DOWN, .facing = 1, .timer = 0.4f };
    Sniper cookie = { .active = true, .state = SNIPER_FLUNG, .facing = 1, .timer = 0.4f };
    for (int which = 0; which < 6; which++) {
        for (int quarters = 1; quarters < 4; quarters++) {
            surf_clear(&upright);
            surf_clear(&turned);
            for (int pass = 0; pass < 2; pass++) {
                Surf *target = pass == 0 ? &upright : &turned;
                if (pass == 1) {
                    tumble_begin(PIVOT_X, PIVOT_Y, quarters);
                }
                switch (which) {
                case 0:
                    draw_trundler_at(target->renderer, &soldier, FEET_X, FEET_Y);
                    break;
                case 1:
                    draw_grunt_at(target->renderer, &grunt, FEET_X, FEET_Y);
                    break;
                case 2:
                    draw_crusher_at(target->renderer, &crusher, FEET_X, FEET_Y);
                    break;
                case 3:
                    draw_jumper_at(target->renderer, &clown, FEET_X, FEET_Y);
                    break;
                case 4:
                    draw_chugger_at(target->renderer, &engine, FEET_X, FEET_Y);
                    break;
                default:
                    draw_sniper_at(target->renderer, &cookie, FEET_X, FEET_Y);
                    break;
                }
                tumble_end();
            }
            CHECK(is_the_turn_of(&upright, &turned, PIVOT_X, PIVOT_Y, quarters));
        }
    }
    surf_close(&upright);
    surf_close(&turned);
}

/* A game with one creature of each of the six in the air, drawn by the real drawing loops at two moments a quarter turn apart. */
static void put_the_six_in_the_air(Game *game, float seconds)
{
    memset(game, 0, sizeof *game);
    const Vec2 feet = { 100.0f, 140.0f };
    (void)trundlers_add(&game->workshop.trundlers, feet, FACING_RIGHT, 3u);
    (void)grunts_add(&game->grunts, feet, FACING_RIGHT, 3u);
    (void)crushers_add(&game->crushers, feet, FACING_RIGHT);
    (void)jumpers_add(&game->workshop.jumpers, feet, 3u);
    (void)chuggers_add(&game->workshop.chuggers, feet.x, feet.y, FACING_RIGHT, 3u);
    (void)snipers_add(&game->snipers, feet, FACING_RIGHT, 3u);
    Trundler *soldier = &game->workshop.trundlers.items[0];
    soldier->state = TRUNDLER_FLUNG;
    soldier->timer = seconds;
    soldier->body.vel.x = 50.0f;
    Grunt *grunt = &game->grunts.items[0];
    grunt->state = GRUNT_FLUNG;
    grunt->timer = seconds;
    grunt->body.vel.x = 50.0f;
    Crusher *crusher = &game->crushers.items[0];
    crusher->state = CRUSHER_FLUNG;
    crusher->timer = seconds;
    crusher->body.vel.x = 50.0f;
    Jumper *clown = &game->workshop.jumpers.items[0];
    clown->state = JUMPER_KNOCKED;
    clown->timer = seconds;
    clown->fly.vel.x = 50.0f;
    Chugger *engine = &game->workshop.chuggers.items[0];
    engine->state = CHUGGER_DOWN;
    engine->timer = seconds;
    engine->body.vel.x = 50.0f;
    Sniper *cookie = &game->snipers.items[0];
    cookie->state = SNIPER_FLUNG;
    cookie->timer = seconds;
    cookie->fly = (Body){ .pos = { feet.x - SNIPER_WIDTH / 2.0f, feet.y - SNIPER_HEIGHT }, .size = { SNIPER_WIDTH, SNIPER_HEIGHT }, .vel = { 50.0f, -100.0f } };
}

static void test_every_drawing_loop_spins_what_has_been_thrown(void)
{
    static Game game;
    Surf first = { 0 };
    Surf second = { 0 };
    CHECK(surf_open(&first) && surf_open(&second));
    for (int which = 0; which < 6; which++) {
        for (int turn = 0; turn < 4; turn++) {                                       /* from each quarter into the next, and round the full turn */
            const float a = ((float)(8 + turn) + 0.5f) / FLING_TUMBLE_RATE;         /* mid-quarter: far from the edge of one */
            const float b = ((float)(9 + turn) + 0.5f) / FLING_TUMBLE_RATE;
            int pivot_x = FEET_X;
            int pivot_y = 0;
            surf_clear(&first);
            surf_clear(&second);
            for (int pass = 0; pass < 2; pass++) {
                put_the_six_in_the_air(&game, pass == 0 ? a : b);
                Surf *target = pass == 0 ? &first : &second;
                switch (which) {
                case 0:
                    draw_trundlers(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.workshop.trundlers.items[0].body.pos.y + game.workshop.trundlers.items[0].body.size.y / 2.0f);
                    pivot_x = to_pixel(game.workshop.trundlers.items[0].body.pos.x + game.workshop.trundlers.items[0].body.size.x / 2.0f);
                    break;
                case 1:
                    draw_grunts(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.grunts.items[0].body.pos.y + game.grunts.items[0].body.size.y / 2.0f);
                    pivot_x = to_pixel(game.grunts.items[0].body.pos.x + game.grunts.items[0].body.size.x / 2.0f);
                    break;
                case 2:
                    draw_crushers(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.crushers.items[0].body.pos.y + game.crushers.items[0].body.size.y / 2.0f);
                    pivot_x = to_pixel(game.crushers.items[0].body.pos.x + game.crushers.items[0].body.size.x / 2.0f);
                    break;
                case 3:
                    draw_jumpers(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.workshop.jumpers.items[0].feet.y - (JUMPER_BOX_HEIGHT + JUMPER_REACH_PX) / 2.0f);
                    pivot_x = to_pixel(game.workshop.jumpers.items[0].feet.x);
                    break;
                case 4:
                    draw_chuggers(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.workshop.chuggers.items[0].body.pos.y + game.workshop.chuggers.items[0].body.size.y / 2.0f);
                    pivot_x = to_pixel(game.workshop.chuggers.items[0].body.pos.x + game.workshop.chuggers.items[0].body.size.x / 2.0f);
                    break;
                default:
                    draw_snipers(target->renderer, NULL, &game, 0, SIDE);
                    pivot_y = to_pixel(game.snipers.items[0].fly.pos.y + SNIPER_HEIGHT / 2.0f);
                    pivot_x = to_pixel(game.snipers.items[0].feet.x);
                    break;
                }
            }
            CHECK(is_the_turn_of(&first, &second, pivot_x, pivot_y, 1));              /* one quarter later it is the same picture turned a quarter */
        }
    }
    surf_close(&first);
    surf_close(&second);
}

void test_the_tumble_drawn(void)
{
    test_a_quarter_turn_moves_whole_pixels_onto_whole_pixels();
    test_the_quarters_a_flung_creature_has_made_follow_its_flight_and_its_direction();
    test_every_painter_of_a_thrown_enemy_obeys_the_turn_pixel_for_pixel();
    test_every_drawing_loop_spins_what_has_been_thrown();
}
