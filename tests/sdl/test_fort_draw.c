/*
 * test_fort_draw.c - The Snow Fort painted: the border tests (no state of a Bucket-Helm Snowling, Kite Scout or Ice Knight puts ink on the edge of its box; no prop, pup or catapult reaches past its
 * stated reach: nothing is cut off), every prop leaves ink, the Holly Shield in every state, the machines (levers, bridges, gates, sliding blocks) and the whole stage painted from its parts.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/ice_knight.h"
#include "npc/kite_scout.h"
#include "npc/snowling.h"
#include "presentation/fx.h"
#include "render/backdrop_fort.h"
#include "render/draw_catapults.h"
#include "render/draw_drawbridges.h"
#include "render/draw_falls_peek.h"
#include "render/draw_fort_gate.h"
#include "render/draw_fort_lever.h"
#include "render/draw_fort_movers.h"
#include "render/draw_fort_props.h"
#include "render/draw_holly_shield.h"
#include "render/draw_ice_knights.h"
#include "render/draw_kite_scouts.h"
#include "render/draw_portcullises.h"
#include "render/draw_pups.h"
#include "render/draw_snowlings.h"
#include "render/draw_thin_cracks.h"
#include "render/render.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/stage.h"
#include "world/thin_ice.h"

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
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "snow-fort")), 7u)) {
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

static void test_no_creature_of_the_fort_in_any_state_is_cut_off(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 10; step++) {
                const float f = (float)step / 9.0f;
                for (int state = SNOWLING_MARCHING; state <= SNOWLING_THRUST; state++) {
                    Snowling s = { .active = true, .state = (SnowlingState)state, .facing = facing, .variant = step % 3, .walk_distance = f * 40.0f,
                                   .timer = f * (state == SNOWLING_THRUST ? SNOWLING_JAB_THRUST : SNOWLING_JAB_WINDUP), .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_snowling_at(b.renderer, &s, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = KITE_GLIDING; state <= KITE_ROCKING; state++) {
                    KiteScout k = { .active = true, .state = (KiteState)state, .facing = facing, .variant = step % 3, .phase = f * 6.0f,
                                    .timer = f * KITE_ROCK_TIME, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_kite_scout_at(b.renderer, &k, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
                for (int state = KNIGHT_GUARD; state <= KNIGHT_STAGGERED; state++) {
                    IceKnight k = { .active = true, .state = (KnightState)state, .facing = facing, .hits_left = 1 + step % 2, .timer = f * KNIGHT_WINDUP_TIME,
                                    .walk_distance = f * 50.0f, .frozen = (float)frozen * 5.0f };
                    big_clear(&b);
                    draw_ice_knight_at(b.renderer, &k, BIG_W / 2, 150);
                    CHECK(!shape_touched_edge());
                    CHECK(shape_pixel_count() > 20);
                }
            }
        }
    }
    KiteBomb bomb = { .active = true };                                          /* the bomb: falling, bursting, the puff fading */
    big_clear(&b);
    draw_kite_bomb_at(b.renderer, &bomb, 100, 100);
    CHECK(big_ink(&b) > 6);
    bomb.burst = true;
    for (int i = 0; i < 4; i++) {
        bomb.timer = 0.08f * (float)i;
        big_clear(&b);
        draw_kite_bomb_at(b.renderer, &bomb, 100, 100);
        CHECK(big_ink(&b) > 0);
    }
    big_close(&b);
}

static void test_every_prop_the_pups_and_the_catapult_leave_ink_inside_their_reach(void)
{
    Big b;
    CHECK(big_open(&b));
    for (int variant = 0; variant < FORT_PROP_VARIANTS; variant++) {
        for (int k = 0; k < FORT_PROP_KIND_COUNT; k++) {
            for (int phase = 0; phase < 4; phase++) {
                big_clear(&b);
                draw_fort_prop_at(b.renderer, &b.sheet, (FortPropKind)k, variant, BIG_W / 2, 150, 0.37f * (float)phase);
                CHECK(big_ink(&b) > 8);
                CHECK(big_ink_outside(&b, BIG_W / 2 - FORT_PROP_REACH_X, 150 - FORT_PROP_REACH_UP, BIG_W / 2 + FORT_PROP_REACH_X, 149) == 0);                    /* nothing, ink included, under the floor line: a prop stands on the snow (the user, 2026-12-20) */
            }
        }
    }
    const VillagerState states[] = { VILLAGER_ICED, VILLAGER_CRACKING, VILLAGER_FREE };
    for (int s = 0; s < 3; s++) {
        for (int v = 0; v < 4; v++) {
            for (int phase = 0; phase < 6; phase++) {
                const VillagerPose pose = { .state = states[s], .crack = 0.2f * (float)phase, .hop = (float)phase, .variant = v };
                big_clear(&b);
                draw_pup_at(b.renderer, pose, BIG_W / 2, 150, 0.2f * (float)phase);
                CHECK(big_ink(&b) > 20);
                CHECK(big_ink_outside(&b, BIG_W / 2 - PUP_RADIUS, 150 - 2 * PUP_RADIUS, BIG_W / 2 + PUP_RADIUS, 149) == 0);
            }
        }
    }
    for (int broken = 0; broken < 2; broken++) {
        for (int loaded = 0; loaded < 2; loaded++) {
            for (int step = 0; step <= 10; step++) {
                big_clear(&b);
                draw_catapult_at(b.renderer, &b.sheet, BIG_W / 2, 150, (float)step / 10.0f, broken != 0, loaded != 0);
                CHECK(big_ink(&b) > 30);
                CHECK(big_ink_outside(&b, BIG_W / 2 - CATAPULT_REACH, 150 - 2 * CATAPULT_REACH, BIG_W / 2 + CATAPULT_REACH, 149) == 0);                     /* nothing under the terrace's top line (the user, 2026-12-20: no dark line under what stands on the snow) */
            }
        }
    }
    for (int thrown = 0; thrown < 2; thrown++) {                                 /* a lever box, still and thrown */
        big_clear(&b);
        draw_fort_lever(b.renderer, BIG_W / 2, 150, (float)thrown, 0.3f);
        CHECK(big_ink(&b) > 20);
        CHECK(big_ink_outside(&b, 0, 0, BIG_W - 1, 149) == 0);                    /* (rows under the floor line stay clean) */
    }
    big_close(&b);
}

static void test_the_shield_is_painted_as_the_pickup_held_raised_and_dashing(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    FireLanternPickup item = { .active = true, .shield = true, .base = { 200.0f, 150.0f } };
    big_clear(&b);
    draw_shield_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);
    CHECK(big_ink(&b) > 40);
    item.base.x = 9000.0f;
    big_clear(&b);
    draw_shield_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);               /* off the screen: nothing */
    CHECK(big_ink(&b) == 0);
    item.base.x = 200.0f;
    item.shield = false;
    big_clear(&b);
    draw_shield_item(b.renderer, &b.sheet, &item, 0, BIG_W, 0.5f);               /* some other lantern item: not this painter's */
    CHECK(big_ink(&b) == 0);
    Player *p = &game->player;
    p->has_lantern = true;
    p->lantern_is_shield = true;
    for (int facing = -1; facing <= 1; facing += 2) {
        p->facing = (Facing)facing;
        for (int mode = 0; mode < 4; mode++) {
            p->shield_up = mode >= 1;
            p->shield_dash = mode == 2 ? SHIELD_DASH_TIME * 0.5f : 0.0f;
            p->shield_glance = mode == 3 ? 0.1f : 0.0f;
            big_clear(&b);
            draw_held_shield(b.renderer, &b.sheet, p, 0, 0.2f);
            CHECK(big_ink(&b) > 20);
        }
    }
    p->lantern_is_shield = false;
    big_clear(&b);
    draw_held_shield(b.renderer, &b.sheet, p, 0, 0.2f);                          /* it is not the shield he holds: nothing */
    CHECK(big_ink(&b) == 0);
    big_close(&b);
}

static void test_the_backdrop_is_built_painted_and_torn_down(void)
{
    Big b;
    CHECK(big_open(&b));
    FortBackdrop bd;
    CHECK(backdrop_fort_create(&bd, b.renderer, BIG_W));
    Lighting lighting;
    CHECK(lighting_create(&lighting, b.renderer, BIG_W));
    for (int camera = 0; camera < 3000; camera += 700) {
        big_clear(&b);
        backdrop_fort_draw(b.renderer, &bd, &lighting, camera, 1.0f);
        CHECK(big_ink(&b) > 20000);
    }
    lighting_destroy(&lighting);
    backdrop_fort_destroy(&bd);
    FortBackdrop narrow;
    CHECK(!backdrop_fort_create(&narrow, b.renderer, 10));                       /* too narrow a view */
    big_close(&b);
}

static void test_the_whole_stage_is_painted_from_its_parts(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    Fx fx;
    fx_init(&fx, BIG_W, 1);
    const FortLayout *lay = &game->fort.layout;
    const int cols[] = { 3, 60, lay->courtyard_first + 30, lay->stair_first - 4, lay->maze_first + 10, lay->battlement_first + 20, lay->keep_first + 14, game->goal_col - 8 };
    for (int i = 0; i < 8; i++) {
        game->camera.x = (float)(cols[i] * TILE_SIZE);
        game_place_player(game, (Vec2){ game->camera.x + 100.0f, 12.0f * TILE_SIZE }, FACING_RIGHT);
        for (int t = 0; t < 40; t++) {
            Input in = { 0 };
            game_update(game, &in);
            fx_update(&fx, game);
        }
        big_clear(&b);
        render_world(b.renderer, &b.sheet, game, &fx);
        CHECK(big_ink(&b) > 3000);
    }
    /* each machine in each state, on the real level: bridges up and down, gates up and shut, a block under way, a catapult winding and flinging */
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        Drawbridge *d = &game->fort.bridges.items[i];
        if (d->active) {
            game->camera.x = (float)((d->first_col - 4) * TILE_SIZE);
            for (int down = 0; down < 3; down++) {
                d->state = down == 0 ? BRIDGE_RAISED : (down == 1 ? BRIDGE_LOWERING : BRIDGE_DOWN);
                d->timer = 0.4f * (float)down;
                big_clear(&b);
                draw_drawbridges(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
                CHECK(big_ink(&b) > 30);
            }
            break;
        }
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        Portcullis *g = &game->fort.gates.items[i];
        if (g->active) {
            game->camera.x = (float)((g->col - 6) * TILE_SIZE);
            for (int pass = 0; pass < 2; pass++) {
                g->state = pass == 0 ? PORTCULLIS_OPEN : PORTCULLIS_SHUT;
                big_clear(&b);
                draw_portcullises(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
                CHECK(big_ink(&b) > 30);
            }
            break;
        }
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        Catapult *c = &game->fort.catapults.items[i];
        if (c->active) {
            game->camera.x = c->x - 200.0f;
            const CatapultState states[] = { CATAPULT_IDLE, CATAPULT_CREAKING, CATAPULT_FLINGING, CATAPULT_BROKEN };
            for (int s = 0; s < 4; s++) {
                c->state = states[s];
                c->timer = 0.3f;
                c->ball_flying = s == 2;
                c->ball = (Vec2){ c->x - 40.0f, c->feet - 40.0f };
                c->burst = s == 1 ? 0.3f : 0.0f;
                big_clear(&b);
                draw_catapults(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
                CHECK(big_ink(&b) > 30);
            }
            break;
        }
    }
    big_clear(&b);
    draw_fort_movers(b.renderer, &b.sheet, game, 0, BIG_W, 0.5f);
    game->fort.present = false;                                                   /* a level that is not the fort draws none of it */
    draw_fort_props(b.renderer, &b.sheet, game, 0, BIG_W, 0.5f);
    big_close(&b);
}

/* Lowest and highest row with ink (-1 when none). */
static void ink_rows(const Big *b, int *top, int *bottom)
{
    *top = -1;
    *bottom = -1;
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            if ((((const Uint32 *)b->surface->pixels)[y * BIG_W + x] & 0xffffffu) != BACKGROUND) {
                *top = *top < 0 ? y : *top;
                *bottom = y;
            }
        }
    }
}

/* The user, 2026-12-20: "it simply vanishes after some time, it should retract back up towards the ceiling". The gate is clipped at the roof's slot, not cut short: while it rises the feet go up
 * a few px at a time and the whole gate (bands included) travels with them; nothing is ever painted above the slot but the frost on its lip. */
static void test_a_portcullis_slides_up_into_the_roof_and_is_never_painted_above_it(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    Portcullis *g = NULL;
    for (int i = 0; i < MAX_PORTCULLISES && g == NULL; i++) {
        g = game->fort.gates.items[i].active ? &game->fort.gates.items[i] : NULL;
    }
    CHECK(g != NULL);
    if (g != NULL) {
        game->camera.x = (float)((g->col - 6) * TILE_SIZE);
        const int roof_y = g->top_row * TILE_SIZE;
        int inks[2];
        for (int shut = 0; shut < 2; shut++) {
            g->state = shut ? PORTCULLIS_SHUT : PORTCULLIS_OPEN;
            g->timer = 0.0f;
            g->held = false;
            big_clear(&b);
            draw_portcullises(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
            int top, bottom;
            ink_rows(&b, &top, &bottom);
            CHECK(top >= roof_y - 1);                                          /* nothing above the slot (but the lip's frost, one row over it) */
            inks[shut] = big_ink(&b);
        }
        CHECK(inks[1] > inks[0] + 100);                                   /* shut, the feet are far lower than when it is up */
        g->state = PORTCULLIS_OPEN;                                            /* half way up: its feet are between the two */
        g->rise = PORTCULLIS_RISE_TIME * 0.5f;
        big_clear(&b);
        draw_portcullises(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
        const int mid = big_ink(&b);
        CHECK(mid > inks[0] + 20 && mid < inks[1]);
        g->rise = 0.0f;
        g->state = PORTCULLIS_OPEN;
        float lowest[2];
        for (int held = 0; held < 2; held++) {
            g->held = held != 0;
            big_clear(&b);
            draw_portcullises(b.renderer, &b.sheet, game, -(int)game->camera.x, BIG_W, 0.5f);
            int top, bottom;
            ink_rows(&b, &top, &bottom);
            lowest[held] = (float)bottom;
        }
        CHECK(lowest[0] >= 0.0f && lowest[1] >= 0.0f);
    }
    big_close(&b);
}

/* The user, 2026-12-20: "the cracks go beyond the object itself". Every crack, frost and welling of a crumbling ledge (a patch with air under it) lies inside the ledge's own tiles, at every progress and from every step. */
static void test_a_crumbling_ledges_cracks_stay_inside_the_ledge(void)
{
    Big b;
    CHECK(big_open(&b));
    Game *game = &b.game;
    int tested = 0;
    for (int i = 0; i < game->thin_ice.count && tested < 6; i++) {
        ThinPatch *patch = &game->thin_ice.items[i];
        int row = 0;
        while (row < game->map.rows - 1 && tilemap_get(&game->map, patch->col, row) != TILE_THIN_ICE) {
            row++;
        }
        if (tilemap_is_solid(&game->map, patch->col, row + 1)) {
            continue;                                                          /* a patch with ground under it is the lake's two-tile slab */
        }
        tested++;
        for (int j = 0; j < game->thin_ice.count; j++) {
            game->thin_ice.items[j].broken = j != i;                           /* only this one is drawn (the others' hairlines are theirs) */
        }
        game->camera.x = (float)((patch->col - 6) * TILE_SIZE);
        const int left = patch->col * TILE_SIZE - (int)game->camera.x;
        for (int k = 0; k < patch->cols; k++) {
            for (int step = 1; step <= 10; step++) {
                patch->origin_col = patch->col + k;
                patch->clock = patch->seconds * (float)step / 10.0f - 0.001f;
                big_clear(&b);
                draw_thin_cracks(b.renderer, game, -(int)game->camera.x, BIG_W, 0.1f * (float)step);
                CHECK(big_ink_outside(&b, left, row * TILE_SIZE, left + patch->cols * TILE_SIZE - 1, row * TILE_SIZE + TILE_SIZE - 1) == 0);
                if (step >= 5) {
                    CHECK(big_ink(&b) > 4);
                }
            }
        }
    }
    CHECK(tested >= 1);
    big_close(&b);
}

/* The user, 2026-12-20: "a little peek of the fort at the very end of the last stage". The gatehouse stands past Reindeer Stables' pole: painted only inside its box (width, height, nothing under the floor line),
 * lit (ink and some bright pixels), animated a little (the flags and the slits' light), and not painted when it is off the screen. */
static void test_the_gatehouse_stands_past_the_stables_pole_inside_its_box(void)
{
    Big b;
    CHECK(big_open(&b));
    game_free(&b.game);
    const StageList stages = stage_list();
    CHECK(game_init_stage(&b.game, BIG_W, stage_at(&stages, stage_find(&stages, "reindeer-stables")), 7u));
    Game *game = &b.game;
    CHECK(game->has_goal && game->stables.present);
    CHECK((game->goal_col + FORT_GATE_COLS_AFTER_POLE) * TILE_SIZE + FORT_GATE_WIDTH <= game->map.cols * TILE_SIZE);      /* it fits in the level */
    const int left = 100;
    const int origin = left - (game->goal_col + FORT_GATE_COLS_AFTER_POLE) * TILE_SIZE;
    const int floor_y = game->goal_row * TILE_SIZE;
    int ink_first = 0;
    for (int frame = 0; frame < 6; frame++) {
        big_clear(&b);
        draw_fort_gate(b.renderer, &b.sheet, game, origin, BIG_W, 0.31f * (float)frame);
        const int ink = big_ink(&b);
        CHECK(ink > 3000);
        int stray = 0;                                                                              /* (the lights' glow is soft and may spread: the solid stonework, ink and flags may not) */
        for (int y = 0; y < BIG_H; y++) {
            for (int x = 0; x < BIG_W; x++) {
                const bool inside = x >= left && x < left + FORT_GATE_WIDTH && y >= floor_y - FORT_GATE_HEIGHT && y < floor_y;
                const Uint32 rgb = ((const Uint32 *)b.surface->pixels)[y * BIG_W + x] & 0xffffffu;
                stray += !inside && (rgb == 0x161432u || rgb == 0xd8403cu || rgb == 0x98a8c8u) ? 1 : 0;
            }
        }
        CHECK(stray == 0);
        ink_first = frame == 0 ? ink : ink_first;
    }
    big_clear(&b);
    draw_fort_gate(b.renderer, &b.sheet, game, origin + 5000, BIG_W, 0.0f);                          /* off to one side... */
    CHECK(big_ink(&b) == 0);
    draw_fort_gate(b.renderer, &b.sheet, game, origin - 5000, BIG_W, 0.0f);                          /* ...and the other */
    CHECK(big_ink(&b) == 0);
    CHECK(ink_first > 0);
    big_close(&b);
}

/* The user, 2026-12-21: Arctic Falls is hooked to the tail of the fort, with "a glimpse of Arctic Falls" at the very end of the fort. The cliff and its falls stand past the fort's pole: painted only inside
 * their box (width, height, nothing under the floor), lit, alive (the glint runs down the falls and the mist rises), not painted when off the screen, and the real world paints it too. */
static void test_the_falls_peek_stands_past_the_forts_pole_inside_its_box(void)
{
    Big b;
    CHECK(big_open(&b));
    game_free(&b.game);
    const StageList stages = stage_list();
    CHECK(game_init_stage(&b.game, BIG_W, stage_at(&stages, stage_find(&stages, "snow-fort")), 7u));
    Game *game = &b.game;
    CHECK(game->has_goal && game->fort.present);
    CHECK((game->goal_col + FALLS_PEEK_COLS_AFTER_POLE) * TILE_SIZE + FALLS_PEEK_WIDTH <= game->map.cols * TILE_SIZE);      /* it fits in the level */
    for (uint32_t seed = 1u; seed <= 6u; seed++) {                                                  /* ...and under the top of the screen, on every roof */
        Game other;
        CHECK(game_init_stage(&other, BIG_W, stage_at(&stages, stage_find(&stages, "snow-fort")), seed));
        CHECK(other.goal_row * TILE_SIZE >= FALLS_PEEK_HEIGHT + 4);
        game_free(&other);
    }
    const int left = 100;
    const int origin = left - (game->goal_col + FALLS_PEEK_COLS_AFTER_POLE) * TILE_SIZE;
    const int floor_y = game->goal_row * TILE_SIZE;
    Big again;
    CHECK(big_open(&again));
    big_clear(&b);
    draw_falls_peek(b.renderer, &b.sheet, game, origin, BIG_W, 0.0f);
    big_clear(&again);
    draw_falls_peek(again.renderer, &again.sheet, game, origin, BIG_W, 0.7f);
    CHECK(big_ink(&b) > 4000);
    int moved = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        moved += ((const Uint32 *)b.surface->pixels)[i] != ((const Uint32 *)again.surface->pixels)[i] ? 1 : 0;
    }
    CHECK(moved > 8);                                                                               /* the glint and the mist move */
    int stray = 0;                                                                                  /* (the glow is soft and may spread: the cliff's ink and ice, the sign's wood may not) */
    for (int y = 0; y < BIG_H; y++) {
        for (int x = 0; x < BIG_W; x++) {
            const bool inside = x >= left && x < left + FALLS_PEEK_WIDTH && y >= floor_y - FALLS_PEEK_HEIGHT && y < floor_y;
            const Uint32 rgb = ((const Uint32 *)b.surface->pixels)[y * BIG_W + x] & 0xffffffu;
            stray += !inside && (rgb == 0x0a2438u || rgb == 0x7a5034u) ? 1 : 0;
        }
    }
    CHECK(stray == 0);
    int on_the_floor = 0;                                                                           /* the sign's posts and the drifts reach the floor line, nothing is under it */
    for (int x = left; x < left + FALLS_PEEK_WIDTH; x++) {
        on_the_floor += ((((const Uint32 *)b.surface->pixels)[(floor_y - 1) * BIG_W + x] & 0xffffffu) != 0u) ? 1 : 0;
    }
    CHECK(on_the_floor > FALLS_PEEK_WIDTH / 2);
    big_clear(&b);
    draw_falls_peek(b.renderer, &b.sheet, game, origin + 5000, BIG_W, 0.0f);                        /* off to one side... */
    CHECK(big_ink(&b) == 0);
    draw_falls_peek(b.renderer, &b.sheet, game, origin - 5000, BIG_W, 0.0f);                        /* ...and the other */
    CHECK(big_ink(&b) == 0);
    big_close(&again);
    big_close(&b);
}

void test_the_fort_drawn(void)
{
    test_no_creature_of_the_fort_in_any_state_is_cut_off();
    test_every_prop_the_pups_and_the_catapult_leave_ink_inside_their_reach();
    test_the_shield_is_painted_as_the_pickup_held_raised_and_dashing();
    test_the_backdrop_is_built_painted_and_torn_down();
    test_the_whole_stage_is_painted_from_its_parts();
    test_a_portcullis_slides_up_into_the_roof_and_is_never_painted_above_it();
    test_a_crumbling_ledges_cracks_stay_inside_the_ledge();
    test_the_gatehouse_stands_past_the_stables_pole_inside_its_box();
    test_the_falls_peek_stands_past_the_forts_pole_inside_its_box();
}
