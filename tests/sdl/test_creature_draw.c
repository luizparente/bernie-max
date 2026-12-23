/*
 * test_creature_draw.c - The creatures painted per pixel from shapes (the evil birds, the witch, the plane thrown out of the sky) and the canvas they are put
 * together on (render/shape_canvas.h): the border tests (no pose of any of them reaches the edge of its box: nothing is cut off), the ink and the rim
 * light, and what is drawn and what is not.
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bird.h"
#include "npc/witch.h"
#include "presentation/fx.h"
#include "render/draw_birds.h"
#include "render/draw_flight.h"
#include "render/draw_plane_tumble.h"
#include "render/draw_toon.h"
#include "render/draw_witch.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/plane.h"
#include "world/stage.h"

#define SIDE 260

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
    SDL_SetRenderDrawColor(s->renderer, 24, 30, 60, 255);
    SDL_RenderClear(s->renderer);
}

static void surf_close(Surf *s)
{
    SDL_DestroyRenderer(s->renderer);
    SDL_FreeSurface(s->surface);
}

static uint32_t surf_hash(const Surf *s)
{
    uint32_t hash = 2166136261u;
    for (int i = 0; i < SIDE * SIDE; i++) {
        hash = (hash ^ ((const Uint32 *)s->surface->pixels)[i]) * 16777619u;
    }
    return hash;
}

static uint32_t pixel(const Surf *s, int x, int y)
{
    return ((const Uint32 *)s->surface->pixels)[y * SIDE + x] & 0xffffffu;
}

static void test_the_canvas_inks_the_whole_and_between_parts_and_lights_a_top_edge(void)
{
    Surf s;
    CHECK(surf_open(&s));
    surf_clear(&s);
    shape_begin(6);
    for (int y = -2; y <= 2; y++) {
        for (int x = -3; x <= -1; x++) {
            shape_set(x, y, 0x204060, 5, 1);                      /* a part behind... */
        }
        for (int x = 0; x <= 2; x++) {
            shape_set(x, y, 0x806040, 1, 2);                      /* ...and a nearer one beside it */
        }
    }
    shape_set(99, 0, 0xffffff, 0, 0);                            /* outside the box: ignored */
    shape_set(0, -99, 0xffffff, 0, 0);
    shape_end(s.renderer, 100, 100, 0x101010, 0);
    CHECK(shape_pixel_count() > 30 && !shape_touched_edge());
    CHECK(pixel(&s, 99, 100) == 0x101010);                         /* the nearer part inks the line where it passes over the part behind it */
    CHECK(pixel(&s, 98, 100) == 0x204060 && pixel(&s, 101, 100) == 0x806040);
    CHECK(pixel(&s, 96, 100) == 0x101010 && pixel(&s, 103, 100) == 0x101010);   /* and the whole is ringed */
    CHECK(pixel(&s, 100, 97) == 0x101010);

    surf_clear(&s);
    shape_begin(6);
    for (int y = -2; y <= 2; y++) {
        for (int x = -2; x <= 2; x++) {
            shape_set(x, y, 0x204060, 1, 1);
        }
    }
    shape_end(s.renderer, 100, 100, 0x101010, 128);
    CHECK(pixel(&s, 100, 98) != 0x204060 && pixel(&s, 100, 98) > 0x204060);   /* the top edge catches the light... */
    CHECK(pixel(&s, 100, 100) == 0x204060);                                  /* ...and nothing below it does */

    shape_begin(3);                                              /* a part that reaches the edge of the box says so */
    shape_set(3, 0, 0x204060, 0, 0);
    surf_clear(&s);
    shape_end(s.renderer, 100, 100, 0x101010, 0);
    CHECK(shape_touched_edge());
    shape_begin(SHAPE_MAX_RADIUS + 50);                          /* a box too big is the biggest there is */
    shape_set(SHAPE_MAX_RADIUS, SHAPE_MAX_RADIUS, 0x204060, 0, 0);
    shape_end(s.renderer, 130, 130, 0x101010, 0);
    CHECK(shape_pixel_count() >= 1 && shape_touched_edge());
    surf_close(&s);
}

/* The body canvas (Santa's, as the user approved him): inked round the whole and round a feature, a soft shade under a limb instead of a line. */
static void test_a_body_is_inked_round_its_silhouette_and_features_only_never_round_a_limb(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int feature = 0; feature < 2; feature++) {
        surf_clear(&s);
        shape_begin(6);
        for (int y = -2; y <= 2; y++) {
            for (int x = -3; x <= 3; x++) {
                shape_set(x, y, 0x8090a0, 5, 1);                      /* a body... */
            }
        }
        for (int y = -2; y <= 2; y++) {
            shape_set(0, y, 0xa0b0c0, 1, feature ? SHAPE_FEATURE : 2);    /* ...and something across the middle of it */
        }
        shape_end_body(s.renderer, 100, 100, 0x101010, 0);
        CHECK(pixel(&s, 96, 100) == 0x101010 && pixel(&s, 104, 100) == 0x101010);    /* the whole is ringed either way */
        CHECK(pixel(&s, 100, 100) == 0xa0b0c0);
        if (feature) {
            CHECK(pixel(&s, 99, 100) == 0x101010 && pixel(&s, 101, 100) == 0x101010);
        } else {
            CHECK(pixel(&s, 99, 100) == 0x8090a0);                                   /* lit side: nothing at all */
            CHECK(pixel(&s, 101, 100) != 0x8090a0 && pixel(&s, 101, 100) != 0x101010);  /* shadow side: a shade, not a line */
        }
    }
    /* A feature keeps the light along its own top edge as well as its ring; a limb does not get one in the middle of the body. */
    for (int feature = 0; feature < 2; feature++) {
        surf_clear(&s);
        shape_begin(6);
        for (int y = -3; y <= 3; y++) {
            for (int x = -3; x <= 3; x++) {
                shape_set(x, y, 0x8090a0, 5, 1);
            }
        }
        for (int y = 0; y <= 1; y++) {
            shape_set(0, y, 0x405060, 1, feature ? SHAPE_FEATURE : 2);
        }
        shape_end_body(s.renderer, 100, 100, 0x101010, 128);
        CHECK(feature ? pixel(&s, 100, 100) > 0x405060 : pixel(&s, 100, 100) == 0x405060);
        CHECK(pixel(&s, 100, 101) == 0x405060);
    }
    /* One pixel of the body peeking out past a limb is inked over: nothing of the body sticks out beyond what lies on it. */
    surf_clear(&s);
    shape_begin(6);
    shape_set(0, 0, 0x8090a0, 5, 1);
    for (int y = -1; y <= 1; y++) {
        for (int x = 1; x <= 3; x++) {
            shape_set(x, y, 0xa0b0c0, 1, 2);
        }
    }
    shape_end_body(s.renderer, 100, 100, 0x101010, 0);
    CHECK(pixel(&s, 100, 100) == 0x101010 && pixel(&s, 101, 100) == 0xa0b0c0);
    surf_close(&s);
}

/* The user, 2026-12-23: every limb keeps its outline, all but where it connects to the body. */
static void test_a_limb_keeps_its_line_except_where_it_joins_the_body(void)
{
    Surf s;
    CHECK(surf_open(&s));
    surf_clear(&s);
    shape_begin(8);
    for (int y = -4; y <= 4; y++) {
        for (int x = -5; x <= 5; x++) {
            shape_set(x, y, 0x8090a0, 5, 1);                          /* a body... */
        }
    }
    for (int y = -3; y <= 3; y++) {
        shape_set(0, y, 0xa0b0c0, 1, 2);                              /* ...and an arm down it, from the shoulder at the top */
    }
    shape_joint(0, -3, 2);
    shape_joint(0, 2, 1);                                             /* not the body's to open: the pixel is the arm's */
    shape_joint(40, 0, 2);                                            /* outside the box */
    shape_joint(7, 0, 2);                                             /* nothing there */
    shape_end(s.renderer, 100, 100, 0x101010, 0);
    CHECK(pixel(&s, 99, 97) == 0x8090a0 && pixel(&s, 101, 97) == 0x8090a0);      /* open at the joint */
    CHECK(pixel(&s, 99, 100) == 0x101010 && pixel(&s, 101, 100) == 0x101010);    /* lined all down it... */
    CHECK(pixel(&s, 99, 102) == 0x101010);                                       /* ...and where the wrong group was asked */
    CHECK(pixel(&s, 94, 100) == 0x101010);                                       /* the line round the whole is untouched */
    /* The animator's brush opens the joint of the part just laid, by a point and a reach of the figure's own, either way it faces. */
    for (int dir = -1; dir <= 1; dir += 2) {
        uint32_t line[2] = { 0, 0 };
        for (int open = 0; open < 2; open++) {
            surf_clear(&s);
            toon_begin(20, 0.0f, (ToonStance){ .dir = dir, .scale = 1.0f, .stretch = 1.0f, .turn = 0.0f });
            toon_ellipse(toon_pt(0.0f, 0.0f), 9.0f, 9.0f, 0.0f, 0x8090a0, TOON_FLAT, TOON_NEW);
            toon_limb(toon_pt(0.0f, -5.0f), toon_pt(0.0f, 5.0f), 2.0f, 2.0f, 0xa0b0c0, TOON_FLAT, TOON_NEW);
            if (open) {
                toon_gap(toon_pt(0.0f, -5.0f), 5.0f);
            }
            toon_end(s.renderer, 100, 100, 0x101010, 0);
            for (int x = 95; x <= 105; x++) {                      /* (inside the body: not the line round the whole) */
                line[0] += open == 0 && pixel(&s, x, 95) == 0x101010;
                line[1] += open == 1 && pixel(&s, x, 95) == 0x101010;
                CHECK(pixel(&s, x, 103) != 0x101010 || abs(x - 100) <= 4);
            }
            CHECK(open == 0 ? line[0] >= 2 : line[1] == 0);
        }
    }
    /* Only the tip: the gap is where the limb ends inside the body, and both its side lines stay, running up to it. A limb of no length opens at its joint. */
    for (int length = 0; length <= 1; length++) {
        surf_clear(&s);
        toon_begin(20, 0.0f, (ToonStance){ .dir = 1, .scale = 1.0f, .stretch = 1.0f, .turn = 0.0f });
        toon_ellipse(toon_pt(0.0f, 0.0f), 12.0f, 12.0f, 0.0f, 0x8090a0, TOON_FLAT, TOON_NEW);
        toon_limb(toon_pt(0.0f, -4.0f), toon_pt(0.0f, 6.0f), 3.0f, 3.0f, 0xa0b0c0, TOON_FLAT, TOON_NEW);
        toon_gap_tip(toon_pt(0.0f, -4.0f), toon_pt(0.0f, length == 0 ? -4.0f : 6.0f), 3.0f);
        toon_end(s.renderer, 100, 100, 0x101010, 0);
        CHECK(pixel(&s, 96, 101) == 0x101010 && pixel(&s, 103, 101) == 0x101010);   /* its sides, below the joint */
        CHECK((pixel(&s, 96, 96) == 0x101010) == (length == 1));                      /* level with the joint: lined, unless the gap is round the joint itself */
        CHECK(length == 0 || pixel(&s, 100, 92) != 0x101010);                        /* its tip, inside the body: open */
    }
    surf_close(&s);
}

static Bird *make_bird(BirdField *field, uint32_t seed)
{
    birds_clear(field);
    CHECK(birds_add(field, (Vec2){ 100.0f, 100.0f }, seed));
    Bird *bird = &field->items[0];
    bird->entered = true;
    bird->pos = (Vec2){ 100.0f, 100.0f };
    return bird;
}

static void test_no_bird_in_any_plumage_size_pose_or_turn_is_cut_off_by_its_box(void)
{
    Surf s;
    CHECK(surf_open(&s));
    static BirdField field;
    const float sizes[3] = { BIRD_SIZE_MIN, (BIRD_SIZE_MIN + BIRD_SIZE_MAX) / 2.0f, BIRD_SIZE_MAX };
    const BirdPhase phases[3] = { BIRD_CRUISE, BIRD_WARN, BIRD_LUNGE };
    int drawn = 0;
    int cut = 0;
    for (int palette = 0; palette < BIRD_PALETTES; palette++) {
        for (int si = 0; si < 3; si++) {
            for (int pi = 0; pi < 3; pi++) {
                for (int facing = -1; facing <= 1; facing += 2) {
                    for (int beat = 0; beat < 6; beat++) {
                        for (int vy = -1; vy <= 1; vy++) {
                            for (int ruffled = 0; ruffled < 2; ruffled++) {
                                Bird *bird = make_bird(&field, (uint32_t)(palette + 1));
                                bird->palette = palette;
                                bird->size = sizes[si];
                                bird->phase = phases[pi];
                                bird->facing = facing;
                                bird->clock = (float)beat / 6.0f * bird_flap_seconds(bird);
                                bird->time = 0.3f;
                                bird->vel = (Vec2){ (float)facing * 90.0f, (float)vy * 400.0f };    /* straight up, level, straight down */
                                bird->ruffled = ruffled != 0 ? BIRD_RUFFLE_TIME : 0.0f;
                                surf_clear(&s);
                                draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
                                drawn += shape_pixel_count() > 20 ? 1 : 0;
                                cut += shape_touched_edge() ? 1 : 0;
                            }
                        }
                    }
                }
            }
        }
    }
    CHECK(drawn == BIRD_PALETTES * 3 * 3 * 2 * 6 * 3 * 2);
    CHECK(cut == 0);                                                                /* the box covers the farthest pixel of the worst pose */
    CHECK(bird_paint_radius(BIRD_SIZE_MAX) <= SHAPE_MAX_RADIUS && bird_paint_radius(BIRD_SIZE_MAX) > bird_paint_radius(BIRD_SIZE_MIN));
    surf_close(&s);
}

static void test_a_bigger_bird_draws_more_each_plumage_is_its_own_and_a_bird_off_screen_is_not_drawn(void)
{
    Surf s;
    CHECK(surf_open(&s));
    static BirdField field;
    Bird *bird = make_bird(&field, 3u);
    bird->size = BIRD_SIZE_MIN;
    surf_clear(&s);
    draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
    const int small = shape_pixel_count();
    bird->size = BIRD_SIZE_MAX;
    surf_clear(&s);
    draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
    CHECK(shape_pixel_count() > small * 2);
    uint32_t hashes[BIRD_PALETTES];
    for (int p = 0; p < BIRD_PALETTES; p++) {
        bird->palette = p;
        bird->size = 1.2f;
        surf_clear(&s);
        draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
        hashes[p] = surf_hash(&s);
        for (int q = 0; q < p; q++) {
            CHECK(hashes[p] != hashes[q]);
        }
    }
    bird->phase = BIRD_WARN;                                                         /* the poses differ too */
    surf_clear(&s);
    draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
    const uint32_t warn = surf_hash(&s);
    bird->phase = BIRD_CRUISE;
    surf_clear(&s);
    draw_bird_at(s.renderer, bird, SIDE / 2, SIDE / 2);
    CHECK(surf_hash(&s) != warn);

    /* draw_birds: only the ones that are in and in view. */
    Game game;
    memset(&game, 0, sizeof game);
    game.birds = field;
    SpriteSheet sheet;
    memset(&sheet, 0, sizeof sheet);
    surf_clear(&s);
    const uint32_t empty = surf_hash(&s);
    game.birds.items[0].entered = false;
    draw_birds(s.renderer, &sheet, &game, 0, SIDE);
    CHECK(surf_hash(&s) == empty);                                                   /* not in yet: only a place in the sky */
    game.birds.items[0].entered = true;
    game.birds.items[0].pos.x = 5000.0f;
    draw_birds(s.renderer, &sheet, &game, 0, SIDE);
    CHECK(surf_hash(&s) == empty);                                                   /* far off to the right of the screen */
    game.birds.items[0].pos.x = -5000.0f;
    draw_birds(s.renderer, &sheet, &game, 0, SIDE);
    CHECK(surf_hash(&s) == empty);                                                   /* and far off to the left */
    game.birds.items[0].pos.x = 100.0f;
    game.birds.items[0].active = false;
    draw_birds(s.renderer, &sheet, &game, 0, SIDE);
    CHECK(surf_hash(&s) == empty);                                                   /* gone */
    game.birds.items[0].active = true;
    draw_birds(s.renderer, &sheet, &game, 0, SIDE);
    CHECK(surf_hash(&s) != empty);                                                   /* in view: drawn */
    surf_close(&s);
}

static void test_the_witch_is_never_cut_off_at_any_size_turn_or_laugh_and_is_only_drawn_while_she_flies(void)
{
    Surf s;
    CHECK(surf_open(&s));
    Witch witch;
    witch_init(&witch);
    surf_clear(&s);
    const uint32_t empty = surf_hash(&s);
    witch.pos = (Vec2){ SIDE / 2, SIDE / 2 };
    witch.scale = 1.0f;
    draw_witch(s.renderer, &witch);
    CHECK(surf_hash(&s) == empty);                                                   /* not started: nothing */
    witch_start(&witch);
    const float scales[3] = { WITCH_SCALE_FAR, 1.0f, WITCH_SCALE_NEAR };
    int cut = 0;
    int drawn = 0;
    for (int si = 0; si < 3; si++) {
        for (int turn = 0; turn < 24; turn++) {
            for (int mood = 0; mood < 3; mood++) {
                witch.scale = scales[si];
                witch.heading = (float)turn * 6.2831853f / 24.0f;
                witch.laugh = mood == 0 ? 0.0f : 1.0f;
                witch.ha = mood == 2 ? 1.0f : 0.0f;
                witch.time = 0.37f * (float)(turn + 1);
                surf_clear(&s);
                draw_witch(s.renderer, &witch);
                drawn += shape_pixel_count() > 100 ? 1 : 0;
                cut += shape_touched_edge() ? 1 : 0;
            }
        }
    }
    CHECK(drawn == 3 * 24 * 3 && cut == 0);
    CHECK(witch_paint_radius(WITCH_SCALE_NEAR) <= SHAPE_MAX_RADIUS);
    /* Her laugh changes her: mouth, head, heave. */
    witch.scale = 1.4f;
    witch.heading = 3.14159265f;
    witch.laugh = 0.0f;
    witch.ha = 0.0f;
    surf_clear(&s);
    draw_witch(s.renderer, &witch);
    const uint32_t straight = surf_hash(&s);
    witch.laugh = 1.0f;
    witch.ha = 1.0f;
    surf_clear(&s);
    draw_witch(s.renderer, &witch);
    CHECK(surf_hash(&s) != straight);
    witch.gone = true;
    surf_clear(&s);
    draw_witch(s.renderer, &witch);
    CHECK(surf_hash(&s) == empty);                                                   /* and she is gone */
    surf_close(&s);
}

static void test_the_tumbling_plane_is_whole_at_every_angle_and_turns_with_it(void)
{
    Surf s;
    CHECK(surf_open(&s));
    int cut = 0;
    int drawn = 0;
    uint32_t last = 0;
    int same = 0;
    for (int degrees = -30; degrees < 720; degrees += 10) {
        surf_clear(&s);
        draw_plane_tumble(s.renderer, SIDE / 2, SIDE / 2, (float)degrees);
        drawn += shape_pixel_count() > 1500 ? 1 : 0;
        cut += shape_touched_edge() ? 1 : 0;
        same += surf_hash(&s) == last ? 1 : 0;
        last = surf_hash(&s);
    }
    CHECK(drawn == 75 && cut == 0 && same == 0);
    surf_close(&s);
}

/* draw_flight's states of the plane: flying, knocked, away (nothing), blinking on a tick and off it. */
static void test_the_plane_is_drawn_flying_tumbling_blinking_and_not_while_away(void)
{
    Surf s;
    CHECK(surf_open(&s));
    Game game;
    Fx fx;
    SpriteSheet sheet;
    StageList list = stage_list();
    CHECK(game_init_stage(&game, 480, stage_at(&list, stage_find(&list, "aurora-ridge")), 3u));
    fx_init(&fx, 480, 1u);
    CHECK(sprites_create(&sheet, s.renderer, 480));
    game.plane.pos = (Vec2){ 130.0f, 110.0f };
    game.camera.x = 0.0f;
    surf_clear(&s);
    const uint32_t empty = surf_hash(&s);
    draw_flight(s.renderer, &sheet, &game, &fx, 0, 0.3f);
    const uint32_t flying = surf_hash(&s);
    CHECK(flying != empty);
    game.plane.state = PLANE_KNOCKED;
    game.plane.spin = 100.0f;
    surf_clear(&s);
    draw_flight(s.renderer, &sheet, &game, &fx, 0, 0.3f);
    const uint32_t tumbling = surf_hash(&s);
    CHECK(tumbling != empty && tumbling != flying);
    game.plane.state = PLANE_AWAY;
    surf_clear(&s);
    draw_flight(s.renderer, &sheet, &game, &fx, 0, 0.3f);
    CHECK(surf_hash(&s) == empty);                                                   /* out of the screen: nothing of it */
    game.plane.state = PLANE_FLYING;
    game.plane.spin = 0.0f;
    game.plane.invulnerable = 1.0f;                                                  /* 16 flickers a second: some ticks it is drawn, some not */
    int on = 0;
    int off = 0;
    for (int i = 0; i < 20; i++) {
        game.plane.invulnerable = 1.0f - (float)i * 0.03f;
        surf_clear(&s);
        draw_flight(s.renderer, &sheet, &game, &fx, 0, 0.3f);
        if (surf_hash(&s) == empty) {
            off++;
        } else {
            on++;
        }
    }
    CHECK(on > 3 && off > 3);
    sprites_destroy(&sheet);
    game_free(&game);
    surf_close(&s);
}

void test_the_creatures_drawn_from_shapes(void)
{
    test_the_canvas_inks_the_whole_and_between_parts_and_lights_a_top_edge();
    test_a_body_is_inked_round_its_silhouette_and_features_only_never_round_a_limb();
    test_a_limb_keeps_its_line_except_where_it_joins_the_body();
    test_no_bird_in_any_plumage_size_pose_or_turn_is_cut_off_by_its_box();
    test_a_bigger_bird_draws_more_each_plumage_is_its_own_and_a_bird_off_screen_is_not_drawn();
    test_the_witch_is_never_cut_off_at_any_size_turn_or_laugh_and_is_only_drawn_while_she_flies();
    test_the_tumbling_plane_is_whole_at_every_angle_and_turns_with_it();
    test_the_plane_is_drawn_flying_tumbling_blinking_and_not_while_away();
}
