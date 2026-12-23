/*
 * test_soft_glow.c - The one glow of the game (render/soft_glow.h; the user, 2026-12-23: every sun, moon, flame, lamp and window glows as the Cold Cemetery's moon does): strongest at the edge of the
 * thing, dying away along one curve to nothing with no step bigger than SOFT_GLOW_STEP, never over the thing itself; and the pieces that shed it: the dark's veil, the tinted glow textures, the lamps of the house.
 */
#include <string.h>

#include "core/config.h"
#include "render/draw_layer.h"
#include "render/draw_room.h"
#include "render/paint.h"
#include "render/soft_glow.h"
#include "render/sprites.h"
#include "sdl_check.h"

#define W 160
#define H 120
#define LIGHT 0xc08040u
#define LIT 0xffd000u

static int bright(uint32_t rgb)
{
    return (int)(rgb_r(rgb) + rgb_g(rgb) + rgb_b(rgb));
}

static uint32_t at(const SDL_Surface *s, int x, int y)
{
    uint32_t rgb = 0;
    int alpha = 0;
    (void)paint_get(s, x, y, &rgb, &alpha);
    return rgb;
}

static int alpha_at(const SDL_Surface *s, int x, int y)
{
    uint32_t rgb = 0;
    int alpha = 0;
    (void)paint_get(s, x, y, &rgb, &alpha);
    return alpha;
}

/* The mean of a 4 x 4 block of the curve, which evens the dither out. */
static float mean(float left, float peak)
{
    int sum = 0;
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            const int alpha = soft_glow_alpha(left, peak, x, y);
            CHECK(alpha % SOFT_GLOW_STEP == 0);
            sum += alpha;
        }
    }
    return (float)sum / 16.0f;
}

static void test_the_curve(void)
{
    CHECK(mean(0.0f, 200.0f) == 0.0f && mean(-1.0f, 200.0f) == 0.0f);
    CHECK(mean(1.0f, 200.0f) == 200.0f && mean(2.0f, 200.0f) == 200.0f);
    float last = 0.0f;
    for (int i = 1; i <= 50; i++) {                                          /* it only rises toward the thing, and never in a jump */
        const float now = mean((float)i / 50.0f, 84.0f);
        CHECK(now >= last && now - last <= (float)SOFT_GLOW_STEP * 1.5f);
        last = now;
    }
    CHECK(soft_glow_add_rgb(0x102030u, 0xffffffu, 0) == 0x102030u);
    CHECK(soft_glow_add_rgb(0xf0f0f0u, 0xffffffu, 255) == 0xffffffu);
    CHECK(soft_glow_add_rgb(0x000000u, LIGHT, 255) == LIGHT);
}

static void test_an_orb_on_a_surface(void)
{
    SDL_Surface *s = paint_surface(W, H);
    CHECK(s != NULL);
    if (s == NULL) {
        return;
    }
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            paint_put(s, x, y, 0x101020u, x < 120 ? 255 : 0);
        }
    }
    soft_glow_orb(s, 80, 60, 10, LIGHT);
    CHECK(at(s, 80, 60) != 0x101020u);                                        /* its face is lit... */
    CHECK(bright(at(s, 80, 60)) + 4 * SOFT_GLOW_STEP >= bright(at(s, 91, 60)));   /* ...as much as its edge */
    CHECK(bright(at(s, 92, 60)) > bright(at(s, 105, 60)));
    CHECK(bright(at(s, 105, 60)) > bright(0x101020u));
    CHECK(at(s, 80, 2) == 0x101020u);                                         /* gone by its reach: 10 + 40 */
    CHECK(at(s, 122, 60) == LIGHT && alpha_at(s, 122, 60) > 0 && alpha_at(s, 122, 60) < 40);   /* over nothing, a veil of the light */
    soft_glow_orb(s, 0, 0, 10, LIGHT);                                        /* part of it off the surface */
    CHECK(bright(at(s, 14, 0)) > bright(0x101020u));
    SDL_FreeSurface(s);
}

static void test_what_is_lit_on_a_surface(void)
{
    SDL_Surface *s = paint_surface(W, H);
    CHECK(s != NULL);
    if (s == NULL) {
        return;
    }
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            paint_put(s, x, y, 0x101020u, y < 100 ? 255 : 0);
        }
    }
    paint_put(s, 1, 50, LIT, 255);                                            /* a window at the side of the strip */
    paint_put(s, 80, 98, LIT, 255);                                           /* one over nothing */
    paint_put(s, 40, 20, LIT, 128);                                           /* a faint pixel of the colour is no window */
    static const uint32_t k_lit[] = { 0x123456u, LIT };
    soft_glow_lit(NULL, k_lit, 2, 8, LIGHT, 100.0f);
    soft_glow_lit(s, NULL, 2, 8, LIGHT, 100.0f);
    CHECK(at(s, 3, 50) == 0x101020u);
    soft_glow_lit(s, k_lit, 2, 8, LIGHT, 100.0f);
    CHECK(at(s, 1, 50) == LIT);
    CHECK(bright(at(s, 2, 50)) > bright(at(s, 6, 50)) && bright(at(s, 6, 50)) > bright(0x101020u));
    CHECK(bright(at(s, W - 1, 50)) > bright(0x101020u));                      /* it goes round the sides */
    CHECK(at(s, 11, 50) == 0x101020u && at(s, 1, 61) == 0x101020u);           /* and no farther than its reach */
    CHECK(at(s, 80, 101) == LIGHT && alpha_at(s, 80, 101) > 0);
    CHECK(at(s, 42, 20) == 0x101020u);
    SDL_FreeSurface(s);
}

typedef struct Pad {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
} Pad;

static void clear(Pad *p, int grey)
{
    SDL_SetRenderDrawColor(p->renderer, (Uint8)grey, (Uint8)grey, (Uint8)grey, 255);
    SDL_RenderClear(p->renderer);
}

static uint32_t px(const Pad *p, int x, int y)
{
    SDL_RenderPresent(p->renderer);
    return ((const Uint32 *)p->surface->pixels)[y * p->surface->w + x] & 0xffffffu;
}

static void test_drawn_on_the_screen(Pad *p)
{
    const SDL_Rect box = { 70, 50, 10, 8 };
    clear(p, 16);
    soft_glow_draw(p->renderer, box, 9, LIGHT, 120.0f);
    CHECK(px(p, 74, 54) == 0x101010u);                                        /* not over the thing */
    CHECK(bright(px(p, 80, 54)) > bright(px(p, 85, 54)) && bright(px(p, 85, 54)) > bright(0x101010u));
    CHECK(px(p, 92, 54) == 0x101010u);

    clear(p, 200);                                                            /* the dark's veil, with no sheet open */
    draw_layer_veil(p->renderer, 5, 5, 0x000000u, 128);
    CHECK(bright(px(p, 5, 5)) < bright(0x808080u) && bright(px(p, 5, 5)) > bright(0x404040u));
    CHECK(px(p, 6, 5) == 0xc8c8c8u);
    draw_layer_begin(p->surface->w);
    draw_layer_veil(p->renderer, 7, 7, 0x000000u, 255);
    draw_layer_veil(p->renderer, -1, 7, 0x000000u, 255);
    draw_layer_veil(p->renderer, 7, SCREEN_H, 0x000000u, 255);
    draw_layer_end(p->renderer);
    CHECK(px(p, 7, 7) == 0x000000u && px(p, 8, 7) == 0xc8c8c8u);
}

static void test_the_tinted_glows_and_the_lamps(Pad *p)
{
    SpriteSheet sheet;
    CHECK(sprites_create(&sheet, p->renderer, p->surface->w));
    clear(p, 0);
    lighting_glow_tinted(p->renderer, &sheet.lighting, GLOW_BULB, 40, 40, 0xff0000u, 255);
    CHECK(rgb_r(px(p, 40, 40)) > 200 && rgb_g(px(p, 40, 40)) == 0 && rgb_b(px(p, 40, 40)) == 0);
    CHECK(px(p, 52, 40) == 0x000000u);
    clear(p, 0);
    lighting_glow(p->renderer, &sheet.lighting, GLOW_BULB, 40, 40, 255);      /* the tint does not stay on the texture */
    CHECK(rgb_g(px(p, 40, 40)) > 200);

    const RoomLights *lights = &sheet.rooms[HOUSE_LIVING_ROOM].lights;
    const RoomLight *lamp = NULL;
    int lamps = 0;
    for (int i = 0; i < lights->count; i++) {
        if (!lights->items[i].glow && lights->items[i].rate == 0.0f) {
            lamp = &lights->items[i];
            lamps++;
        }
    }
    CHECK(lamps == 3);                                                        /* the floor lamp's three heads */
    if (lamp != NULL) {
        const int camera = lamp->x - 60;
        draw_room(p->renderer, &sheet, HOUSE_LIVING_ROOM, camera, 0.0f);
        const uint32_t near = px(p, 72, lamp->y);
        draw_room(p->renderer, &sheet, HOUSE_LIVING_ROOM, camera, 7.0f);
        CHECK(px(p, 72, lamp->y) == near);                                    /* it burns steadily */
    }
    sprites_destroy(&sheet);
}

void test_the_one_glow(void)
{
    test_the_curve();
    test_an_orb_on_a_surface();
    test_what_is_lit_on_a_surface();
    Pad p = { SDL_CreateRGBSurfaceWithFormat(0, MIN_SCREEN_W, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888), NULL };
    p.renderer = p.surface != NULL ? SDL_CreateSoftwareRenderer(p.surface) : NULL;
    CHECK(p.renderer != NULL);
    if (p.renderer != NULL) {
        test_drawn_on_the_screen(&p);
        test_the_tinted_glows_and_the_lamps(&p);
    }
    SDL_DestroyRenderer(p.renderer);
    SDL_FreeSurface(p.surface);
}
