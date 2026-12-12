/*
 * test_village_draw.c - Gingerbread Village's creatures and things painted per pixel (grunts, snipers, crushers, the Cannon Tank, the trapped villagers, springs and
 * spikes): the border tests (no state of any of them puts ink on the edge of its box, nothing is cut off, and none spills past it), and that each is drawn at all.
 */
#include <stdint.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "npc/tank.h"
#include "npc/villager.h"
#include "render/backdrop_village.h"
#include "render/draw_constructs.h"
#include "render/draw_crushers.h"
#include "render/draw_grunts.h"
#include "render/draw_snipers.h"
#include "render/draw_tank.h"
#include "render/draw_villagers.h"
#include "sdl_check.h"
#include "world/spikes.h"
#include "world/spring.h"

#define SIDE   200
#define SENTINEL 0x00ff00ffu            /* a colour no painter uses */
#define FEET_X (SIDE / 2)
#define FEET_Y (SIDE - 40)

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

/* How a painting sits in its box: the inked pixels, those on the box's left/right/top edge (cut off) and those outside it (spilled). `left` and `right` are the box's reach
 * either side of the feet-middle (`FEET_X`), `up` the height above the feet; the painting may stand `below` pixels under the feet. */
typedef struct Fit {
    int ink;
    int cut;
    int spilled;
} Fit;

static Fit measure(const Surf *s, int left, int right, int up, int below)
{
    Fit fit = { 0, 0, 0 };
    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            if ((((const Uint32 *)s->surface->pixels)[y * SIDE + x] & 0xffffffu) == (SENTINEL & 0xffffffu)) {
                continue;
            }
            fit.ink++;
            const int dx = x - FEET_X;
            const int dy = FEET_Y - y;          /* up from the feet */
            if (dx < -left || dx > right || dy > up || dy < -below) {
                fit.spilled++;
            } else if (dy >= 0 && (dx == -left || dx == right || dy == up)) {            /* (the ground shadow under the feet is meant to end at the box's width) */
                fit.cut++;
            }
        }
    }
    return fit;
}

/* A frozen creature is wrapped in glints that may sit on the box's edge (draw_frozen paints inside the box): only its spill is checked. */
#define EXPECT_WHOLE(fit) do { CHECK((fit).ink > 10); CHECK((fit).cut == 0); CHECK((fit).spilled == 0); } while (0)
#define EXPECT_INSIDE(fit) do { CHECK((fit).ink > 10); CHECK((fit).spilled == 0); } while (0)

static void test_no_grunt_sniper_or_crusher_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int frozen = 0; frozen < 2; frozen++) {
            for (int step = 0; step < 8; step++) {
                const float f = (float)step / 7.0f;
                for (int colour = 0; colour < GRUNT_COLOURS; colour++) {
                    for (int state = GRUNT_WALKING; state <= GRUNT_FLUNG; state++) {
                        Grunt grunt = { .active = true, .state = (GruntState)state, .facing = facing, .colour = colour, .walk_distance = f * 40.0f,
                                        .timer = f * GRUNT_SQUASH_TIME, .frozen = (float)frozen * FREEZE_SECONDS };
                        surf_clear(&s);
                        draw_grunt_at(s.renderer, &grunt, FEET_X, FEET_Y);
                        const Fit fit = measure(&s, GRUNT_REACH_X, GRUNT_REACH_X, GRUNT_REACH_UP, 3);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); };
                    }
                }
                for (int state = SNIPER_WATCHING; state <= SNIPER_CRUMBLING; state++) {
                    Sniper sniper = { .active = true, .state = (SniperState)state, .facing = facing, .recoil = f * SNIPER_RECOIL_TIME, .timer = f * SNIPER_CRUMBLE_TIME,
                                      .frozen = (float)frozen * FREEZE_SECONDS };
                    surf_clear(&s);
                    draw_sniper_at(s.renderer, &sniper, FEET_X, FEET_Y);
                    const Fit fit = measure(&s, SNIPER_REACH_X, SNIPER_REACH_X, SNIPER_REACH_UP, 3);
                    if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); };
                }
                for (int state = CRUSHER_CROUCHING; state <= CRUSHER_FLUNG; state++) {
                    for (int vy = -1; vy <= 1; vy++) {
                        Crusher crusher = { .active = true, .state = (CrusherState)state, .facing = facing, .hp = 1, .timer = f * CRUSHER_CROUCH_TIME, .flash = f * CRUSHER_HIT_FLASH,
                                            .frozen = (float)frozen * FREEZE_SECONDS };
                        crusher.body.vel.y = (float)vy * 300.0f;
                        surf_clear(&s);
                        draw_crusher_at(s.renderer, &crusher, FEET_X, FEET_Y);
                        const Fit fit = measure(&s, CRUSHER_REACH_X, CRUSHER_REACH_X, CRUSHER_REACH_UP, 3);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); };
                    }
                }
            }
        }
    }
    surf_close(&s);
}

static void test_the_cannon_tank_in_every_mode_phase_and_turn_is_cut_off_nowhere(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int facing = -1; facing <= 1; facing += 2) {
        for (int mode = TANK_ASLEEP; mode <= TANK_DYING; mode++) {
            for (int hp = TANK_HP; hp >= 1; hp -= 3) {
                for (int frozen = 0; frozen < 2; frozen++) {
                    for (int step = 0; step < 6; step++) {
                        Tank tank = { .present = true, .mode = (TankMode)mode, .facing = facing, .hp = hp, .timer = (float)step * 0.4f,
                                      .flash = (float)(step % 2) * TANK_HIT_FLASH, .frozen = (float)frozen * FREEZE_SECONDS };
                        surf_clear(&s);
                        draw_tank_at(s.renderer, &tank, FEET_X, FEET_Y, (float)step * 0.07f);
                        const Fit fit = measure(&s, TANK_REACH_X, TANK_REACH_X, TANK_REACH_UP, 3);
                        if (frozen) { EXPECT_INSIDE(fit); } else { EXPECT_WHOLE(fit); };
                    }
                }
            }
        }
    }
    surf_close(&s);
}

/* The colour of the pixel `dx` right of the feet-middle and `up` above the feet (0xrrggbb); the sentinel where nothing was painted. */
static uint32_t pixel_of(const Surf *s, int dx, int up)
{
    return ((const Uint32 *)s->surface->pixels)[(FEET_Y - up) * SIDE + FEET_X + dx] & 0xffffffu;
}

static void paint_tank(Surf *s, TankMode mode, int hp, int facing, float x, float time)
{
    Tank tank = { .present = true, .mode = mode, .hp = hp, .facing = facing, .pos = { x, 0.0f } };
    surf_clear(s);
    draw_tank_at(s->renderer, &tank, FEET_X, FEET_Y, time);
}

/* A fingerprint of a patch of the picture. */
static uint32_t patch_of(const Surf *s, int x0, int x1, int up0, int up1)
{
    uint32_t sum = 2166136261u;
    for (int up = up0; up <= up1; up++) {
        for (int x = x0; x <= x1; x++) {
            sum = (sum ^ pixel_of(s, x, up)) * 16777619u;
        }
    }
    return sum;
}

/* How many pixels of the picture differ between two paintings of the tank. */
static int differing(const Surf *a, const Surf *b)
{
    int count = 0;
    for (int up = -2; up <= TANK_REACH_UP; up++) {
        for (int x = -TANK_REACH_X; x <= TANK_REACH_X; x++) {
            count += pixel_of(a, x, up) != pixel_of(b, x, up) ? 1 : 0;
        }
    }
    return count;
}

static int ink_top(const Surf *s)
{
    for (int up = TANK_REACH_UP; up >= 0; up--) {
        for (int x = -TANK_REACH_X; x <= TANK_REACH_X; x++) {
            if (pixel_of(s, x, up) != (SENTINEL & 0xffffffu)) {
                return up;
            }
        }
    }
    return -1;
}

static void test_the_baron_wears_a_different_face_for_everything_the_tank_does(void)
{
    static const TankMode k_modes[] = { TANK_ASLEEP, TANK_LOBBING, TANK_CHARGING, TANK_VENTING, TANK_RECOVERING, TANK_DYING };
    const int n = (int)(sizeof k_modes / sizeof k_modes[0]);
    uint32_t face[6];
    Surf s;
    CHECK(surf_open(&s));
    for (int i = 0; i < n; i++) {
        paint_tank(&s, k_modes[i], TANK_HP, 1, 0.0f, 0.5f);
        face[i] = patch_of(&s, 4, 14, 37, 44);                 /* the head: eyes, brow, mouth */
    }
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            CHECK(face[i] != face[j]);
        }
    }
    paint_tank(&s, TANK_LOBBING, TANK_HP, 1, 0.0f, 0.0f);       /* a blink, now and then, between scowls */
    const uint32_t blink = patch_of(&s, 4, 14, 37, 44);
    CHECK(blink != face[1]);
    surf_close(&s);
}

static void test_the_core_glows_only_while_the_tank_vents_and_the_dome_shuts_otherwise(void)
{
    Surf s;
    CHECK(surf_open(&s));
    int hot[2] = { 0, 0 };
    for (int open = 0; open < 2; open++) {
        paint_tank(&s, open ? TANK_VENTING : TANK_LOBBING, TANK_HP, 1, 0.0f, 0.5f);
        for (int up = 26; up <= 42; up++) {
            for (int x = -21; x <= -2; x++) {
                const uint32_t c = pixel_of(&s, x, up);
                hot[open] += (c == 0xfff0b0u || c == 0xff9a3au || c == 0xff4a6au) ? 1 : 0;
            }
        }
    }
    CHECK(hot[0] == 0);
    CHECK(hot[1] > 40);
    surf_close(&s);
}

static void test_each_phase_of_damage_changes_the_tank_and_the_baron(void)
{
    Surf a, b, c;
    CHECK(surf_open(&a) && surf_open(&b) && surf_open(&c));
    paint_tank(&a, TANK_LOBBING, TANK_HP, 1, 0.0f, 0.5f);
    paint_tank(&b, TANK_LOBBING, TANK_HP - TANK_HITS_PER_PHASE, 1, 0.0f, 0.5f);
    paint_tank(&c, TANK_LOBBING, TANK_HP - 2 * TANK_HITS_PER_PHASE, 1, 0.0f, 0.5f);
    CHECK(differing(&a, &b) >= 3);
    CHECK(differing(&b, &c) >= 10);
    CHECK(patch_of(&a, 0, 14, 37, 44) != patch_of(&c, 0, 14, 37, 44));      /* the Baron shows it too */
    surf_close(&a);
    surf_close(&b);
    surf_close(&c);
}

static void test_the_tank_faces_both_ways_as_exact_mirrors_and_its_tracks_and_turret_move(void)
{
    Surf right, left, later, rumble;
    CHECK(surf_open(&right) && surf_open(&left) && surf_open(&later) && surf_open(&rumble));
    paint_tank(&right, TANK_LOBBING, TANK_HP, 1, 0.0f, 0.5f);
    paint_tank(&left, TANK_LOBBING, TANK_HP, -1, 0.0f, 0.5f);
    int mirrored = 0;
    for (int up = 0; up <= TANK_REACH_UP; up++) {
        for (int x = -TANK_REACH_X; x <= TANK_REACH_X; x++) {
            mirrored += pixel_of(&right, x, up) == pixel_of(&left, -x, up) ? 1 : 0;
        }
    }
    CHECK(mirrored == (TANK_REACH_UP + 1) * (2 * TANK_REACH_X + 1));
    paint_tank(&later, TANK_LOBBING, TANK_HP, 1, 6.0f, 0.5f);               /* it has rolled 6 px: the tread and the wheels' bolts have moved */
    CHECK(differing(&right, &later) >= 8);
    paint_tank(&rumble, TANK_LOBBING, TANK_HP, 1, 0.0f, 0.5f + 0.1f);       /* the engine's shudder lifts the turret and the Baron a pixel */
    CHECK(ink_top(&rumble) == ink_top(&right) + 1 || ink_top(&rumble) == ink_top(&right) - 1);
    paint_tank(&rumble, TANK_ASLEEP, TANK_HP, 1, 0.0f, 0.5f);                /* asleep, the engine is off: it never shudders */
    paint_tank(&later, TANK_ASLEEP, TANK_HP, 1, 0.0f, 0.6f);
    CHECK(ink_top(&rumble) == ink_top(&later));
    surf_close(&right);
    surf_close(&left);
    surf_close(&later);
    surf_close(&rumble);
}

static void test_no_villager_spring_or_spike_in_any_state_is_cut_off(void)
{
    Surf s;
    CHECK(surf_open(&s));
    for (int variant = 0; variant < VILLAGER_VARIANTS; variant++) {
        for (int state = VILLAGER_ICED; state <= VILLAGER_FREE; state++) {
            for (int step = 0; step < 12; step++) {
                Villager villager = { .active = true, .state = (VillagerState)state, .variant = variant, .timer = (float)step * 0.04f };
                surf_clear(&s);
                draw_villager_at(s.renderer, &villager, FEET_X, FEET_Y, (float)step * 0.03f);
                const Fit fit = measure(&s, VILLAGER_REACH_X, VILLAGER_REACH_X, VILLAGER_REACH_UP, 0);
                EXPECT_WHOLE(fit);
            }
        }
    }
    for (int tall = 0; tall < 2; tall++) {
        for (int step = 0; step <= 10; step++) {
            Spring spring = { .active = true, .tall = tall != 0, .squash = (float)step / 10.0f * SPRING_SQUASH_TIME };
            surf_clear(&s);
            draw_spring_at(s.renderer, &spring, FEET_X, FEET_Y);
            const Fit fit = measure(&s, SPRING_REACH_X, SPRING_REACH_X, SPRING_REACH_UP, 0);
            EXPECT_WHOLE(fit);
        }
    }
    for (int tiles = 1; tiles <= SPIKE_WIDTH_TILES_MAX; tiles++) {
        for (int variant = 0; variant < 3; variant++) {
            Spike spike = { .active = true, .tiles = tiles, .variant = variant };
            surf_clear(&s);
            draw_spike_at(s.renderer, &spike, FEET_X, FEET_Y);
            const Fit fit = measure(&s, 3, tiles * TILE_SIZE + 2, SPIKE_REACH_UP, 0);
            CHECK(fit.ink > 10 && fit.cut == 0 && fit.spilled == 0);
        }
    }
    surf_close(&s);
}

static void test_the_village_backdrop_refuses_a_view_narrower_than_the_smallest_screen(void)
{
    Surf s;
    CHECK(surf_open(&s));
    VillageBackdrop bd;
    CHECK(!backdrop_village_create(&bd, s.renderer, MIN_SCREEN_W - 1));
    CHECK(bd.view_w == 0);
    surf_close(&s);
}

void test_the_village_drawn(void)
{
    test_the_village_backdrop_refuses_a_view_narrower_than_the_smallest_screen();
    test_no_grunt_sniper_or_crusher_in_any_state_is_cut_off();
    test_the_cannon_tank_in_every_mode_phase_and_turn_is_cut_off_nowhere();
    test_the_baron_wears_a_different_face_for_everything_the_tank_does();
    test_the_core_glows_only_while_the_tank_vents_and_the_dome_shuts_otherwise();
    test_each_phase_of_damage_changes_the_tank_and_the_baron();
    test_the_tank_faces_both_ways_as_exact_mirrors_and_its_tracks_and_turret_move();
    test_no_villager_spring_or_spike_in_any_state_is_cut_off();
}
