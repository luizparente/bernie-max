/*
 * test_stables_draw.c - Reindeer Stables painted: the border tests of its creatures and calves (no state puts ink on the edge of a box: nothing is cut off, and none spills past it), the crows' horseshoe,
 * the rings and the Golden Reins drawn into a real level (the culling and the layers), the rotted boards, and that the whole stage paints without a hole.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "npc/brute.h"
#include "npc/crow.h"
#include "npc/freeze.h"
#include "npc/scarecrow.h"
#include "npc/villager.h"
#include "render/draw_brutes.h"
#include "render/draw_calves.h"
#include "render/draw_crows.h"
#include "render/draw_reins.h"
#include "render/draw_rings.h"
#include "render/draw_scarecrows.h"
#include "render/draw_stables_lamps.h"
#include "render/draw_slide_stables_gate.h"
#include "render/slide_view.h"
#include "world/slide_course.h"
#include "presentation/fx.h"
#include "render/render.h"
#include "render/stables_tiles.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/stage.h"

#define SIDE     160
#define SENTINEL 0x00ff00ffu
#define CX       (SIDE / 2)
#define CY       (SIDE / 2)

typedef struct Surf {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
} Surf;

static bool surf_open(Surf *s, int w, int h)
{
    s->surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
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
    int cut;
    int spilled;
} Fit;

/* The ink against a square box of reach `radius` about (cx, cy): on its edge = cut off, outside it = spilled. */
static Fit measure_square(const Surf *s, int cx, int cy, int radius)
{
    Fit fit = { 0, 0, 0 };
    for (int y = 0; y < s->surface->h; y++) {
        for (int x = 0; x < s->surface->w; x++) {
            if ((((const Uint32 *)s->surface->pixels)[y * s->surface->w + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                continue;
            }
            fit.ink++;
            const int dx = x - cx;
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

#define EXPECT_WHOLE(fit) do { CHECK((fit).ink > 10); CHECK((fit).cut == 0); CHECK((fit).spilled == 0); } while (0)
#define EXPECT_INSIDE(fit) do { CHECK((fit).ink > 10); CHECK((fit).spilled == 0); } while (0)

/* The creatures' boxes are squares of reach RADIUS about the middle of their bodies, which is MID_UP over the feet (draw_*.c). */
#define SCARECROW_MID_UP 17
#define BRUTE_MID_UP     20
#define CROW_MID_UP      0

static void test_no_scarecrow_crow_or_brute_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 8; step++) {
                const float f = (float)step / 7.0f;
                for (int variant = 0; variant < SCARECROW_VARIANTS; variant++) {
                    for (int state = SCARECROW_SHUFFLING; state <= SCARECROW_FLUNG; state++) {
                        Scarecrow scarecrow = { .active = true, .state = (ScarecrowState)state, .facing = facing, .variant = variant, .walk_distance = f * 40.0f,
                                                .timer = f * SCARECROW_TELEGRAPH_TIME, .frozen = (float)frozen * FREEZE_SECONDS };
                        scarecrow.body.vel.x = (float)facing * 60.0f * f;
                        surf_clear(&s);
                        draw_scarecrow_at(s.renderer, &scarecrow, CX, CY + SCARECROW_MID_UP);
                        const Fit fit = measure_square(&s, CX, CY, SCARECROW_RADIUS);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                    }
                }
                for (int state = CROW_PERCHED; state <= CROW_FLUNG; state++) {
                    for (int carrying = 0; carrying < 2; carrying++) {
                        Crow crow = { .active = true, .state = (CrowState)state, .facing = facing, .timer = f * CROW_RUFFLE_TIME, .flap = f * 2.0f, .carrying = carrying != 0,
                                      .frozen = (float)frozen * FREEZE_SECONDS, .perch = { 40.0f, 0.0f } };
                        surf_clear(&s);
                        draw_crow_at(s.renderer, &crow, CX, CY + CROW_MID_UP);
                        const Fit fit = measure_square(&s, CX, CY, CROW_RADIUS);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                    }
                }
                for (int state = BRUTE_PLODDING; state <= BRUTE_FLUNG; state++) {
                    for (int hurt = 0; hurt < 2; hurt++) {
                        Brute brute = { .active = true, .state = (BruteState)state, .facing = facing, .walk_distance = f * 40.0f, .timer = f * BRUTE_SWING_TIME,
                                        .hurt = (float)hurt * BRUTE_HURT_TIME, .frozen = (float)frozen * FREEZE_SECONDS };
                        surf_clear(&s);
                        draw_brute_at(s.renderer, &brute, CX, CY + BRUTE_MID_UP);
                        const Fit fit = measure_square(&s, CX, CY, BRUTE_RADIUS);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); }
                    }
                }
            }
        }
    }
    surf_clear(&s);
    draw_crow_shoe(s.renderer, CX, CY, 1.3f);                                           /* the falling horseshoe: a few pixels, inside the box */
    const Fit shoe = measure_square(&s, CX, CY, 8);
    CHECK(shoe.ink > 4 && shoe.spilled == 0);
    surf_close(&s);
}

static void test_no_calf_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    for (int variant = 0; variant < 3; variant++) {
        for (int step = 0; step < 10; step++) {
            for (int state = VILLAGER_ICED; state <= VILLAGER_FREE; state++) {
                VillagerField field;
                villagers_clear(&field);
                CHECK(villagers_add(&field, (Vec2){ 0.0f, 0.0f }, variant));
                Villager *v = &field.items[0];
                v->state = (VillagerState)state;
                v->timer = (float)step * 0.09f;
                surf_clear(&s);
                draw_calf_at(s.renderer, v, CX, CY + CALF_REACH_UP / 2, (float)step * 0.2f);
                Fit fit = { 0, 0, 0 };
                for (int y = 0; y < SIDE; y++) {
                    for (int x = 0; x < SIDE; x++) {
                        if ((((const Uint32 *)s.surface->pixels)[y * SIDE + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                            continue;
                        }
                        fit.ink++;
                        const int dx = x - CX;
                        const int up = (CY + CALF_REACH_UP / 2) - y;
                        if (dx < -CALF_REACH_X || dx > CALF_REACH_X || up > CALF_REACH_UP || up < -2) {
                            fit.spilled++;
                        } else if (dx == -CALF_REACH_X || dx == CALF_REACH_X || up == CALF_REACH_UP) {
                            fit.cut++;
                        }
                    }
                }
                EXPECT_WHOLE(fit);
            }
        }
    }
    surf_close(&s);
}

/* ---- in a real level ---- */

typedef struct Big {
    Surf surf;
    SpriteSheet sheet;
    Game game;
    bool open;
} Big;

#define BIG_W 480
#define BIG_H SCREEN_H
#define BASE_SURFACE_ROW_FOR_TEST (SCREEN_H / TILE_SIZE - 2)

static bool big_open(Big *b)
{
    memset(b, 0, sizeof *b);
    if (!surf_open(&b->surf, BIG_W, BIG_H) || !sprites_create(&b->sheet, b->surf.renderer, BIG_W)) {
        return false;
    }
    const StageList stages = stage_list();
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "reindeer-stables")), 7u)) {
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
    surf_close(&b->surf);
}

static int ink_of(const Surf *s)
{
    int n = 0;
    for (int i = 0; i < s->surface->w * s->surface->h; i++) {
        n += (((const Uint32 *)s->surface->pixels)[i] & 0xffffffu) != (SENTINEL & 0xffffffu) ? 1 : 0;
    }
    return n;
}

static void test_the_rings_the_reins_and_the_lasso_are_drawn_and_culled(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *g = &b.game;
    rings_clear(&g->stables.rings);
    CHECK(rings_add(&g->stables.rings, (Vec2){ 200.0f, 80.0f }, 194.0f, 176.0f));
    CHECK(rings_add(&g->stables.rings, (Vec2){ 9000.0f, 80.0f }, 8994.0f, 176.0f));      /* far off screen: culled */
    surf_clear(&b.surf);
    draw_rings(b.surf.renderer, &b.sheet, g, 0, BIG_W, 0.3f);
    const int at_rest = ink_of(&b.surf);
    CHECK(at_rest > 30);
    for (int x = 0; x < BIG_W; x++) {                                                    /* nothing was drawn for the far one: all the ink is near the first */
        for (int y = 0; y < BIG_H; y++) {
            if ((((const Uint32 *)b.surf.surface->pixels)[y * BIG_W + x] & 0xffffffu) != (SENTINEL & 0xffffffu)) {
                CHECK(x > 150 && x < 250);
            }
        }
    }
    /* Hooked: the rope runs from the ring to his hands, so there is more ink. */
    CHECK(rings_latch(&g->stables.rings, 0, (Vec2){ 160.0f, 150.0f }, (Vec2){ 0.0f, 0.0f }));
    surf_clear(&b.surf);
    draw_rings(b.surf.renderer, &b.sheet, g, 0, BIG_W, 0.3f);
    CHECK(ink_of(&b.surf) > at_rest);
    /* The Reins on their peg, in his hand, and the lasso in the air. */
    fire_lantern_pickup_set(&g->lantern_item, (Vec2){ 100.0f, 176.0f });
    g->lantern_item.reins = true;
    surf_clear(&b.surf);
    draw_reins_item(b.surf.renderer, &b.sheet, &g->lantern_item, 0, BIG_W, 0.2f);
    const int peg = ink_of(&b.surf);
    CHECK(peg > 40);
    surf_clear(&b.surf);
    draw_reins_item(b.surf.renderer, &b.sheet, &g->lantern_item, 5000, BIG_W, 0.2f);       /* off screen */
    CHECK(ink_of(&b.surf) == 0);
    g->lantern_item.active = false;
    surf_clear(&b.surf);
    draw_reins_item(b.surf.renderer, &b.sheet, &g->lantern_item, 0, BIG_W, 0.2f);          /* not there */
    CHECK(ink_of(&b.surf) == 0);
    g->player.has_lantern = true;
    g->player.lantern_is_reins = true;
    g->player.body.pos = (Vec2){ 200.0f, 150.0f };
    surf_clear(&b.surf);
    draw_held_reins(b.surf.renderer, &b.sheet, &g->player, 0, 0.2f, false);
    CHECK(ink_of(&b.surf) > 8);
    Uint32 *coil_pixels = malloc((size_t)b.surf.surface->w * (size_t)b.surf.surface->h * sizeof(Uint32));
    CHECK(coil_pixels != NULL);
    memcpy(coil_pixels, b.surf.surface->pixels, (size_t)b.surf.surface->w * (size_t)b.surf.surface->h * sizeof(Uint32));
    surf_clear(&b.surf);
    draw_held_reins(b.surf.renderer, &b.sheet, &g->player, 0, 0.2f, true);                  /* the lash is out: only the handle is in his fist, the coil has left his hip (the user, 2026-12-20) */
    int differing = 0;
    for (int i = 0; i < b.surf.surface->w * b.surf.surface->h; i++) {
        differing += ((const Uint32 *)b.surf.surface->pixels)[i] != coil_pixels[i] ? 1 : 0;
    }
    CHECK(differing > 20);                                                                  /* the coil's pixels are gone from the picture */
    CHECK(ink_of(&b.surf) > 8);                                                             /* ...but the handle is still in his fist */
    free(coil_pixels);
    g->player.lantern_is_reins = false;
    surf_clear(&b.surf);
    draw_held_reins(b.surf.renderer, &b.sheet, &g->player, 0, 0.2f, false);                /* something else in his hand */
    CHECK(ink_of(&b.surf) == 0);
    surf_clear(&b.surf);
    draw_lasso(b.surf.renderer, &b.sheet, g, 0, 0.2f);                                     /* no lasso in the air */
    CHECK(ink_of(&b.surf) == 0);
    CHECK(fireball_launch_kind(&g->fireball, (Vec2){ 220.0f, 150.0f }, 1, FIREBALL_LASSO));
    surf_clear(&b.surf);
    draw_lasso(b.surf.renderer, &b.sheet, g, 0, 0.2f);
    CHECK(ink_of(&b.surf) > 8);
    big_close(&b);
}

static void test_every_creature_and_calf_of_a_level_is_drawn_in_view_and_none_out_of_it(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *g = &b.game;
    scarecrows_clear(&g->stables.scarecrows);
    crows_clear(&g->stables.crows);
    brutes_clear(&g->stables.brutes);
    villagers_clear(&g->villagers);
    CHECK(scarecrows_add(&g->stables.scarecrows, (Vec2){ 100.0f, 176.0f }, FACING_LEFT, 1u));
    CHECK(crows_add(&g->stables.crows, (Vec2){ 200.0f, 100.0f }, FACING_LEFT));
    CHECK(brutes_add(&g->stables.brutes, (Vec2){ 300.0f, 176.0f }, FACING_RIGHT));
    CHECK(villagers_add(&g->villagers, (Vec2){ 400.0f, 176.0f }, 0));
    g->stables.crows.items[0].shoe_active = true;
    g->stables.crows.items[0].shoe = (Vec2){ 250.0f, 140.0f };
    surf_clear(&b.surf);
    draw_scarecrows(b.surf.renderer, &b.sheet, g, 0, BIG_W);
    const int scarecrow = ink_of(&b.surf);
    surf_clear(&b.surf);
    draw_crows(b.surf.renderer, &b.sheet, g, 0, BIG_W);
    const int crow = ink_of(&b.surf);
    surf_clear(&b.surf);
    draw_brutes(b.surf.renderer, &b.sheet, g, 0, BIG_W);
    const int brute = ink_of(&b.surf);
    surf_clear(&b.surf);
    draw_calves(b.surf.renderer, &b.sheet, g, 0, BIG_W, 0.4f);
    const int calf = ink_of(&b.surf);
    CHECK(scarecrow > 30 && crow > 30 && brute > 60 && calf > 100);
    surf_clear(&b.surf);                                                                  /* the same, the camera far away: nothing is painted */
    draw_scarecrows(b.surf.renderer, &b.sheet, g, -5000, BIG_W);
    draw_crows(b.surf.renderer, &b.sheet, g, -5000, BIG_W);
    draw_brutes(b.surf.renderer, &b.sheet, g, -5000, BIG_W);
    draw_calves(b.surf.renderer, &b.sheet, g, -5000, BIG_W, 0.4f);
    CHECK(ink_of(&b.surf) == 0);
    big_close(&b);
}

/* The whole stage painted along its length: the yard, the hall, the loft, the paddock, the pole; every frame is ink from side to side (no hole in the world). */
static void test_the_whole_stage_paints_along_its_length_with_no_hole_and_a_rotted_board_differs_from_a_sound_one(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *g = &b.game;
    Fx fx;
    fx_init(&fx, BIG_W, 1);
    const StablesLayout *lay = &g->stables.layout;
    const int marks[] = { 3, lay->hall_first - 6, lay->hall_first + 30, lay->loft_first + 4, lay->reins_col - 14, lay->paddock_first + 10, lay->exit_first - 20, g->goal_col - 8 };
    for (size_t i = 0; i < sizeof marks / sizeof marks[0]; i++) {
        g->camera.x = (float)(marks[i] * TILE_SIZE);
        game_place_player(g, (Vec2){ g->camera.x + 100.0f, 12.0f * TILE_SIZE }, FACING_RIGHT);
        SDL_SetRenderDrawColor(b.surf.renderer, 255, 0, 255, 255);
        SDL_RenderClear(b.surf.renderer);
        render_world(b.surf.renderer, &b.sheet, g, &fx);
        int empty_columns = 0;
        for (int x = 0; x < BIG_W; x++) {
            bool inked = false;
            for (int y = 0; y < BIG_H && !inked; y++) {
                inked = (((const Uint32 *)b.surf.surface->pixels)[y * BIG_W + x] & 0xffffffu) != (SENTINEL & 0xffffffu);
            }
            empty_columns += inked ? 0 : 1;
        }
        CHECK(empty_columns == 0);
    }
    /* A rotted board and a sound floor tile are different pictures: it reads as rotten before it falls. */
    int rotted_col = -1;
    int rotted_row = -1;
    for (int col = lay->hall_first; col < lay->paddock_first && rotted_col < 0; col++) {
        for (int row = 0; row < g->map.rows; row++) {
            if (tilemap_get(&g->map, col, row) == TILE_THIN_ICE) {
                rotted_col = col;
                rotted_row = row;
                break;
            }
        }
    }
    CHECK(rotted_col >= 0);
    const SpriteId rotten = stables_tile_sprite(&g->map, rotted_col, rotted_row);
    CHECK(rotten >= SPRITE_MINE_TIMBER_0 && rotten < SPRITE_MINE_TIMBER_0 + MINE_TIMBER_LOOKS);          /* the mine's crumbling timber (the user, 2026-12-20: "you must use the one you used for the mine") */
    const SpriteId sound = stables_tile_sprite(&g->map, 4, BASE_SURFACE_ROW_FOR_TEST);
    CHECK(sound < SPRITE_MINE_TIMBER_0 || sound >= SPRITE_MINE_TIMBER_0 + MINE_TIMBER_LOOKS);
    big_close(&b);
}

/* A ladder through the loft's deck is one ladder: the deck plank in its column is drawn as a rung, never as a plank that cuts it in two (the user, 2026-12-20: "ladders are broken with a hole in the middle"). */
static void test_a_ladder_through_the_loft_deck_is_one_ladder(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 8, 12));
    for (int row = 3; row <= 9; row++) {
        tilemap_set(&map, 3, row, TILE_LADDER);
    }
    tilemap_set(&map, 3, 6, TILE_SHELF);                       /* the deck plank in the ladder's column */
    tilemap_set(&map, 2, 6, TILE_SHELF);
    tilemap_set(&map, 4, 6, TILE_SHELF);
    for (int row = 4; row <= 9; row++) {
        const SpriteId id = stables_tile_sprite(&map, 3, row);
        CHECK(id >= SPRITE_TILE_LADDER_0 && id < SPRITE_TILE_LADDER_0 + LADDER_VARIANTS);       /* every rung, the plank's included */
    }
    CHECK(stables_tile_sprite(&map, 3, 3) == SPRITE_TILE_LADDER_TOP);
    const SpriteId beside = stables_tile_sprite(&map, 2, 6);
    CHECK(beside >= SPRITE_STABLES_BOARD_0 && beside < SPRITE_STABLES_BOARD_0 + STABLES_BOARD_PIECES);   /* the deck beside it is still a deck */
    tilemap_free(&map);
}

/* The lamp posts stand in the foreground, over whatever is there, and always on the floor (the user, 2026-12-20). */
static void test_the_lamp_posts_stand_on_the_floor_in_front_of_everything(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *g = &b.game;
    int lamps = 0;
    int first_col = -1;
    int first_row = -1;
    for (int segment = 0; segment * STABLES_LAMP_SPACING_COLS < g->map.cols; segment++) {
        int col;
        int row;
        if (!stables_lamp_in_segment(&g->map, segment, &col, &row)) {
            continue;
        }
        lamps++;
        CHECK(tilemap_get(&g->map, col, row) == TILE_GROUND && tilemap_get(&g->map, col - 1, row) == TILE_GROUND && tilemap_get(&g->map, col + 1, row) == TILE_GROUND);      /* a flat floor, never a pit or a rotted board */
        CHECK(!stables_column_is_indoors(col, g->map.cols));
        for (int r = 0; r < row; r++) {
            CHECK(tilemap_get(&g->map, col, r) != TILE_GROUND);                          /* the top of the ground, not a loft deck's */
        }
        if (first_col < 0) {
            first_col = col;
            first_row = row;
        }
    }
    CHECK(lamps >= 3);
    CHECK(first_col >= 0);
    const int origin = 40 - first_col * TILE_SIZE;                                       /* scroll so the first lamp stands at x = 40 + 8 */
    const int post_x = origin + first_col * TILE_SIZE + TILE_SIZE / 2;
    const int floor_y = first_row * TILE_SIZE;
    surf_clear(&b.surf);
    SDL_SetRenderDrawColor(b.surf.renderer, 10, 200, 30, 255);                            /* something already painted there, as Bernie would be */
    const SDL_Rect bernie = { post_x - 6, floor_y - 22, 12, 22 };
    SDL_RenderFillRect(b.surf.renderer, &bernie);
    draw_stables_lamps(b.surf.renderer, &b.sheet, g, origin, BIG_W);
    const Uint32 *px = (const Uint32 *)b.surf.surface->pixels;
    int over = 0;
    for (int y = bernie.y; y < bernie.y + bernie.h; y++) {
        for (int x = bernie.x; x < bernie.x + bernie.w; x++) {
            over += (px[y * BIG_W + x] & 0xffffffu) != 0x0ac81eu ? 1 : 0;                  /* the post painted over him */
        }
    }
    CHECK(over > 20);
    const int lantern_y = floor_y - STABLES_LAMP_TALL + 20, beside = post_x + 22 + 8;       /* the lantern hangs 22 px right of the post: its light round it, fading */
    CHECK((px[lantern_y * BIG_W + beside] & 0xffffffu) != (px[lantern_y * BIG_W + beside + 34] & 0xffffffu));
    CHECK((px[(floor_y - 1) * BIG_W + post_x] & 0xffffffu) != (SENTINEL & 0xffffffu));    /* its foot is in a drift on the floor's top... */
    for (int y = floor_y; y < floor_y + 4; y++) {                                          /* ...and what goes into the ground is covered by the snow, as a pine's trunk is: no iron, no ink under the floor line */
        for (int x = post_x - STABLES_LAMP_FOOT_HALF; x <= post_x + STABLES_LAMP_FOOT_HALF; x++) {
            const Uint32 c = px[y * BIG_W + x] & 0xffffffu;
            CHECK(c != 0x5a5a6cu && c != 0x9a9ab4u && c != 0x2a2a38u && c != 0x120a10u);
        }
    }
    for (int col = 0; col < g->map.cols; col++) {                                          /* breaking a present moves no lamp: they follow the ground only */
        for (int row = 0; row < g->map.rows; row++) {
            if (tilemap_get(&g->map, col, row) == TILE_PRESENT) {
                tilemap_set(&g->map, col, row, TILE_EMPTY);
            }
        }
    }
    int lamps_after = 0;
    for (int segment = 0; segment * STABLES_LAMP_SPACING_COLS < g->map.cols; segment++) {
        int col;
        int row;
        lamps_after += stables_lamp_in_segment(&g->map, segment, &col, &row) ? 1 : 0;
    }
    CHECK(lamps_after == lamps);
    g->stables.present = false;
    surf_clear(&b.surf);
    draw_stables_lamps(b.surf.renderer, &b.sheet, g, origin, BIG_W);                       /* not this stage: none */
    CHECK(ink_of(&b.surf) == 0);
    big_close(&b);
}

/* The calf stands INSIDE its stall: the uprights are painted over its body and it shows between them (the user, 2026-12-20, twice: "the reindeer is still outside the cage"). */
static void test_a_caged_calf_is_behind_its_bars_and_seen_between_them(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    VillagerField field;
    villagers_clear(&field);
    CHECK(villagers_add(&field, (Vec2){ 0.0f, 0.0f }, 0));
    Villager *v = &field.items[0];
    v->state = VILLAGER_ICED;
    surf_clear(&s);
    const int feet_y = CY + CALF_REACH_UP / 2;
    draw_calf_at(s.renderer, v, CX, feet_y, 0.0f);
    const Uint32 *px = (const Uint32 *)s.surface->pixels;
    const int y = feet_y - 14;                                                           /* a row through its body */
    int planks = 0;
    int calf = 0;
    int other = 0;
    for (int x = CX - 22; x <= CX + 22; x++) {
        const Uint32 c = px[y * SIDE + x] & 0xffffffu;
        if (c == 0x7a5530u || c == 0xa8743eu || c == 0x4a3018u) {
            planks++;
        } else if (c == 0x3a2414u || c == 0x24160cu || c == 0x5a3a20u || c == 0x2a160eu) {
            other++;
        } else {
            calf++;
        }
    }
    CHECK(planks >= 6);                                                                  /* the uprights cross the calf's body... */
    CHECK(calf >= 12);                                                                   /* ...and it shows between them */
    CHECK(other >= 3);                                                                   /* with the dark back wall behind it where it is not */
    surf_close(&s);
}

/* A calf is the same calf before and after it is freed: the red scarf is gone (the user, 2026-12-20: "something red appears when bernie breaks them free... the design must be the same pre and post"). Bright red is nowhere in a caged calf, so it is nowhere in a freed one; and the calf's own picture is the same frame. */
static int red_pixels(const Surf *s)
{
    int n = 0;
    for (int i = 0; i < SIDE * SIDE; i++) {
        const Uint32 c = ((const Uint32 *)s->surface->pixels)[i];
        const int r = (int)((c >> 16) & 0xffu);
        const int g = (int)((c >> 8) & 0xffu);
        const int b = (int)(c & 0xffu);
        n += (r > 190 && g < 100 && b < 100 && (c & 0xffffffu) != (SENTINEL & 0xffffffu)) ? 1 : 0;
    }
    return n;
}

static void test_a_freed_calf_is_the_same_calf_without_a_scarf(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    for (int variant = 0; variant < 3; variant++) {
        VillagerField field;
        villagers_clear(&field);
        CHECK(villagers_add(&field, (Vec2){ 0.0f, 0.0f }, variant));
        Villager *v = &field.items[0];
        v->state = VILLAGER_ICED;
        for (int step = 0; step < 8; step++) {
            surf_clear(&s);
            draw_calf_at(s.renderer, v, CX, CY + CALF_REACH_UP / 2, (float)step * 0.4f);
            CHECK(red_pixels(&s) == 0);
        }
        v->state = VILLAGER_FREE;
        for (int step = 0; step < 8; step++) {
            v->timer = (float)step * 0.09f;
            surf_clear(&s);
            draw_calf_at(s.renderer, v, CX, CY + CALF_REACH_UP / 2, (float)step * 0.4f);
            CHECK(red_pixels(&s) == 0);                                                   /* no scarf, in the hop or standing */
            CHECK(ink_of(&s) > 150);                                                      /* and the calf is there */
        }
    }
    surf_close(&s);
}

/* The way in at the end of Glacier Slide: the gate fits its box in every phase of its flicker, and it is painted past the pole (and only when in view). */
static void test_the_stables_gate_at_the_end_of_the_slide_is_whole_and_stands_past_the_pole(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    for (int step = 0; step < 24; step++) {
        surf_clear(&s);
        draw_stables_gate_at(s.renderer, CX, CY + 20, (float)step * 0.13f);
        Fit fit = { 0, 0, 0 };
        for (int y = 0; y < SIDE; y++) {
            for (int x = 0; x < SIDE; x++) {
                if ((((const Uint32 *)s.surface->pixels)[y * SIDE + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                    continue;
                }
                fit.ink++;
                const int dx = x - CX;
                const int up = (CY + 20) - y;
                if (dx < -STABLES_GATE_W / 2 || dx > STABLES_GATE_W / 2 || up > STABLES_GATE_H || up < -1) {
                    fit.spilled++;
                } else if (dx == -STABLES_GATE_W / 2 || dx == STABLES_GATE_W / 2 || up == STABLES_GATE_H) {
                    fit.cut++;
                }
            }
        }
        EXPECT_WHOLE(fit);
    }
    surf_close(&s);
    Surf big;
    CHECK(surf_open(&big, 480, SCREEN_H));
    SlideCourse *course = slide_course_build(5u, 100);
    CHECK(course != NULL);
    const int oy = 150 - (int)slide_ground_y(course, course->finish_x + (float)STABLES_GATE_DX);
    const SlideView view = { .ox = -(int)(course->finish_x - 200.0f), .oy = oy, .w = 480 };
    surf_clear(&big);
    draw_slide_stables_gate(big.renderer, course, &view, 0.5f);
    CHECK(ink_of(&big) > 500);                                                            /* in view: painted */
    int right_of_pole = 0;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < 480; x++) {
            if ((((const Uint32 *)big.surface->pixels)[y * 480 + x] & 0xffffffu) != (SENTINEL & 0xffffffu)) {
                right_of_pole += x > 200 ? 1 : 0;
            }
        }
    }
    CHECK(right_of_pole > 500);                                                           /* ...and past the finish pole (at screen x 200) */
    const SlideView away = { .ox = -(int)(course->start_x), .oy = oy, .w = 480 };
    surf_clear(&big);
    draw_slide_stables_gate(big.renderer, course, &away, 0.5f);
    CHECK(ink_of(&big) == 0);                                                             /* far from the start: culled */
    slide_course_free(course);
    surf_close(&big);
}

void test_the_stables_drawn(void)
{
    test_no_scarecrow_crow_or_brute_in_any_state_is_cut_off();
    test_no_calf_in_any_state_is_cut_off();
    test_the_rings_the_reins_and_the_lasso_are_drawn_and_culled();
    test_every_creature_and_calf_of_a_level_is_drawn_in_view_and_none_out_of_it();
    test_the_whole_stage_paints_along_its_length_with_no_hole_and_a_rotted_board_differs_from_a_sound_one();
    test_a_ladder_through_the_loft_deck_is_one_ladder();
    test_a_caged_calf_is_behind_its_bars_and_seen_between_them();
    test_a_freed_calf_is_the_same_calf_without_a_scarf();
    test_the_lamp_posts_stand_on_the_floor_in_front_of_everything();
    test_the_stables_gate_at_the_end_of_the_slide_is_whole_and_stands_past_the_pole();
}
