/*
 * backdrop_halls.[ch] - The scenery behind the Snow Queen's Halls (see backdrop_halls.h).
 */
#include "render/backdrop_halls.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"

enum { LAYER_VAULT, LAYER_ARCADE, LAYER_NEAR };

#define VAULT_PERIOD   176          /* 6 bays to a strip */
#define ARCADE_PERIOD  132          /* 8 */
#define NEAR_PERIOD    352          /* 3 */
#define VAULT_SPEED    8
#define ARCADE_SPEED   22
#define NEAR_SPEED     44
#define WINDOW_HALF    40
#define WINDOW_TOP     34
#define WINDOW_SILL    150

static void put(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    backdrop_put_wrapped(s, x, y, rgb, 255);
}

static void box(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            put(s, x + dx, y + dy, rgb);
        }
    }
}

/* The half width of a pointed arch `half` wide at `dy` rows under its apex. */
static int arch_half(int half, int dy)
{
    if (dy >= half + half / 3) {
        return half;
    }
    const float v = (float)(half + half / 3 - dy) / (float)(half + half / 3);
    return (int)lroundf((float)half * sqrtf(1.0f - v * v * v));
}

/* A tall window of the far wall: pale winter sky, two ranges of far peaks, silver tracery. */
static void window(SDL_Surface *s, int cx)
{
    static const uint32_t k_sky[5] = { 0x7c98d8, 0x92b0e4, 0xa8c8ec, 0xc4dcf2, 0xdcecf8 };
    for (int y = WINDOW_TOP - 4; y < WINDOW_SILL + 4; y++) {
        const int outer = arch_half(WINDOW_HALF + 4, y - (WINDOW_TOP - 4));
        const int inner = y >= WINDOW_TOP && y < WINDOW_SILL ? arch_half(WINDOW_HALF, y - WINDOW_TOP) : -1;
        for (int dx = -outer; dx <= outer; dx++) {
            if (inner >= 0 && abs(dx) <= inner) {
                const float t = (float)(y - WINDOW_TOP) / (float)(WINDOW_SILL - WINDOW_TOP) * 4.0f;
                const int band = (int)t;
                uint32_t rgb = k_sky[band + (band < 4 && (t - (float)band) * 16.0f > (float)bayer4(cx + dx, y) ? 1 : 0)];
                const int far = 108 + abs(((cx + dx) % 34) - 17) + (int)(hash2((cx + dx) / 9, 3, 11u) % 3u);
                const int near = 124 + abs(((cx + dx + 13) % 46) - 23) / 2 * 1;
                if (y > far) {
                    rgb = y < far + 3 ? 0xf0f8ff : 0x8ca0d0;
                }
                if (y > near) {
                    rgb = y < near + 3 ? 0xdce8fa : 0x6c7cb4;
                }
                const bool mullion = abs(dx) <= 1 || abs(abs(dx) - 20) == 0 || (y - WINDOW_TOP) % 30 == 24;
                const int rose = (dx * dx) + (y - WINDOW_TOP - 24) * (y - WINDOW_TOP - 24);
                if (mullion || (rose >= 100 && rose <= 140)) {
                    rgb = dx > 0 ? 0x8c90cc : 0x6c6cac;
                }
                put(s, cx + dx, y, rgb);
            } else {
                put(s, cx + dx, y, abs(dx) >= outer - 1 ? 0x3c3c7c : (dx > 0 ? 0xa4a8dc : 0x7c7cbc));
            }
        }
    }
    box(s, cx - WINDOW_HALF - 7, WINDOW_SILL + 4, 2 * WINDOW_HALF + 15, 3, 0x8c90cc);
    box(s, cx - WINDOW_HALF - 7, WINDOW_SILL + 7, 2 * WINDOW_HALF + 15, 2, 0x44448a);
}

/* Far: the wall, its windows, and the vault of crystal ribs springing over them. */
static SDL_Surface *paint_vault(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int bay = 0; bay < BACKDROP_STRIP_W / VAULT_PERIOD; bay++) {
        const int x = bay * VAULT_PERIOD;
        window(s, x + VAULT_PERIOD / 2);
        /* the ribs: two arcs crossing from the capital of each pier, with a faceted boss where they meet */
        for (int i = 0; i <= VAULT_PERIOD; i++) {
            const float t = (float)i / (float)VAULT_PERIOD;
            const int high = 52 - (int)lroundf(48.0f * sinf(3.1416f * t));
            const int cross = 52 - (int)lroundf(50.0f * t);
            const int back = 2 + (int)lroundf(50.0f * t);
            put(s, x + i, high, 0x9ca4dc);
            put(s, x + i, high + 1, 0x7478b8);
            put(s, x + i, high + 2, 0x44448c);
            put(s, x + i, cross, 0x6c70b0);
            put(s, x + i, cross + 1, 0x44448c);
            put(s, x + i, back, 0x6c70b0);
            put(s, x + i, back + 1, 0x44448c);
        }
        for (int r = -5; r <= 5; r++) {
            const int half = 5 - abs(r);
            box(s, x + VAULT_PERIOD / 2 - half, 27 + r, half + 1, 1, 0x8cc0ec);
            box(s, x + VAULT_PERIOD / 2 + 1, 27 + r, half, 1, 0xd8f0ff);
        }
        /* the pier between two windows */
        box(s, x - 9, 52, 18, BACKDROP_HORIZON_Y - 52, 0x54569c);
        box(s, x + 4, 52, 5, BACKDROP_HORIZON_Y - 52, 0x6e72b6);
        box(s, x - 9, 52, 4, BACKDROP_HORIZON_Y - 52, 0x40427e);
        box(s, x - 12, 50, 24, 5, 0x8c90cc);
        box(s, x - 12, 55, 24, 2, 0x44448a);
    }
    return s;
}

/* A banner on its silver rod: lilac or silver cloth, a snowflake worked on it, a swallow tail. */
static void banner(SDL_Surface *s, int cx, int top, int drop, bool silver)
{
    box(s, cx - 13, top, 27, 2, 0xb4bce0);
    box(s, cx - 14, top - 1, 2, 4, 0xe0e8ff);
    box(s, cx + 13, top - 1, 2, 4, 0xe0e8ff);
    for (int dy = 0; dy < drop; dy++) {
        const int notch = dy > drop - 10 ? (dy - (drop - 10)) : 0;
        for (int dx = -11; dx <= 11; dx++) {
            if (abs(dx) < notch) {
                continue;
            }
            const int fold = (dx + 22 + (int)lroundf(sinf((float)dy * 0.11f) * 1.5f)) % 8;
            uint32_t rgb = silver ? (fold < 3 ? 0x9ca4cc : (fold < 6 ? 0x848cb8 : 0x6c72a4)) : (fold < 3 ? 0x8c72bc : (fold < 6 ? 0x745ca8 : 0x5c488c));
            if (abs(dx) == 11 || abs(dx) == 9 || abs(dx) == notch) {
                rgb = silver ? 0xc4cce8 : 0xc0a060;
            }
            put(s, cx + dx, top + 2 + dy, rgb);
        }
    }
    const int cy = top + drop / 2 - 4;
    const uint32_t ink = silver ? 0xeaf0ff : 0xd8c890;
    for (int i = -6; i <= 6; i++) {
        put(s, cx, cy + i, ink);
        put(s, cx + i * 7 / 8, cy + i / 2, ink);
        put(s, cx + i * 7 / 8, cy - i / 2, ink);
    }
}

/* Middle: an arcade of slim fluted pillars; between them mirrored panels under a cornice, and a banner in every other bay. */
static SDL_Surface *paint_arcade(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int bay = 0; bay < BACKDROP_STRIP_W / ARCADE_PERIOD; bay++) {
        const int x = bay * ARCADE_PERIOD, mid = x + ARCADE_PERIOD / 2;
        /* the mirrored wall of the lower storey: two tall framed panes to a bay, the hall seen again in them, darker, with slanting gleams */
        for (int pane = 0; pane < 2; pane++) {
            const int left = x + 14 + pane * 54, wide = 50;
            box(s, left, 140, wide, BACKDROP_HORIZON_Y - 146, 0x8890c4);
            box(s, left + 1, 141, wide - 2, BACKDROP_HORIZON_Y - 148, 0x54589c);
            for (int y = 143; y < BACKDROP_HORIZON_Y - 9; y++) {
                for (int dx = 3; dx < wide - 3; dx++) {
                    const int gleam = (dx + y / 2 + bay * 23 + pane * 11) % 61;
                    uint32_t rgb = y < 166 ? 0x3c4488 : 0x343a7a;
                    if (gleam < 3) {
                        rgb = 0x6c80c0;
                    } else if (gleam == 6) {
                        rgb = 0x586cb0;
                    }
                    put(s, left + dx, y, rgb);
                }
            }
            for (int corner = 0; corner < 4; corner++) {                  /* a bead at each corner of the frame */
                box(s, left + (corner % 2 ? wide - 3 : 0), corner < 2 ? 140 : BACKDROP_HORIZON_Y - 9, 3, 3, 0xc8cce8);
            }
        }
        /* the pillar */
        for (int y = 96; y < BACKDROP_HORIZON_Y; y++) {
            for (int dx = -7; dx <= 7; dx++) {
                const int flute = (dx + 7) % 4;
                uint32_t rgb = dx > 3 ? 0x9498d0 : (dx < -3 ? 0x4c509c : 0x6c70b4);
                if (flute == 0 && abs(dx) < 6) {
                    rgb = 0x565aa4;
                }
                put(s, x + dx, y, rgb);
            }
        }
        box(s, x - 11, 92, 23, 4, 0xa0a4d8);
        box(s, x - 9, 96, 19, 3, 0x7478b8);
        box(s, x - 10, 92, 21, 1, 0xd0d8f8);
        box(s, x - 10, BACKDROP_HORIZON_Y - 8, 21, 8, 0x7478b8);
        box(s, x - 10, BACKDROP_HORIZON_Y - 8, 21, 1, 0xb0b8e8);
        /* the cornice with its icicle dentils */
        box(s, x, 86, ARCADE_PERIOD, 2, 0x9ca0d4);
        box(s, x, 88, ARCADE_PERIOD, 3, 0x5c60a8);
        box(s, x, 91, ARCADE_PERIOD, 1, 0x34367a);
        for (int i = 4; i < ARCADE_PERIOD; i += 6) {
            box(s, x + i, 91, 2, 2 + (int)(hash2(i, bay, 5u) % 4u), 0x7c84c0);
        }
        if (bay % 2 == 0) {
            banner(s, mid, 96, 44, bay % 4 == 0);
        }
    }
    return s;
}

/* Near: every few bays a fluted pillar (no plinth: it read as a ledge), a swag of frosted velvet drawn back from it; its head is lost in the vault above. Dark, so the play in front of it reads. */
static SDL_Surface *paint_near(void)
{
    SDL_Surface *s = paint_surface(BACKDROP_STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int bay = 0; bay < BACKDROP_STRIP_W / NEAR_PERIOD; bay++) {
        const int x = bay * NEAR_PERIOD + 40;
        /* the drape: hung from the top, gathered at a tie, falling to the floor beside the pillar */
        for (int y = 0; y < BACKDROP_HORIZON_Y; y++) {
            const int wide = y < 120 ? 40 - y * 28 / 120 : 12 + (y - 120) * 10 / 72;
            for (int dx = 0; dx < wide; dx++) {
                const int fold = (dx * 12 / (wide + 1) + (y < 120 ? y / 40 : 0)) % 3;
                uint32_t rgb = fold == 0 ? 0x4c2c6c : (fold == 1 ? 0x3a2258 : 0x2c1a48);
                if (dx == wide - 1) {
                    rgb = 0x8c78b8;
                } else if (dx == wide - 2 && (y % 3) == 0) {
                    rgb = 0x6c58a0;
                }
                if ((int)(hash2(dx, y, 23u) % 61u) == 0) {
                    rgb = 0x9ca0d8;                                 /* frost on the pile */
                }
                put(s, x + 9 + dx, y, rgb);
            }
        }
        for (int dx = 0; dx <= 13; dx++) {                                   /* the thin cord that gathers it, sagging across the folds */
            const int sag = (int)lroundf(3.0f * sinf(3.1416f * (float)dx / 13.0f));
            put(s, x + 9 + dx, 116 + sag, 0xc0a060);
            put(s, x + 9 + dx, 117 + sag, 0x6c5428);
        }
        /* the pillar */
        for (int y = 0; y < BACKDROP_HORIZON_Y; y++) {
            for (int dx = -12; dx <= 11; dx++) {
                uint32_t rgb = dx > 6 ? 0x6668a8 : (dx < -6 ? 0x2a2c60 : 0x42447e);
                if ((dx + 12) % 6 == 3) {
                    rgb = dx > 0 ? 0x54569a : 0x30326a;                 /* a flute... */
                } else if ((dx + 12) % 6 == 4) {
                    rgb = dx > 0 ? 0x7c80bc : 0x44468a;                 /* ...and its lit lip */
                }
                if (dx == -12 || dx == 11) {
                    rgb = 0x1e1c4c;
                }
                put(s, x + dx, y, rgb);
            }
        }
    }
    return s;
}

/* The dim of the hall behind everything: indigo overhead, violet at the floor, darker under it. */
static SDL_Surface *paint_dim(int view_w)
{
    static const uint32_t k_bands[] = { 0x262660, 0x2e3070, 0x383c80, 0x424890, 0x4c529c };
    static const uint32_t k_depths[4] = { 0x34387a, 0x282a66, 0x1e1e52, 0x161640 };
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s != NULL) {
        backdrop_paint_sky(s, k_bands, (int)(sizeof k_bands / sizeof k_bands[0]));
        backdrop_paint_depths(s, k_depths);
    }
    return s;
}

bool backdrop_halls_create(HallsBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_dim(view_w));
    const bool ok = bd->sky != NULL &&
        backdrop_layer_make(&bd->layers[LAYER_VAULT], renderer, paint_vault(), VAULT_SPEED, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_ARCADE], renderer, paint_arcade(), ARCADE_SPEED, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_NEAR], renderer, paint_near(), NEAR_SPEED, 0.0f);
    if (!ok) {
        backdrop_halls_destroy(bd);
    }
    return ok;
}

void backdrop_halls_destroy(HallsBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int i = 0; i < HALLS_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

static void dot(SDL_Renderer *renderer, int x, int y, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255);
    const SDL_Rect r = { x, y, 1, 1 };
    SDL_RenderFillRect(renderer, &r);
}

/* Snow falling past the far windows. */
static void window_snow(SDL_Renderer *renderer, int camera_px, float time, int view_w)
{
    const int scroll = camera_px * VAULT_SPEED / 100;
    for (int left = -(scroll % VAULT_PERIOD) - VAULT_PERIOD; left < view_w; left += VAULT_PERIOD) {
        const int cx = left + VAULT_PERIOD / 2;
        for (int i = 0; i < 16; i++) {
            const int span = WINDOW_SILL - WINDOW_TOP - 34;
            const int y = WINDOW_TOP + 30 + (int)fmodf(time * (7.0f + (float)(i % 5) * 2.0f) + (float)(i * 37), (float)span);
            const int x = cx - WINDOW_HALF + 4 + (i * 53) % (2 * WINDOW_HALF - 8) + (int)lroundf(sinf(time + (float)i) * 2.0f);
            if (x >= 0 && x < view_w && abs(x - cx) > 1 && abs(abs(x - cx) - 20) > 0) {
                dot(renderer, x, y, 0xffffff);
            }
        }
    }
}

/* Prism light thrown across the hall: thin slanting rainbows sliding slowly, very faint. */
static void rainbows(SDL_Renderer *renderer, int camera_px, float time, int view_w)
{
    static const uint32_t k_rainbow[5] = { 0xff70a8, 0xffb060, 0xfff088, 0x78f0b4, 0x78c0ff };
    const int span = view_w + 260;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int beam = 0; beam < 3; beam++) {
        const int at = (int)fmodf((float)(beam * 190) + time * 5.0f - (float)(camera_px / 6) + 100000.0f, (float)span) - 100;
        for (int y = 24 + beam * 14; y < 150 + beam * 10; y++) {
            for (int c = 0; c < 5; c++) {
                const int x = at + c * 2 - y / 2;
                SDL_SetRenderDrawColor(renderer, (Uint8)(k_rainbow[c] >> 16), (Uint8)(k_rainbow[c] >> 8), (Uint8)k_rainbow[c], (Uint8)((y + c) % 2 ? 34 : 62));
                const SDL_Rect r = { x, y, 2, 1 };
                SDL_RenderFillRect(renderer, &r);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void backdrop_halls_draw(SDL_Renderer *renderer, const HallsBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    (void)lighting;                                                     /* no lamps on the far walls */
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_VAULT], camera_px, time, bd->view_w);
    window_snow(renderer, camera_px, time, bd->view_w);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_ARCADE], camera_px, time, bd->view_w);
    rainbows(renderer, camera_px, time, bd->view_w);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_NEAR], camera_px, time, bd->view_w);
}
