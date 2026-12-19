/*
 * test_flame_light_draw.c - The light of a flame (render/draw_flame_light.h), given to the mine's hanging lamps and to the Miner's Torch (the user, 2026-12-18): it flickers inside a band, a flame that does not
 * burn throws no light, the wash is brightest at the flame and fades to nothing inside its box, the pool lies on the ground only when there is a ground, the white-hot heart and the cross of light are over it, the twinkle comes
 * and goes, the embers are as many as asked, and nothing is ever painted outside the OLD radius of the glow (15 px a lamp, 24 px the torch: the user, "same radius, make the glow better").
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "render/draw_flame_light.h"
#include "render/sprites.h"
#include "sdl_check.h"

#define W 480
#define H 224
#define CX 240
#define CY 110
#define BG 0x000000u

typedef struct Pad {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    bool open;
} Pad;

static bool pad_open(Pad *p)
{
    memset(p, 0, sizeof *p);
    p->surface = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    p->renderer = p->surface != NULL ? SDL_CreateSoftwareRenderer(p->surface) : NULL;
    p->open = p->renderer != NULL && sprites_create(&p->sheet, p->renderer, W);
    return p->open;
}

static void pad_close(Pad *p)
{
    if (p->open) {
        sprites_destroy(&p->sheet);
    }
    SDL_DestroyRenderer(p->renderer);
    SDL_FreeSurface(p->surface);
}

static void pad_clear(Pad *p)
{
    SDL_SetRenderDrawColor(p->renderer, 0, 0, 0, 255);
    SDL_RenderClear(p->renderer);
}

static uint32_t px(const Pad *p, int x, int y)
{
    return ((const Uint32 *)p->surface->pixels)[y * W + x] & 0xffffffu;
}

static int bright(uint32_t rgb)
{
    return (int)(((rgb >> 16) & 0xffu) + ((rgb >> 8) & 0xffu) + (rgb & 0xffu));
}

static int ink(const Pad *p)
{
    int n = 0;
    for (int i = 0; i < W * H; i++) {
        n += (((const Uint32 *)p->surface->pixels)[i] & 0xffffffu) != BG ? 1 : 0;
    }
    return n;
}

static int differing(const Pad *a, const Pad *b)
{
    int n = 0;
    for (int i = 0; i < W * H; i++) {
        n += ((const Uint32 *)a->surface->pixels)[i] != ((const Uint32 *)b->surface->pixels)[i] ? 1 : 0;
    }
    return n;
}

/* Ink outside the square of `reach` px round the flame's middle. */
static int ink_outside(const Pad *p, int reach)
{
    int n = 0;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const bool inside = abs(x - CX) <= reach && abs(y - CY) <= reach;
            n += !inside && px(p, x, y) != BG ? 1 : 0;
        }
    }
    return n;
}

/* The light brightness summed over a square of 5x5 px at (x, y): one pixel of a dither is noise, a patch is not. */
static int patch(const Pad *p, int x, int y)
{
    int sum = 0;
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            sum += bright(px(p, x + dx, y + dy));
        }
    }
    return sum;
}

static void test_the_flicker_stays_in_its_band_and_never_repeats_exactly(void)
{
    float lowest = 9.0f;
    float highest = 0.0f;
    for (int i = 0; i < 4000; i++) {
        const float f = flame_flicker((float)i * 0.01f, 2.0f);
        lowest = fminf(lowest, f);
        highest = fmaxf(highest, f);
    }
    CHECK(lowest > 0.87f && lowest < 0.95f);
    CHECK(highest < 1.13f && highest > 1.05f);
    CHECK(flame_flicker(1.0f, 1.0f) != flame_flicker(1.0f, 2.0f));                         /* two flames do not flicker together */
}

static void test_the_reaches_are_the_old_glows_radii(void)
{
    CHECK(flame_light_reach(FLAME_LAMP) == 15);                                                /* the lamp glow's old radius (GLOW_WARM) */
    CHECK(flame_light_reach(FLAME_TORCH) == 24);                                               /* the torch's (GLOW_FIRE) */
}

static void test_a_flame_that_does_not_burn_throws_no_light_and_one_that_does_lights_its_surroundings(void)
{
    for (int size = 0; size < FLAME_SIZES; size++) {
        const int reach = flame_light_reach((FlameSize)size);
        Pad pad;
        CHECK(pad_open(&pad));
        pad_clear(&pad);
        FlameLight flame = { CX, CY, (FlameSize)size, 0.0f, 1.0f, 1.0f, -1, 1.0f, MAX_FLAME_EMBERS };
        flame_light_under(pad.renderer, &pad.sheet.lighting, &flame);
        flame_light_over(pad.renderer, &pad.sheet.lighting, &flame);
        CHECK(ink(&pad) == 0);
        flame.power = 1.0f;
        flame_light_under(pad.renderer, &pad.sheet.lighting, &flame);
        CHECK(ink(&pad) > reach * reach);                                                      /* a pool of light, not a dot */
        CHECK(patch(&pad, CX, CY) > patch(&pad, CX + reach / 2, CY));                          /* brightest at the flame, fading away... */
        CHECK(patch(&pad, CX + reach / 2, CY) > patch(&pad, CX + reach - 2, CY));
        CHECK(patch(&pad, CX - reach / 2, CY - reach / 2) > 0);                                /* ...round it, not only to the sides */
        CHECK(ink_outside(&pad, reach) == 0);                                                  /* and none of it beyond the radius */
        pad_close(&pad);
    }
}

static void test_the_pool_lies_on_the_ground_only_when_it_is_within_reach(void)
{
    const int reach = flame_light_reach(FLAME_TORCH);
    Pad with;
    Pad without;
    CHECK(pad_open(&with) && pad_open(&without));
    pad_clear(&with);
    pad_clear(&without);
    const FlameLight on_floor = { CX, CY, FLAME_TORCH, 1.0f, 1.0f, 1.0f, CY + reach - 4, 1.0f, 0 };
    FlameLight in_air = on_floor;
    in_air.floor_y = -1;
    flame_light_under(with.renderer, &with.sheet.lighting, &on_floor);
    flame_light_under(without.renderer, &without.sheet.lighting, &in_air);
    CHECK(differing(&with, &without) > 25);                                                    /* it is only the pool that differs... */
    int pool_row = 0;
    for (int dx = -reach; dx <= reach; dx++) {
        pool_row += px(&with, CX + dx, CY + reach - 4) != px(&without, CX + dx, CY + reach - 4) ? 1 : 0;
    }
    CHECK(pool_row > 10);                                                                      /* ...and it lies on the row of the floor */
    CHECK(ink_outside(&with, reach) == ink_outside(&without, reach));                          /* inside the reach: the radius is the old one's */
    for (int y = CY + reach - 4 + 3; y < H; y++) {
        CHECK(px(&with, CX, y) == px(&without, CX, y));                                        /* but not under it */
    }
    FlameLight far_floor = on_floor;                                                           /* a floor beyond the reach gets no pool */
    far_floor.floor_y = CY + reach + 6;
    pad_clear(&with);
    flame_light_under(with.renderer, &with.sheet.lighting, &far_floor);
    pad_clear(&without);
    flame_light_under(without.renderer, &without.sheet.lighting, &in_air);
    CHECK(differing(&with, &without) == 0);
    pad_close(&with);
    pad_close(&without);
}

static void test_the_heart_the_cross_the_twinkle_and_the_embers_are_over_the_flame(void)
{
    Pad base;
    Pad pad;
    CHECK(pad_open(&base) && pad_open(&pad));
    pad_clear(&base);
    FlameLight flame = { CX, CY, FLAME_TORCH, 1.0f, 0.1f, 0.0f, -1, 1.0f, 0 };                  /* time 0.1, seed 0: the twinkle is on its beat */
    flame_light_over(base.renderer, &base.sheet.lighting, &flame);
    CHECK(bright(px(&base, CX, CY)) > 380);                                                    /* white-hot at the heart */
    CHECK(bright(px(&base, CX + 10, CY)) > 0 && bright(px(&base, CX - 10, CY)) > 0);           /* the arms of the cross, both sides... */
    CHECK(bright(px(&base, CX, CY - 14)) > 0 && bright(px(&base, CX, CY + 6)) > 0);            /* ...up (longer) and down (shorter) */
    CHECK(bright(px(&base, CX, CY + 14)) == 0);                                                /* the down arm ends well short of the up one */
    CHECK(bright(px(&base, CX + 3, CY + 3)) > 0);                                              /* the twinkle's diagonal */
    pad_clear(&pad);
    flame.time = 0.6f;                                                                         /* off its beat */
    flame_light_over(pad.renderer, &pad.sheet.lighting, &flame);
    CHECK(bright(px(&pad, CX + 3, CY + 3)) < bright(px(&base, CX + 3, CY + 3)));
    flame.embers = MAX_FLAME_EMBERS;
    int seen = 0;
    for (float t = 0.0f; t < 3.0f; t += 0.037f) {                                              /* sparks rise, gutter and go out over time */
        flame.time = t;
        pad_clear(&pad);
        flame_light_over(pad.renderer, &pad.sheet.lighting, &flame);
        int above = 0;
        for (int y = 0; y < CY - 9; y++) {                                                     /* (above the heart, beside the up arm) */
            for (int x = CX - 12; x <= CX + 12; x++) {
                above += x != CX && px(&pad, x, y) != BG ? 1 : 0;
            }
        }
        seen += above > 0 ? 1 : 0;
    }
    CHECK(seen > 10);                                                                          /* (only embers are there) */
    pad_close(&base);
    pad_close(&pad);
}

static void test_the_embers_are_as_many_as_asked_and_every_flame_hardest_burning_stays_inside_its_radius(void)
{
    Pad none;
    Pad some;
    CHECK(pad_open(&none) && pad_open(&some));
    FlameLight flame = { CX, CY, FLAME_TORCH, 1.0f, 0.77f, 0.0f, -1, 1.0f, 0 };
    pad_clear(&none);
    flame_light_over(none.renderer, &none.sheet.lighting, &flame);
    flame.embers = 99;                                                                          /* (clamped to the most there are) */
    pad_clear(&some);
    flame_light_over(some.renderer, &some.sheet.lighting, &flame);
    CHECK(differing(&none, &some) > 0);
    for (int size = 0; size < FLAME_SIZES; size++) {
        const int reach = flame_light_reach((FlameSize)size);
        FlameLight big = { CX, CY, (FlameSize)size, 1.5f, 0.3f, 4.0f, CY + reach - 3, 1.0f, MAX_FLAME_EMBERS };   /* the hardest burning, with a floor right under it... */
        for (float t = 0.0f; t < 4.0f; t += 0.037f) {
            big.time = t;
            pad_clear(&some);
            flame_light_under(some.renderer, &some.sheet.lighting, &big);
            flame_light_over(some.renderer, &some.sheet.lighting, &big);
            CHECK(ink_outside(&some, reach) == 0);                                              /* ...paints nothing beyond the old radius */
        }
    }
    pad_close(&none);
    pad_close(&some);
}

void test_the_flame_light_drawn(void)
{
    test_the_flicker_stays_in_its_band_and_never_repeats_exactly();
    test_the_reaches_are_the_old_glows_radii();
    test_a_flame_that_does_not_burn_throws_no_light_and_one_that_does_lights_its_surroundings();
    test_the_pool_lies_on_the_ground_only_when_it_is_within_reach();
    test_the_heart_the_cross_the_twinkle_and_the_embers_are_over_the_flame();
    test_the_embers_are_as_many_as_asked_and_every_flame_hardest_burning_stays_inside_its_radius();
}
