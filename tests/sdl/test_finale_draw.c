/*
 * test_finale_draw.c - The ending's pictures in every pose and state: each of her acts, each of Santa's, the dead rising, flying and frozen, every gravestone, and the scenes whole.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "render/backdrop_catacombs.h"
#include "render/backdrop_cemetery.h"
#include "render/backdrop_flight.h"
#include "render/draw_ghost.h"
#include "render/draw_layer.h"
#include "render/draw_moon.h"
#include "render/draw_night_cottage.h"
#include "render/draw_night_peaks.h"
#include "render/draw_night_stamp.h"
#include "render/draw_reindeer.h"
#include "render/draw_santa.h"
#include "render/draw_tombs.h"
#include "render/draw_toon.h"
#include "render/draw_witch_rig.h"
#include "render/draw_zombie.h"
#include "render/paint.h"
#include "render/reindeer_art.h"
#include "render/render.h"
#include "render/santa_art.h"
#include "render/shape_canvas.h"
#include "render/zombie_art.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "world/finale_parts.h"
#include "world/stage.h"

#define SIDE 260
#define VIEW_W 398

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

static void surf_close(Surf *s)
{
    SDL_DestroyRenderer(s->renderer);
    SDL_FreeSurface(s->surface);
}

/* Every act of hers and of his, through its first seconds (blinks and all), and the dead at every stage of their rising: each leaves a picture. */
static void test_every_pose_leaves_a_picture(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    int bare = 0;
    for (int step = 0; step < 36; step++) {
        const float t = (float)step * 0.11f, clock = (float)step * 0.17f;
        for (int act = 0; act < WITCH_ACT_COUNT; act++) {
            const WitchRig rig = { .act = (WitchAct)act, .t = t, .clock = clock };
            draw_witch_rig(s.renderer, &rig, SIDE / 2, SIDE / 2, (ToonStance){ step % 2 == 0 ? 1 : -1, 1.0f, 1.0f, 0.0f });
            bare += shape_pixel_count() > 100 ? 0 : 1;
        }
        for (int act = 0; act < SANTA_ACT_COUNT; act++) {
            const SantaRig rig = { (SantaAct)act, t, clock };
            draw_santa(s.renderer, &rig, SIDE / 2, SIDE / 2, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
            bare += shape_pixel_count() > 100 ? 0 : 1;
        }
        const ZombieRig crawler = { (float)step / 35.0f, clock * 3.0f, clock, step % 5 == 0 };
        draw_zombie(s.renderer, &crawler, SIDE / 2, SIDE / 2, step % 2 == 0 ? 1 : -1);
        const GhostRig ghost = { clock, (float)(step % 3) / 2.0f };
        draw_ghost(s.renderer, &ghost, SIDE / 2, SIDE / 2, 1);
        bare += shape_pixel_count() > 100 ? 0 : 1;
    }
    CHECK(bare == 0);
    for (int kind = 0; kind < TOMB_KINDS; kind++) {
        draw_tomb(s.renderer, (TombKind)kind, SIDE / 2, SIDE / 2);
        CHECK(shape_pixel_count() > 30);
    }
    /* A shape the brush cannot take is left out, not drawn wrong. */
    toon_begin(SHAPE_MAX_RADIUS + 40, 0.0f, (ToonStance){ 1, 0.0f, 0.0f, 0.0f });
    toon_poly(NULL, 4, 0xffffff, TOON_FLAT, TOON_NEW);
    const ToonPt two[2] = { { 0.0f, 0.0f }, { 4.0f, 4.0f } };
    toon_poly(two, 2, 0xffffff, TOON_FLAT, TOON_NEW);
    toon_end(s.renderer, SIDE / 2, SIDE / 2, 0x000000, 0);
    CHECK(shape_pixel_count() == 0);
    /* What reaches past the box is cut at its edge, never written outside it. */
    toon_begin(8, 0.0f, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
    toon_ball(toon_pt(0.0f, 0.0f), 40.0f, 0xffffff, TOON_NEW);
    toon_end(s.renderer, SIDE / 2, SIDE / 2, 0x000000, 0);
    CHECK(shape_pixel_count() <= 17 * 17);
    shape_fade(1000, 0, 10);                                            /* (off the box: nothing to thin, nothing written) */
    surf_close(&s);
}

typedef struct Whole {
    Surf surf;
    SpriteSheet sheet;
    Game game;
    Fx fx;
} Whole;

static bool whole_open(Whole *w, const char *stage_key, const char *part)
{
    const StageList stages = stage_list();
    if (!surf_open(&w->surf, VIEW_W, SCREEN_H) || !sprites_create(&w->sheet, w->surf.renderer, VIEW_W) ||
        !game_init_stage(&w->game, VIEW_W, stage_at(&stages, stage_find(&stages, stage_key)), 3u)) {
        return false;
    }
    finale_part_apply(&w->game, part);
    fx_init(&w->fx, VIEW_W, 1u);
    for (int i = 0; i < 4; i++) {
        game_update(&w->game, &(Input){ 0 });
        fx_update(&w->fx, &w->game);
    }
    return true;
}

static void whole_close(Whole *w)
{
    game_free(&w->game);
    sprites_destroy(&w->sheet);
    surf_close(&w->surf);
}

/* The screen as it stands, as one number. */
static uint32_t shot(Whole *w)
{
    render_game(w->surf.renderer, &w->sheet, &w->game, &w->fx, false);
    SDL_RenderFlush(w->surf.renderer);
    uint32_t hash = 2166136261u;
    for (int i = 0; i < VIEW_W * SCREEN_H; i++) {
        hash = (hash ^ ((const Uint32 *)w->surf.surface->pixels)[i]) * 16777619u;
    }
    return hash;
}

/* The user, 2026-12-22, of an arm lying across him: whatever he does, either way he faces, his nose is there to be seen. */
static void test_no_gesture_crosses_santas_face(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    int hidden = 0;
    for (int act = 0; act < SANTA_ACT_COUNT; act++) {
        for (int step = 0; step < 60; step++) {
            const SantaRig rig = { (SantaAct)act, (float)step * 0.02f, (float)step * 0.13f };
            SDL_SetRenderDrawColor(s.renderer, 0, 0, 0, 255);
            SDL_RenderClear(s.renderer);
            draw_santa(s.renderer, &rig, SIDE / 2, SIDE / 2, (ToonStance){ step % 2 == 0 ? 1 : -1, 1.0f, 1.0f, 0.0f });
            SDL_RenderFlush(s.renderer);
            int nose = 0;
            for (int i = 0; i < SIDE * SIDE; i++) {
                nose += (((const Uint32 *)s.surface->pixels)[i] & 0xffffffu) == 0xf4a184u ? 1 : 0;
            }
            hidden += nose >= 12 ? 0 : 1;
        }
    }
    CHECK(hidden == 0);
    /* A part that does not exist stamps nothing. */
    toon_begin(8, 0.0f, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
    CHECK(santa_art(SANTA_PART_COUNT) == NULL);
    toon_stamp(santa_art(SANTA_PART_COUNT), toon_pt(0.0f, 0.0f), false, TOON_NEW);
    toon_end(s.renderer, SIDE / 2, SIDE / 2, 0x000000, 0);
    CHECK(shape_pixel_count() == 0);
    surf_close(&s);
}

static void test_the_chamber_in_every_state(void)
{
    static Whole w;
    CHECK(whole_open(&w, "catacombs", "witch-fight"));
    Finale *f = &w.game.finale;
    WitchBoss *witch = &f->witch;
    witch->pos = (Vec2){ w.game.camera.x + 200.0f, f->floor_y - 70.0f };
    uint32_t last = shot(&w);
    static const BossMove k_moves[] = { BOSS_ENTER, BOSS_HOVER, BOSS_CAST, BOSS_HURL, BOSS_AIM, BOSS_SWOOP, BOSS_SHAKE, BOSS_SUMMON, BOSS_SINKING, BOSS_DIZZY, BOSS_HURT, BOSS_RISE, BOSS_GLARE, BOSS_FALL, BOSS_FALLEN, BOSS_FLEE };
    for (int i = 0; i < COUNT(k_moves); i++) {
        witch->move = k_moves[i];
        witch->t = 0.3f;
        (void)shot(&w);
    }
    witch->move = BOSS_HOVER;
    const uint32_t free_of_ice = shot(&w);
    witch->frozen = 1.0f;
    CHECK(shot(&w) != free_of_ice);
    witch->frozen = 0.0f;
    witch->hexes[0] = (Hex){ .active = true, .pos = { w.game.camera.x + 100.0f, f->floor_y - 40.0f } };
    witch->hexes[1] = (Hex){ .active = true, .rolling = true, .pos = { w.game.camera.x + 140.0f, f->floor_y - 6.0f }, .vel = { -40.0f, 0.0f } };
    witch->skulls[0] = (BossSkull){ .active = true, .x = w.game.camera.x + 160.0f, .y = 40.0f, .warn = 0.5f };
    witch->skulls[1] = (BossSkull){ .active = true, .x = w.game.camera.x + 180.0f, .y = 90.0f };
    CHECK(shot(&w) != free_of_ice);
    /* His fireball lights its way down here, and the secret way opens stone by stone. */
    w.game.fireball.state = FIREBALL_FLYING;
    w.game.fireball.pos = (Vec2){ w.game.camera.x + 60.0f, f->floor_y - 30.0f };
    CHECK(shot(&w) != last);
    finale_go(f, FIN_PASSAGE);
    for (int i = 0; i <= 10; i++) {
        f->passage_open = (float)i / 10.0f;
        last = shot(&w);
    }
    whole_close(&w);
}

static void test_the_cemetery_and_its_dead(void)
{
    static Whole w;
    CHECK(whole_open(&w, "cold-cemetery", NULL));
    Finale *f = &w.game.finale;
    const float x = w.game.camera.x, floor_y = w.game.player.body.pos.y + w.game.player.body.size.y;
    zombies_clear(&f->zombies);
    ghosts_clear(&f->ghosts);
    crows_clear(&f->crows);
    CHECK(zombies_add(&f->zombies, (Vec2){ x + 120.0f, floor_y }, FACING_LEFT));
    CHECK(ghosts_add(&f->ghosts, (Vec2){ x + 200.0f, floor_y - 40.0f }));
    CHECK(crows_add(&f->crows, (Vec2){ x + 260.0f, floor_y - 60.0f }, FACING_LEFT));
    f->zombies.items[0].rise = 1.0f;
    f->zombies.items[0].state = ZOMBIE_CRAWLING;
    const uint32_t walking = shot(&w);
    f->zombies.items[0].frozen = 1.0f;
    f->ghosts.items[0].frozen = 1.0f;
    CHECK(shot(&w) != walking);
    f->zombies.items[0].frozen = f->ghosts.items[0].frozen = 0.0f;
    f->zombies.items[0].state = ZOMBIE_FLUNG;
    f->zombies.items[0].timer = 0.2f;
    f->ghosts.items[0].state = GHOST_FLUNG;
    f->ghosts.items[0].timer = 0.2f;
    CHECK(shot(&w) != walking);
    f->crows.items[0].shoe_active = true;
    f->crows.items[0].shoe = (Vec2){ x + 250.0f, floor_y - 30.0f };
    CHECK(shot(&w) != walking);
    /* The whole graveyard, walked end to end: every stone, tree, tomb and railing is painted on the way. */
    for (float at = 0.0f; at < (float)(w.game.map.cols * TILE_SIZE - VIEW_W); at += (float)VIEW_W / 2.0f) {
        w.game.camera.x = at;
        (void)shot(&w);
    }
    whole_close(&w);
}

static void test_the_sleigh_and_the_last_words(void)
{
    static Whole w;
    CHECK(whole_open(&w, "cold-cemetery", "sleigh-ride"));
    Finale *f = &w.game.finale;
    finale_go(f, FIN_RIDE);
    f->sleigh = (Vec2){ 150.0f, 130.0f };
    f->throw_bernie = f->throw_claire = SLEIGH_THROW_RELEASE - 0.02f;       /* the last instant in the hand */
    (void)shot(&w);
    const uint32_t still = shot(&w);
    int changed = 0;
    for (int i = 0; i < 12; i++) {
        f->throw_bernie = f->throw_claire = (float)i / 11.0f * (SLEIGH_THROW_TIME - 0.01f);
        changed += shot(&w) != still ? 1 : 0;
    }
    CHECK(changed > 8);
    finale_go(f, FIN_THE_END);
    for (int i = 0; i < 8; i++) {
        f->t = (float)i * 1.3f;
        (void)shot(&w);
    }
    finale_go(f, FIN_FADE);
    f->t = THE_END_FADE_SECONDS;
    const uint32_t faded = shot(&w);
    finale_go(f, FIN_DEDICATION);
    f->t = 60.0f;
    CHECK(shot(&w) != faded);
    finale_go(f, FIN_DONE);
    (void)shot(&w);
    whole_close(&w);
}

/* The fight says what is left of her and when to strike, and draws nothing round her (the user, 2026-12-23). */
static void test_the_fight_tells_him(void)
{
    static Whole w;
    CHECK(whole_open(&w, "catacombs", "witch-fight"));
    WitchBoss *witch = &w.game.finale.witch;
    witch->move = BOSS_HOVER;
    witch->pos = (Vec2){ w.game.camera.x + 200.0f, w.game.finale.floor_y - 70.0f };
    const uint32_t shielded = shot(&w);
    witch->ward = BOSS_WARD_RING_TIME * 0.8f;
    CHECK(shot(&w) == shielded);                    /* a blow glancing off leaves no ring round her */
    witch->ward = 0.0f;
    witch->hits = 1;
    const uint32_t hurt_once = shot(&w);
    CHECK(hurt_once != shielded);                   /* one pip gone */
    witch->move = BOSS_DIZZY;
    CHECK(shot(&w) != hurt_once);
    whole_close(&w);
}

/* The reindeer in every moment of the stride and the idle; the night skies and the town at every width, across all their plots. */
static void test_the_team_and_the_night(void)
{
    Surf s;
    CHECK(surf_open(&s, SIDE, SIDE));
    int bare = 0;
    for (int step = 0; step < 100; step++) {
        const float t = (float)step * 0.1f;
        for (int standing = 0; standing < 2; standing++) {
            const ReindeerRig rig = { standing != 0, (float)step / 37.0f, t, step % 2 == 0, step % 3 == 0 };
            draw_reindeer(s.renderer, &rig, SIDE / 2, SIDE * 3 / 4);
            bare += shape_pixel_count() > 400 ? 0 : 1;
        }
    }
    CHECK(bare == 0);
    CHECK(reindeer_art(REINDEER_PART_COUNT, false) == NULL);
    CHECK(zombie_art(ZOMBIE_PART_COUNT) == NULL);
    /* What is asked for wrongly draws nothing and harms nothing. */
    SDL_SetRenderDrawColor(s.renderer, 0, 0, 0, 255);
    SDL_RenderClear(s.renderer);
    draw_reindeer(s.renderer, NULL, 10, 10);
    draw_moon(s.renderer, 50, 50, 1, &k_moon_cold);
    draw_moon(s.renderer, 50, 50, 20, NULL);
    draw_night_peaks(s.renderer, SIDE, 0, 100, 40, 60, NULL, 1u);
    draw_night_cottage(s.renderer, 10, 100, NULL, 0.0f);
    draw_layer_end(s.renderer);                     /* none is open */
    draw_layer_begin(8);
    draw_layer_add(s.renderer, -1, 0, 0xffffff, 255);
    draw_layer_end(s.renderer);
    SDL_RenderFlush(s.renderer);
    int lit = 0;
    for (int i = 0; i < SIDE * SIDE; i++) {
        lit += (((const Uint32 *)s.surface->pixels)[i] & 0xffffffu) != 0u ? 1 : 0;
    }
    CHECK(lit == 0);
    surf_close(&s);

    static const int k_width[3] = { 256, 398, DRAW_LAYER_MAX_W + 40 };      /* the last is too wide for a sheet: painted directly */
    for (int i = 0; i < 3; i++) {
        Surf wide;
        CHECK(surf_open(&wide, k_width[i], SCREEN_H));
        const int rounds = i == 2 ? 1 : 12;
        for (int step = 0; step < rounds; step++) {
            draw_flight_backdrop(wide.renderer, step * 83, k_width[i], (float)step * 0.61f);
            draw_cemetery_backdrop(wide.renderer, step * 83, k_width[i], (float)step * 0.61f);
        }
        SDL_RenderFlush(wide.renderer);
        CHECK((((const Uint32 *)wide.surface->pixels)[k_width[i] + 1] & 0xffffffu) != 0u);
        surf_close(&wide);
    }
}

/* The left edge of every patch of `colour` in row `y`, into `edges`; how many. */
static int edges_of(const Surf *s, int y, Uint32 colour, int *edges, int max)
{
    const Uint32 *row = (const Uint32 *)((const Uint8 *)s->surface->pixels + y * s->surface->pitch);
    int n = 0;
    for (int x = 1; x < s->surface->w && n < max; x++) {
        if ((row[x] & 0xffffffu) == colour && (row[x - 1] & 0xffffffu) != colour) {
            edges[n++] = x;
        }
    }
    return n;
}

/* What stands behind a wall follows him evenly: as the screen moves on a pixel it moves a pixel or two the same way, never back (the user, 2026-12-23: the small doors inside the
 * catacombs' big ones moved left and then snapped back to the right; the cemetery's moon did the same). */
static void test_nothing_far_away_jumps_back(Surf *s, int row, Uint32 colour, int view_w, bool catacombs)
{
    static int was[32];
    int before = 0, jumps = 0, seen = 0;
    for (int camera = 0; camera < 900; camera++) {
        if (catacombs) {
            draw_catacomb_backdrop(s->renderer, camera, view_w, 0.0f, CATACOMB_NO_ARCH);
        } else {
            draw_cemetery_backdrop(s->renderer, camera, view_w, 0.0f);
        }
        SDL_RenderFlush(s->renderer);
        int now[32];
        const int n = edges_of(s, row, colour, now, 32);
        for (int i = 0; i < n; i++) {
            if (now[i] < 24 || now[i] > view_w - 24) {
                continue;                               /* (coming on or going off at an edge) */
            }
            int nearest = 1 << 20;
            for (int k = 0; k < before; k++) {
                const int move = now[i] - was[k];
                nearest = abs(move) < abs(nearest) ? move : nearest;
            }
            if (before > 0) {
                seen++;
                jumps += nearest > 1 || nearest < -2 ? 1 : 0;
            }
        }
        memcpy(was, now, sizeof(int) * (size_t)n);
        before = n;
    }
    CHECK(seen > 500);
    CHECK(jumps == 0);
}

static void test_the_far_scenery_moves_evenly(void)
{
    Surf s;
    CHECK(surf_open(&s, 398, SCREEN_H));
    test_nothing_far_away_jumps_back(&s, 100, 0x0a0712u, 398, true);       /* the far vault's small doors */
    test_nothing_far_away_jumps_back(&s, 36, k_moon_cold.disc[1], 398, false);
    surf_close(&s);
}

static void a_dot(SDL_Surface *surface, int x, int y, int arg)
{
    paint_put(surface, x + arg, y + arg, 0xff0000u, 255);
}

/* What the town borrows from the forest is painted once, and nothing is drawn for what cannot be painted. */
static void test_a_night_stamp(void)
{
    static NightStamp stamp, none;
    CHECK(!night_stamp_paint(&none, a_dot, 0, 0, 4) && !night_stamp_paint(&none, a_dot, 0, 4, 0));
    CHECK(!night_stamp_paint(&none, a_dot, 0, NIGHT_STAMP_W + 1, 4) && !night_stamp_paint(&none, a_dot, 0, 4, NIGHT_STAMP_H + 1));
    fault_arm(FAULT_SURFACE, 0);                                             /* the next one fails */
    CHECK(!night_stamp_paint(&none, a_dot, 0, 4, 4) && none.w == 0);
    fault_reset();
    CHECK(night_stamp_paint(&stamp, a_dot, 1, 4, 4) && night_stamp_paint(&stamp, a_dot, 2, 4, 4));    /* the first picture stays */
    CHECK(night_stamp_inked(&stamp, 1, 1) && !night_stamp_inked(&stamp, 2, 2) && !night_stamp_inked(&stamp, -1, 0) && !night_stamp_inked(&stamp, 0, 4));
}

void test_the_ending_drawn(void)
{
    test_a_night_stamp();
    test_the_far_scenery_moves_evenly();
    test_the_fight_tells_him();
    test_the_team_and_the_night();
    test_every_pose_leaves_a_picture();
    test_no_gesture_crosses_santas_face();
    test_the_chamber_in_every_state();
    test_the_cemetery_and_its_dead();
    test_the_sleigh_and_the_last_words();
}
