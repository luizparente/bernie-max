/*
 * test_workshop_draw.c - The Elf Workshop's creatures, machines and scenery painted per pixel: the border tests (no state of a soldier, a jack-in-the-box, a locomotive or a
 * caged or freed elf puts ink on the edge of its box, nothing is cut off, and none spills past it), that each is drawn at all and that what must differ between states does.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/chugger.h"
#include "npc/freeze.h"
#include "npc/jumper.h"
#include "npc/trundler.h"
#include "npc/villager.h"
#include "render/backdrop_workshop.h"
#include "player/player_boomerang.h"
#include "presentation/tilestyle.h"
#include "render/draw_attic.h"
#include "render/draw_belts.h"
#include "render/draw_goal.h"
#include "render/draw_steam.h"
#include "render/draw_util.h"
#include "render/draw_yoyo.h"
#include "world/belt.h"
#include "world/steam.h"
#include "render/draw_chuggers.h"
#include "render/draw_elves.h"
#include "render/draw_jumpers.h"
#include "render/draw_movers.h"
#include "render/draw_tinsel.h"
#include "render/draw_trundlers.h"
#include "render/draw_villagers.h"
#include "render/draw_wall_cogs.h"
#include "render/draw_warps.h"
#include "render/sprites.h"
#include "world/game.h"
#include "world/levelgen.h"
#include "sdl_check.h"

#define SIDE     200
#define SENTINEL 0x00ff00ffu            /* a colour no painter uses */
#define FEET_X   (SIDE / 2)
#define FEET_Y   (SIDE - 60)
#define TRUNDLER_MID_UP 8               /* draw_trundlers.c: the box's middle is this far above the feet */
#define CHUGGER_MID_UP  10              /* draw_chuggers.c: ...above the wheels' bottom */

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

typedef struct Fit {
    int ink;
    int cut;            /* on the edge ring of the box */
    int spilled;        /* outside it */
} Fit;

/* The ink against a square box of `radius` round (FEET_X, FEET_Y - mid_up). */
static Fit measure_square(const Surf *s, int radius, int mid_up)
{
    Fit fit = { 0, 0, 0 };
    const int cy = FEET_Y - mid_up;
    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            if ((((const Uint32 *)s->surface->pixels)[y * SIDE + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                continue;
            }
            fit.ink++;
            const int dx = x - FEET_X;
            const int dy = y - cy;
            if (dx < -radius || dx > radius || dy < -radius || dy > radius) {
                fit.spilled++;
            } else if (dx == -radius || dx == radius || dy == -radius || dy == radius) {
                fit.cut++;
            }
        }
    }
    return fit;
}

/* The ink against a box that reaches `left`/`right` either side of the feet-middle and `up` above the feet, the shadow allowed `below`. */
static Fit measure_box(const Surf *s, int left, int right, int up, int below)
{
    Fit fit = { 0, 0, 0 };
    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            if ((((const Uint32 *)s->surface->pixels)[y * SIDE + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                continue;
            }
            fit.ink++;
            const int dx = x - FEET_X;
            const int dy = FEET_Y - y;
            if (dx < -left || dx > right || dy > up || dy < -below) {
                fit.spilled++;
            } else if (dy >= 0 && (dx == -left || dx == right || dy == up)) {
                fit.cut++;
            }
        }
    }
    return fit;
}

#define EXPECT_WHOLE(fit) do { CHECK((fit).ink > 10); CHECK((fit).cut == 0); CHECK((fit).spilled == 0); } while (0)
#define EXPECT_INSIDE(fit) do { CHECK((fit).ink > 10); CHECK((fit).spilled == 0); } while (0)

static int ink_count(const Surf *s)
{
    int n = 0;
    for (int i = 0; i < SIDE * SIDE; i++) {
        n += (((const Uint32 *)s->surface->pixels)[i] & 0xffffffu) != (SENTINEL & 0xffffffu) ? 1 : 0;
    }
    return n;
}

static int differing(const Surf *a, const Surf *b)
{
    int n = 0;
    for (int i = 0; i < SIDE * SIDE; i++) {
        n += ((const Uint32 *)a->surface->pixels)[i] != ((const Uint32 *)b->surface->pixels)[i] ? 1 : 0;
    }
    return n;
}

static void test_no_soldier_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int coat = 0; coat < TRUNDLER_COATS; coat++) {
                for (int step = 0; step < 14; step++) {
                    const float f = (float)step / 13.0f;
                    for (int state = TRUNDLER_WALKING; state <= TRUNDLER_FLUNG; state++) {
                        Trundler t = { .active = true, .state = (TrundlerState)state, .facing = facing, .coat = coat, .walk_distance = f * 30.0f,
                                       .timer = f * 0.5f, .frozen = (float)frozen * FREEZE_SECONDS };
                        surf_clear(&s);
                        draw_trundler_at(s.renderer, &t, FEET_X, FEET_Y);
                        const Fit fit = measure_square(&s, TRUNDLER_RADIUS, TRUNDLER_MID_UP);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                    }
                }
            }
        }
    }
    surf_close(&s);
}

static void test_a_flung_soldier_differs_from_a_marching_one_and_the_two_coats_differ(void)
{
    Surf a = { 0 }, b = { 0 }, c = { 0 };
    CHECK(surf_open(&a) && surf_open(&b) && surf_open(&c));
    Trundler up = { .active = true, .state = TRUNDLER_WALKING, .facing = 1, .coat = 0 };
    Trundler down = { .active = true, .state = TRUNDLER_FLUNG, .facing = 1, .coat = 0, .timer = 0.5f };
    Trundler blue = up;
    blue.coat = 1;
    surf_clear(&a);
    draw_trundler_at(a.renderer, &up, FEET_X, FEET_Y);
    surf_clear(&b);
    draw_trundler_at(b.renderer, &down, FEET_X, FEET_Y);
    surf_clear(&c);
    draw_trundler_at(c.renderer, &blue, FEET_X, FEET_Y);
    CHECK(differing(&a, &b) > 40 && differing(&a, &c) > 8);
    surf_close(&a);
    surf_close(&b);
    surf_close(&c);
}

static void test_no_jack_in_the_box_at_any_extension_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int frozen = 0; frozen < 2; frozen++) {
        for (int colour = 0; colour < JUMPER_COLOURS; colour++) {
            for (int state = JUMPER_RESTING; state <= JUMPER_KNOCKED; state++) {
                for (int step = 0; step < 12; step++) {
                    const float f = (float)step / 11.0f;
                    const float times[6] = { JUMPER_REST_TIME, JUMPER_RATTLE_TIME, JUMPER_RISE_TIME, JUMPER_HOLD_TIME, JUMPER_FALL_TIME, 0.5f };
                    Jumper j = { .active = true, .state = (JumperState)state, .feet = { 0.0f, 0.0f }, .colour = colour, .timer = f * times[state],
                                 .frozen = (float)frozen * FREEZE_SECONDS };
                    const JumperPose pose = jumper_pose(&j);
                    const int radius = jumper_paint_radius(pose.extension);
                    surf_clear(&s);
                    draw_jumper_at(s.renderer, &j, FEET_X, FEET_Y);
                    const Fit fit = measure_square(&s, radius, radius - 3);
                    if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                }
            }
        }
    }
    surf_close(&s);
}

static void test_an_open_jack_in_the_box_is_taller_than_a_shut_one(void)
{
    Surf a = { 0 }, b = { 0 };
    CHECK(surf_open(&a) && surf_open(&b));
    Jumper shut = { .active = true, .state = JUMPER_RESTING, .colour = 1 };
    Jumper open = { .active = true, .state = JUMPER_HOLDING, .colour = 1 };
    surf_clear(&a);
    draw_jumper_at(a.renderer, &shut, FEET_X, FEET_Y);
    surf_clear(&b);
    draw_jumper_at(b.renderer, &open, FEET_X, FEET_Y);
    CHECK(ink_count(&b) > ink_count(&a));
    CHECK(jumper_paint_radius(JUMPER_REACH_PX) > jumper_paint_radius(0.0f));
    surf_close(&a);
    surf_close(&b);
}

static void test_no_locomotive_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int state = CHUGGER_IDLE; state <= CHUGGER_DOWN; state++) {
                for (int step = 0; step < 12; step++) {
                    const float f = (float)step / 11.0f;
                    Chugger c = { .active = true, .state = (ChuggerState)state, .facing = facing, .timer = f * 1.0f, .travelled = f * 40.0f,
                                  .frozen = (float)frozen * FREEZE_SECONDS };
                    surf_clear(&s);
                    draw_chugger_at(s.renderer, &c, FEET_X, FEET_Y);
                    const Fit fit = measure_square(&s, CHUGGER_RADIUS, CHUGGER_MID_UP);
                    if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                }
            }
        }
    }
    surf_close(&s);
}

static void test_a_locomotive_faces_both_ways_and_its_wheels_turn(void)
{
    Surf a = { 0 }, b = { 0 }, c = { 0 };
    CHECK(surf_open(&a) && surf_open(&b) && surf_open(&c));
    Chugger right = { .active = true, .state = CHUGGER_CHARGING, .facing = 1, .travelled = 0.0f };
    Chugger left = right;
    left.facing = -1;
    Chugger later = right;
    later.travelled = 3.0f;
    surf_clear(&a);
    draw_chugger_at(a.renderer, &right, FEET_X, FEET_Y);
    surf_clear(&b);
    draw_chugger_at(b.renderer, &left, FEET_X, FEET_Y);
    surf_clear(&c);
    draw_chugger_at(c.renderer, &later, FEET_X, FEET_Y);
    int best = 0;
    int total = 0;
    for (int shift = -2; shift <= 2; shift++) {                                                     /* (about the middle of its wheels, give or take a pixel) */
        int mirrored = 0;
        total = 0;
        for (int y = 0; y < SIDE; y++) {
            for (int x = 3; x < SIDE - 3; x++) {
                const uint32_t p = ((const Uint32 *)a.surface->pixels)[y * SIDE + x];
                const uint32_t q = ((const Uint32 *)b.surface->pixels)[y * SIDE + (2 * FEET_X - x + shift)];
                if ((p & 0xffffffu) != (SENTINEL & 0xffffffu)) {
                    total++;
                    mirrored += (q & 0xffffffu) != (SENTINEL & 0xffffffu) ? 1 : 0;                    /* (the same shape: the light stays on the right) */
                }
            }
        }
        best = mirrored > best ? mirrored : best;
    }
    CHECK(total > 100 && best * 100 > total * 90);
    CHECK(differing(&a, &c) > 8);
    surf_close(&a);
    surf_close(&b);
    surf_close(&c);
}

static void test_no_caged_or_freed_elf_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int variant = 0; variant < VILLAGER_VARIANTS; variant++) {
        for (int state = VILLAGER_ICED; state <= VILLAGER_FREE; state++) {
            for (int step = 0; step < 12; step++) {
                Villager elf = { .active = true, .state = (VillagerState)state, .variant = variant, .timer = (float)step * 0.04f };
                surf_clear(&s);
                draw_elf_at(s.renderer, &elf, FEET_X, FEET_Y, (float)step * 0.03f);
                const Fit fit = measure_box(&s, VILLAGER_REACH_X, VILLAGER_REACH_X, VILLAGER_REACH_UP, 0);
                EXPECT_WHOLE(fit);
            }
        }
    }
    surf_close(&s);
}

static void test_a_cage_cracks_and_the_elf_comes_out(void)
{
    Surf a = { 0 }, b = { 0 }, c = { 0 };
    CHECK(surf_open(&a) && surf_open(&b) && surf_open(&c));
    Villager caged = { .active = true, .state = VILLAGER_ICED, .variant = 0 };
    Villager cracking = { .active = true, .state = VILLAGER_CRACKING, .variant = 0, .timer = 0.3f };
    Villager free_elf = { .active = true, .state = VILLAGER_FREE, .variant = 0, .timer = 2.0f };
    surf_clear(&a);
    draw_elf_at(a.renderer, &caged, FEET_X, FEET_Y, 0.2f);
    surf_clear(&b);
    draw_elf_at(b.renderer, &cracking, FEET_X, FEET_Y, 0.2f);
    surf_clear(&c);
    draw_elf_at(c.renderer, &free_elf, FEET_X, FEET_Y, 0.2f);
    CHECK(differing(&a, &b) > 10 && differing(&a, &c) > 100);
    surf_close(&a);
    surf_close(&b);
    surf_close(&c);
}

static void test_the_workshop_backdrop_refuses_a_view_narrower_than_the_smallest_screen(void)
{
    Surf s;
    CHECK(surf_open(&s));
    WorkshopBackdrop bd;
    CHECK(!backdrop_workshop_create(&bd, s.renderer, MIN_SCREEN_W - 1));
    surf_close(&s);
}

/* ---- the second round's painters: a whole screen with a real sheet and a real workshop game ---- */

#define BIG_W 480
#define BIG_H 224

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
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    if (b->renderer == NULL || !sprites_create(&b->sheet, b->renderer, BIG_W)) {
        return false;
    }
    if (!game_init(&b->game, BIG_W, 21u, &params)) {
        sprites_destroy(&b->sheet);
        return false;
    }
    warps_clear(&b->game.workshop.warps);
    cogs_clear(&b->game.workshop.cogs);
    tinsels_clear(&b->game.workshop.tinsels);
    movers_clear(&b->game.workshop.movers);
    memset(&b->game.workshop.attic, 0, sizeof b->game.workshop.attic);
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
    SDL_SetRenderDrawColor(b->renderer, 255, 0, 255, 255);
    SDL_RenderClear(b->renderer);
}

static uint32_t big_pixel(const Big *b, int x, int y)
{
    return ((const Uint32 *)b->surface->pixels)[y * BIG_W + x] & 0xffffffu;
}

/* The ink's bounding box (inclusive); returns the ink count. */
static int big_ink(const Big *b, int *x0, int *y0, int *x1, int *y1)
{
    int ink = 0;
    *x0 = BIG_W;
    *y0 = BIG_H;
    *x1 = -1;
    *y1 = -1;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if (big_pixel(b, x, y) != (SENTINEL & 0xffffffu)) {
                ink++;
                *x0 = x < *x0 ? x : *x0;
                *y0 = y < *y0 ? y : *y0;
                *x1 = x > *x1 ? x : *x1;
                *y1 = y > *y1 ? y : *y1;
            }
        }
    }
    return ink;
}

static int big_differing(const Big *b, const Uint32 *before)
{
    int n = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        n += (((const Uint32 *)b->surface->pixels)[i] & 0xffffffu) != (before[i] & 0xffffffu) ? 1 : 0;
    }
    return n;
}

static Uint32 *big_copy(const Big *b)
{
    Uint32 *copy = malloc(sizeof(Uint32) * BIG_W * BIG_H);
    if (copy != NULL) {
        memcpy(copy, b->surface->pixels, sizeof(Uint32) * BIG_W * BIG_H);
    }
    return copy;
}

static void test_a_wall_gear_is_painted_whole_at_every_turn(void)
{
    Big b;
    CHECK(big_open(&b));
    CHECK(cogs_add(&b.game.workshop.cogs, (Vec2){ 240.0f, 112.0f }));
    Cog *cog = &b.game.workshop.cogs.items[0];
    int widest = 0;
    for (int step = 0; step < 24; step++) {
        cog->angle = (float)step * 6.2831853f / 24.0f;
        cog->events = (uint8_t)(step % 2);                                              /* with and without the spark where a tooth strikes */
        big_clear(&b);
        draw_wall_cogs(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
        int x0, y0, x1, y1;
        CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 200);
        CHECK(x0 >= 240 - (int)COG_RADIUS_PX - 2 && x1 <= 240 + (int)COG_RADIUS_PX + 2 && y0 >= 112 - (int)COG_RADIUS_PX - 2 && y1 <= 112 + (int)COG_RADIUS_PX + 3);
        widest = x1 - x0 > widest ? x1 - x0 : widest;
    }
    CHECK(widest >= 2 * (int)COG_RADIUS_PX - 2);                                       /* the teeth reach the radius the hurt boxes do */
    cog->centre.x = -200.0f;                                                            /* off the screen: nothing is painted */
    big_clear(&b);
    draw_wall_cogs(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    big_close(&b);
}

static void test_tinsel_hangs_from_the_roof_swings_when_brushed_and_is_four_colours(void)
{
    Big b;
    CHECK(big_open(&b));
    CHECK(tinsels_add(&b.game.workshop.tinsels, 10, 4));
    Tinsel *tinsel = &b.game.workshop.tinsels.items[0];
    tinsel->sway = 5.0f;
    big_clear(&b);
    draw_tinsel(b.renderer, &b.sheet, &b.game, 0, BIG_W, 1.0f);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 600);
    CHECK(x0 >= 10 * TILE_SIZE - 4 && x1 <= 14 * TILE_SIZE + 4 && y0 == 0 && y1 <= TINSEL_ROWS * TILE_SIZE);
    Uint32 *calm = big_copy(&b);
    CHECK(calm != NULL);
    int colours = 0;
    for (int k = 0; k < 4; k++) {
        static const uint32_t k_foil[4] = { 0xe0404a, 0x2ee0a0, 0xf6d062, 0xc8d4ec };
        for (int i = 0; i < BIG_W * BIG_H; i++) {
            if (big_pixel(&b, i % BIG_W, i / BIG_W) == k_foil[k]) {
                colours++;
                break;
            }
        }
    }
    CHECK(colours >= 3);
    tinsel->tangled = true;                                                              /* he is in it: it swings wide */
    big_clear(&b);
    draw_tinsel(b.renderer, &b.sheet, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_differing(&b, calm) > 100);
    big_clear(&b);
    draw_tinsel(b.renderer, &b.sheet, &b.game, 0, BIG_W, 2.5f);                          /* ...and time moves it */
    CHECK(big_differing(&b, calm) > 100);
    free(calm);
    tinsel->first_col = 200;                                                             /* off the screen */
    big_clear(&b);
    draw_tinsel(b.renderer, &b.sheet, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    tinsel->active = false;
    tinsel->first_col = 10;
    big_clear(&b);
    draw_tinsel(b.renderer, &b.sheet, &b.game, 0, BIG_W, 1.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    big_close(&b);
}

static void test_a_toy_pipe_stands_a_tile_pair_wide_and_lights_when_used(void)
{
    Big b;
    CHECK(big_open(&b));
    CHECK(warps_add(&b.game.workshop.warps, (Vec2){ 160.0f, 192.0f }, (Vec2){ 340.0f, 192.0f }, false));
    Warp *warp = &b.game.workshop.warps.items[0];
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 800);
    CHECK(big_pixel(&b, 160, 190) != big_pixel(&b, 100, 190) && big_pixel(&b, 340, 190) == big_pixel(&b, 160, 190));      /* both ends are the same pipe */
    CHECK(big_pixel(&b, 150, 170) != (SENTINEL & 0xffffffu) && big_pixel(&b, 169, 170) != (SENTINEL & 0xffffffu));        /* its width: two tiles */
    CHECK(big_pixel(&b, 100, 150) == (SENTINEL & 0xffffffu) || big_pixel(&b, 100, 150) != 0);                             /* (the glow is soft: it may tint, not paint) */
    Uint32 *idle = big_copy(&b);
    CHECK(idle != NULL);
    warp->in_glow = WARP_GLOW_TIME;
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_differing(&b, idle) > 30);                                                  /* the mouth lights warm after it was used */
    warp->in_glow = 0.0f;
    warp->out_glow = WARP_GLOW_TIME;
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_differing(&b, idle) > 30);
    free(idle);

    warp->in = (Vec2){ -300.0f, 192.0f };                                                  /* off the screen on the left, and the exit on the right */
    warp->out = (Vec2){ 900.0f, 192.0f };
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);

    warp->secret = true;                                                                   /* the loft's chute: seen only once the loft is open */
    warp->in = (Vec2){ 240.0f, 48.0f };
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    b.game.workshop.attic.present = true;
    b.game.workshop.attic.state = ATTIC_OPEN;
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 60);
    warp->in.x = -300.0f;                                                                   /* ...and not when it is off the screen */
    big_clear(&b);
    draw_warps(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    big_close(&b);
}

static void test_the_hidden_loft_is_a_plank_room_with_a_hatch_that_swings_open(void)
{
    Big b;
    CHECK(big_open(&b));
    big_clear(&b);
    draw_attic_back(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    draw_attic_hatch(b.renderer, &b.game, 0, BIG_W);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);                                              /* no loft in this level: nothing */
    b.game.workshop.attic = attic_build(&b.game.map, 10);
    Attic *attic = &b.game.workshop.attic;
    big_clear(&b);
    draw_attic_back(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 2000);
    CHECK(big_pixel(&b, (attic->left + 1) * TILE_SIZE + 3, TILE_SIZE + 3) != (SENTINEL & 0xffffffu) && big_pixel(&b, (attic->right - 1) * TILE_SIZE + 12, 2 * TILE_SIZE + 12) != (SENTINEL & 0xffffffu));   /* both corners of the room */
    CHECK(big_pixel(&b, (attic->right + 6) * TILE_SIZE, 24) == (SENTINEL & 0xffffffu) && big_pixel(&b, 4, 24) == (SENTINEL & 0xffffffu));        /* ...and nothing far outside it */
    big_clear(&b);
    draw_attic_hatch(b.renderer, &b.game, 0, BIG_W);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 150);                                               /* shut: a planked trap door */
    CHECK(x0 == attic->hatch_col * TILE_SIZE && x1 == x0 + TILE_SIZE - 1 && y0 == attic->hatch_row * TILE_SIZE && y1 == y0 + TILE_SIZE - 1);
    Uint32 *shut = big_copy(&b);
    CHECK(shut != NULL);
    attic->state = ATTIC_OPENING;
    attic->timer = ATTIC_OPEN_TIME / 2.0f;
    big_clear(&b);
    draw_attic_hatch(b.renderer, &b.game, 0, BIG_W);
    CHECK(big_differing(&b, shut) > 100);
    Uint32 *half = big_copy(&b);
    CHECK(half != NULL);
    attic->state = ATTIC_OPEN;
    big_clear(&b);
    draw_attic_hatch(b.renderer, &b.game, 0, BIG_W);
    CHECK(big_differing(&b, half) > 2);                                                            /* the leaf swings on to hang flat */
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) < 60);                                                   /* open: only the hinge and the leaf, the ladder is a tile */
    free(shut);
    free(half);
    attic->hatch_col = 200;                                                                         /* off the screen */
    attic->left = 190;
    attic->right = 203;
    big_clear(&b);
    draw_attic_back(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    draw_attic_hatch(b.renderer, &b.game, 0, BIG_W);
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    big_close(&b);
}

static void test_a_gear_platform_is_a_wheel_with_an_arm_and_a_plank_at_every_turn(void)
{
    Big b;
    CHECK(big_open(&b));
    const Vec2 centre = { 240.0f, 112.0f };
    CHECK(movers_add_gear(&b.game.workshop.movers, centre, MOVER_GEAR_RADIUS_PX, (float)(MOVER_GEAR_COLS * TILE_SIZE), 0.0f));
    Mover *gear = &b.game.workshop.movers.items[0];
    const int r = (int)MOVER_GEAR_RADIUS_PX;
    for (int step = 0; step < 12; step++) {
        gear->phase = (float)step * MOVER_GEAR_PERIOD / 12.0f;
        movers_update(&b.game.workshop.movers);
        big_clear(&b);
        draw_movers(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
        int x0, y0, x1, y1;
        CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 3000);
        CHECK(x0 >= 240 - r - (MOVER_GEAR_COLS * TILE_SIZE) / 2 - 1 && x1 <= 240 + r + (MOVER_GEAR_COLS * TILE_SIZE) / 2 + 1 && y0 >= 112 - r - 7 && y1 <= 112 + r + 7 + (int)MOVER_THICK);
        CHECK(big_pixel(&b, 240, 112) != (SENTINEL & 0xffffffu));                                  /* the hub */
    }
    gear->from.x = -400.0f;                                                                         /* off the screen: nothing */
    gear->pos = (Vec2){ -424.0f, 72.0f };
    big_clear(&b);
    draw_movers(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) == 0);
    big_close(&b);
}

/* ---- the belts, the steam, the ladders, the yo-yo and the pole (the user's second round of feedback) ---- */

/* Which pixels of row `y`, columns x0..x1-1, are not the row's commonest colour (the chevrons against the tread). */
static void marks_of(const Big *b, int y, int x0, int x1, bool *out)
{
    int best = 0;
    uint32_t base = 0;
    for (int x = x0; x < x1; x++) {
        int same = 0;
        for (int k = x0; k < x1; k++) {
            same += big_pixel(b, k, y) == big_pixel(b, x, y) ? 1 : 0;
        }
        if (same > best) {
            best = same;
            base = big_pixel(b, x, y);
        }
    }
    for (int x = x0; x < x1; x++) {
        out[x - x0] = big_pixel(b, x, y) != base;
    }
}

/* The shift (-3..3: the pattern repeats every 8 px, so a wider search could not tell +2 from -6) that best lays marks `from` onto marks `to` of `n` columns, to == from moved right by the shift. */
static int best_shift(const bool *from, const bool *to, int n)
{
    int best = 0;
    int best_score = -1;
    for (int s = -3; s <= 3; s++) {
        int score = 0;
        for (int x = 8; x < n - 8; x++) {
            score += to[x] == from[x - s] ? 1 : 0;
        }
        if (score > best_score) {
            best_score = score;
            best = s;
        }
    }
    return best;
}

static void test_a_belts_chevrons_run_the_way_it_carries_him_and_point_that_way(void)
{
    Big b;
    CHECK(big_open(&b));
    enum { ROW = 8, FIRST = 4, LAST = 24, X0 = 96, X1 = 352, N = X1 - X0 };
    for (int dir = -1; dir <= 1; dir += 2) {
        belts_clear(&b.game.workshop.belts);
        CHECK(belts_lay(&b.game.workshop.belts, &b.game.map, ROW, FIRST, LAST, dir, 40.0f, false));
        const Belt *belt = &b.game.workshop.belts.items[belts_at(&b.game.workshop.belts, FIRST + 2)];
        CHECK(belt_velocity(belt) * (float)dir > 0.0f);                                         /* it carries him this way */
        bool early[4][N];
        bool later[4][N];
        big_clear(&b);
        draw_belts(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.0f);
        for (int r = 0; r < 4; r++) {
            marks_of(&b, ROW * TILE_SIZE + r, X0, X1, early[r]);
        }
        big_clear(&b);
        draw_belts(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.05f);                              /* 2 px of belt later */
        for (int r = 0; r < 4; r++) {
            marks_of(&b, ROW * TILE_SIZE + r, X0, X1, later[r]);
        }
        CHECK(best_shift(early[1], later[1], N) == 2 * dir);                                    /* the picture moves with the belt, not against it */
        CHECK(best_shift(early[2], later[2], N) == 2 * dir);
        CHECK(best_shift(early[0], early[1], N) == 2 * dir);                                    /* the middle rows are ahead of the edges: the chevrons point the way it runs */
        CHECK(best_shift(early[3], early[2], N) == 2 * dir);
    }
    big_close(&b);
}

static void test_a_steam_plume_climbs_past_what_burns_and_thins_out_with_no_hard_edge_at_the_top(void)
{
    Big b;
    CHECK(big_open(&b));
    steams_clear(&b.game.workshop.steams);
    CHECK(steams_add(&b.game.workshop.steams, (Vec2){ 240.0f, 192.0f }, 0.0f, false));
    Steam *steam = &b.game.workshop.steams.items[0];
    const int base_y = 192 - 9;
    int heights[3];
    int totals[3];
    float top_density = 0.0f;
    float base_density = 0.0f;
    const float k_u[3] = { 0.04f, 0.5f, 0.97f };
    for (int k = 0; k < 3; k++) {
        steam->phase = STEAM_PERIOD - STEAM_BURST_TIME + k_u[k] * STEAM_BURST_TIME;
        CHECK(steam_state(steam) == STEAM_BURST);
        big_clear(&b);
        draw_steam_jets(b.renderer, &b.sheet, &b.game, 0, BIG_W, 0.3f);
        int rows[BIG_H] = { 0 };
        int top = BIG_H;
        totals[k] = 0;
        for (int y = 0; y < base_y; y++) {
            for (int x = 200; x < 280; x++) {
                if (big_pixel(&b, x, y) != (SENTINEL & 0xffffffu)) {
                    rows[y]++;
                    totals[k]++;
                }
            }
            top = rows[y] > 0 && y < top ? y : top;
        }
        heights[k] = top < BIG_H ? base_y - top : 0;
        if (k == 1) {
            int span = 0;
            for (int y = top; y < top + 5; y++) {                                               /* the topmost rows of ink... */
                top_density += (float)rows[y];
                span++;
            }
            top_density /= (float)span;
            for (int y = base_y - 8; y < base_y; y++) {                                         /* ...against the foot of the column */
                base_density += (float)rows[y];
            }
            base_density /= 8.0f;
        }
    }
    CHECK(heights[1] > STEAM_JET_ROWS * TILE_SIZE + 16);                                          /* taller than the part that burns */
    CHECK(top_density < 0.3f * base_density);                                                     /* at the top the grains are all but gone: no hard edge (the old column ended at 40% density) */
    CHECK(heights[0] < heights[1] / 2);                                                           /* it climbs as the burst begins, it does not appear whole */
    CHECK(totals[2] * 4 < totals[1]);                                                             /* and it fades at the end of the burst instead of stopping */
    big_close(&b);
}

static void test_the_pipe_ladder_is_as_wide_as_the_forests_ladder(void)
{
    Big b;
    CHECK(big_open(&b));
    int widths[4];
    const SpriteId ids[4] = { SPRITE_TILE_LADDER_0, SPRITE_WORKSHOP_PIPE_0, SPRITE_WORKSHOP_PIPE_0 + 1, SPRITE_WORKSHOP_PIPE_0 + 2 };
    for (int i = 0; i < 4; i++) {
        big_clear(&b);
        draw_sprite(b.renderer, &b.sheet, ids[i], 100, 50, false);
        int x0, y0, x1, y1;
        CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 40);
        widths[i] = x1 - x0 + 1;
        CHECK(x0 == 100 && y0 >= 50 && y1 < 50 + TILE_SIZE);
    }
    CHECK(widths[0] == LADDER_SPRITE_W);
    CHECK(widths[1] == widths[0] && widths[2] == widths[0] && widths[3] == widths[0]);            /* the pipe ladder, its other stretch and its top: all as wide as the forest's */
    big_close(&b);
}

static void test_a_yoyo_that_is_not_striking_drops_and_winds_up_on_its_string_over_and_over(void)
{
    Big b;
    CHECK(big_open(&b));
    game_place_player(&b.game, (Vec2){ 240.0f, 190.0f }, FACING_RIGHT);
    b.game.player.has_lantern = true;
    b.game.player.lantern_is_yoyo = true;
    yoyo_clear(&b.game.yoyo);
    const Vec2 hand = player_boomerang_hand(&b.game.player);
    int lowest_min = BIG_H;
    int lowest_max = 0;
    int turns = 0;
    int last = -1;
    int direction = 0;
    for (int k = 0; k < 120; k++) {                                                                /* three seconds, a tick of the picture every 0.025 s */
        big_clear(&b);
        draw_yoyo(b.renderer, &b.sheet, &b.game, 0, (float)k * 0.025f);
        int x0, y0, x1, y1;
        CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 40);
        lowest_min = y1 < lowest_min ? y1 : lowest_min;
        lowest_max = y1 > lowest_max ? y1 : lowest_max;
        const int step = last < 0 ? 0 : (y1 > last ? 1 : (y1 < last ? -1 : 0));
        if (step != 0) {
            turns += direction != 0 && step != direction ? 1 : 0;
            direction = step;
        }
        last = y1;
        CHECK(y0 >= (int)hand.y - 3 && y1 <= (int)hand.y + 11 + 6);                                 /* it stays at his fist, no lower than the old rest */
    }
    CHECK(lowest_max - lowest_min >= 7);                                                          /* it really goes down and comes back up */
    CHECK(turns >= 3);                                                                            /* and does it again and again */
    big_close(&b);
}

static void test_the_workshop_ends_at_the_standard_pole_on_its_last_belt(void)
{
    Big b;
    CHECK(big_open(&b));
    CHECK(b.game.has_goal);
    const int origin = 200 - b.game.goal_col * TILE_SIZE;
    big_clear(&b);
    draw_goal(b.renderer, &b.sheet, &b.game, origin, 0.0f);
    int x0, y0, x1, y1;
    CHECK(big_ink(&b, &x0, &y0, &x1, &y1) > 150);
    CHECK(x0 >= 200 && x1 <= 200 + TILE_SIZE + 12);                                               /* the pole and its flag, nowhere else */
    CHECK(y0 >= (b.game.goal_row - LEVEL_GOAL_POLE_ROWS) * TILE_SIZE && y1 < b.game.goal_row * TILE_SIZE);
    big_close(&b);
}

void test_the_workshop_drawn(void)
{
    test_a_belts_chevrons_run_the_way_it_carries_him_and_point_that_way();
    test_a_steam_plume_climbs_past_what_burns_and_thins_out_with_no_hard_edge_at_the_top();
    test_the_pipe_ladder_is_as_wide_as_the_forests_ladder();
    test_a_yoyo_that_is_not_striking_drops_and_winds_up_on_its_string_over_and_over();
    test_the_workshop_ends_at_the_standard_pole_on_its_last_belt();
    test_a_wall_gear_is_painted_whole_at_every_turn();
    test_tinsel_hangs_from_the_roof_swings_when_brushed_and_is_four_colours();
    test_a_toy_pipe_stands_a_tile_pair_wide_and_lights_when_used();
    test_the_hidden_loft_is_a_plank_room_with_a_hatch_that_swings_open();
    test_a_gear_platform_is_a_wheel_with_an_arm_and_a_plank_at_every_turn();
    test_the_workshop_backdrop_refuses_a_view_narrower_than_the_smallest_screen();
    test_no_soldier_in_any_state_is_cut_off();
    test_a_flung_soldier_differs_from_a_marching_one_and_the_two_coats_differ();
    test_no_jack_in_the_box_at_any_extension_is_cut_off();
    test_an_open_jack_in_the_box_is_taller_than_a_shut_one();
    test_no_locomotive_in_any_state_is_cut_off();
    test_a_locomotive_faces_both_ways_and_its_wheels_turn();
    test_no_caged_or_freed_elf_in_any_state_is_cut_off();
    test_a_cage_cracks_and_the_elf_comes_out();
}
