/*
 * backdrop_workshop.[ch] - The scenery behind the Elf Workshop (see backdrop_workshop.h).
 */
#include "render/backdrop_workshop.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W BACKDROP_STRIP_W
#define TAU_F 6.28318531f

/* The hall at night: indigo overhead, a warm plum-brown at the floor where the lamps are. */
static const uint32_t k_sky[] = { 0x141432, 0x1c1a40, 0x261f4a, 0x32244e, 0x42284c, 0x522c46, 0x62323e, 0x743c38, 0x864a34 };
#define SKY_COUNT ((int)(sizeof k_sky / sizeof k_sky[0]))
static const uint32_t k_depths[4] = { 0x120a0c, 0x1e1010, 0x301a14, 0x44261a };

#define OUTLINE      0x140a0e
#define SIL_DARK     0x1c1220      /* the far machines: nearly the wall */
#define SIL          0x2a1a2e
#define SIL_LIT      0x4a2c36      /* the right-hand rim, lit by the lamps */
#define SIL_HI       0x7a4a3c
#define BEAM_DARK    0x0e0c1e
#define BEAM         0x1a1830
#define GLASS_TOP    0xb4dcf4
#define GLASS_MID    0x6a9ed0
#define GLASS_LOW    0x3a64a0
#define FRAME        0x0c0a18
#define BRASS_DARK   0x8a5a14
#define BRASS        0xd9a22e
#define BRASS_LIT    0xf6d062
#define BRASS_HI     0xfff2a8
#define WINDOW       0xffc258
#define IRON         0x42394e
#define IRON_LIT     0x645874

static void rect(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            if (px >= 0 && px < s->w && py >= 0 && py < s->h) {
                paint_put(s, px, py, rgb, 255);
            }
        }
    }
}

static uint32_t hash_of(int a, int b, uint32_t salt)
{
    return hash2(a, b, salt);
}

/* ---- The wall of the hall --------------------------------------------------------------------------------------- */

static SDL_Surface *paint_sky(int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    backdrop_paint_sky(s, k_sky, SKY_COUNT);
    backdrop_paint_depths(s, k_depths);
    return s;
}

/* ---- Far: roof trusses and frosted skylights ------------------------------------------------------------------- */

static void paint_skylight(SDL_Surface *s, int x, int top, int w, int h, uint32_t salt)
{
    rect(s, x - 2, top - 2, w + 4, h + 4, FRAME);
    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            const int row = py * 3 / h;
            uint32_t rgb = row == 0 ? GLASS_TOP : (row == 1 ? GLASS_MID : GLASS_LOW);
            if (bayer4(x + px, top + py) < ((py * 3) % h) * 16 / h && row < 2) {
                rgb = row == 0 ? GLASS_MID : GLASS_LOW;         /* dithered where the tones meet */
            }
            if (hash_of(px, py, salt) % 23u == 0) {
                rgb = GLASS_TOP;                                /* frost */
            }
            paint_put(s, x + px, top + py, rgb, 255);
        }
    }
    rect(s, x + w / 2, top, 1, h, FRAME);                       /* the muntins */
    rect(s, x, top + h / 3, w, 1, FRAME);
    rect(s, x, top + h * 2 / 3, w, 1, FRAME);
    for (int px = 0; px < w; px++) {                            /* the arched head: the corners are cut */
        const int cut = px < 3 ? 3 - px : (px >= w - 3 ? px - (w - 4) : 0);
        for (int py = 0; py < cut; py++) {
            paint_put(s, x + px, top + py, FRAME, 255);
        }
    }
}

static SDL_Surface *paint_skylights(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x += 88) {                     /* a truss every 88 px: two diagonals and a tie beam */
        for (int i = 0; i < 44; i++) {
            rect(s, x + i, 4 + i / 2, 2, 3, BEAM);
            rect(s, x + 88 - i, 4 + i / 2, 2, 3, BEAM);
        }
        rect(s, x, 2, 90, 4, BEAM);
        rect(s, x + 43, 4, 4, 70, BEAM_DARK);
    }
    for (int x = 12; x < STRIP_W - 40; x += 88) {               /* two skylights between the trusses */
        paint_skylight(s, x, 18, 24, 38, (uint32_t)x);
        paint_skylight(s, x + 48, 18, 24, 38, (uint32_t)x + 7u);
        for (int py = 58; py < 150; py++) {                     /* the moonlight falling from each: a dithered shaft */
            for (int side = 0; side < 2; side++) {
                const int cx = x + 12 + side * 48;
                const int half = 10 + (py - 58) / 5;
                for (int px = -half; px <= half; px++) {
                    if (bayer4(cx + px, py) < 3 - (py - 58) / 34 && (abs(px) * 5 / half) < 4) {
                        paint_put(s, cx + px, py, 0x6a8cc0, 70);
                    }
                }
            }
        }
    }
    return s;
}

/* ---- Mid: the silhouettes of the machines ------------------------------------------------------------------ */

#define HORIZON BACKDROP_HORIZON_Y

/* A body with a lit rim on its right edge and a dark left: the same light as everything else. */
static void sil_block(SDL_Surface *s, int x, int y, int w, int h)
{
    rect(s, x, y, w, h, SIL);
    rect(s, x, y, 2, h, SIL_DARK);
    rect(s, x + w - 2, y, 2, h, SIL_LIT);
    rect(s, x, y, w, 1, SIL_LIT);
}

static void sil_tank(SDL_Surface *s, int x, int h, uint32_t salt)
{
    const int w = 34;
    const int top = HORIZON - h;
    sil_block(s, x, top + 6, w, h - 6);
    for (int px = 0; px < w; px++) {                            /* the domed top */
        const int lift = (int)(5.0f * sqrtf(fmaxf(0.0f, 1.0f - (float)((px - w / 2) * (px - w / 2)) / (float)(w * w / 4))));
        rect(s, x + px, top + 6 - lift, 1, lift, px >= w - 3 ? SIL_LIT : SIL);
    }
    for (int band = top + 16; band < HORIZON - 6; band += 18) {  /* the iron bands with rivets */
        rect(s, x, band, w, 2, SIL_DARK);
        for (int px = 3; px < w - 2; px += 6) {
            paint_put(s, x + px, band, SIL_HI, 255);
        }
    }
    rect(s, x + 10, top + 24, 12, 12, SIL_DARK);                /* a lit porthole */
    rect(s, x + 11, top + 25, 10, 10, WINDOW);
    rect(s, x + 11, top + 25, 10, 2, 0xffe8a0);
    rect(s, x + 15, top + 25, 2, 10, SIL_DARK);
    rect(s, x + 11, top + 29, 10, 2, SIL_DARK);
    if (hash_of(x, 0, salt) % 2u == 0) {
        rect(s, x + w - 8, top - 18, 5, 18, SIL);               /* a stack with a lit lip */
        rect(s, x + w - 8, top - 18, 5, 1, SIL_LIT);
        rect(s, x + w - 9, top - 20, 7, 3, SIL_DARK);
    }
}

static void sil_shelf(SDL_Surface *s, int x, uint32_t salt)
{
    const int w = 56;
    const int h = 74;
    const int top = HORIZON - h;
    rect(s, x, top, 3, h, SIL_DARK);
    rect(s, x + w - 3, top, 3, h, SIL_LIT);
    for (int shelf = 0; shelf < 4; shelf++) {
        const int y = top + 4 + shelf * 18;
        rect(s, x, y + 14, w, 3, SIL_DARK);
        rect(s, x, y + 14, w, 1, SIL_LIT);
        for (int toy = 0; toy < 4; toy++) {                     /* toys: a ball, a block, a bear, a train */
            const int tx = x + 6 + toy * 12;
            switch (hash_of(shelf, toy, salt) % 4u) {
            case 0:
                for (int py = -4; py <= 4; py++) {
                    rect(s, tx + 4 - (int)sqrtf((float)(16 - py * py)), y + 9 + py, 2 * (int)sqrtf((float)(16 - py * py)) + 1, 1, SIL);
                }
                rect(s, tx + 6, y + 6, 2, 2, SIL_LIT);
                break;
            case 1:
                rect(s, tx, y + 6, 8, 8, SIL);
                rect(s, tx + 6, y + 6, 2, 8, SIL_LIT);
                break;
            case 2:
                rect(s, tx + 1, y + 7, 7, 7, SIL);                  /* the bear: a body... */
                rect(s, tx + 2, y + 3, 5, 5, SIL);                  /* ...a head... */
                rect(s, tx + 1, y + 2, 2, 2, SIL);                  /* ...and two ears */
                rect(s, tx + 6, y + 2, 2, 2, SIL_LIT);
                break;
            default:
                rect(s, tx, y + 9, 10, 5, SIL);                     /* the train: a carriage with a funnel */
                rect(s, tx + 1, y + 6, 3, 3, SIL);
                rect(s, tx + 8, y + 9, 2, 5, SIL_LIT);
                break;
            }
        }
    }
    rect(s, x + w / 2 - 6, top - 10, 12, 8, SIL);               /* a hanging lamp above: its glass lit */
    rect(s, x + w / 2 - 5, top - 9, 10, 5, WINDOW);
    rect(s, x + w / 2 - 1, top - 12, 2, 3, SIL_DARK);
}

static void sil_press(SDL_Surface *s, int x)
{
    sil_block(s, x, HORIZON - 56, 10, 56);                      /* a press frame: two posts, a head and a table */
    sil_block(s, x + 36, HORIZON - 56, 10, 56);
    sil_block(s, x, HORIZON - 62, 46, 10);
    sil_block(s, x + 14, HORIZON - 52, 18, 16);                 /* the head */
    rect(s, x + 20, HORIZON - 36, 6, 14, SIL_DARK);             /* the ram */
    sil_block(s, x + 4, HORIZON - 14, 38, 14);
    rect(s, x + 38, HORIZON - 70, 4, 8, WINDOW);                /* a warning lamp */
}

static SDL_Surface *paint_machines(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    int x = 10;
    int n = 0;
    while (x < STRIP_W - 80) {
        const uint32_t h = hash_of(n, 5, 0x3a91u);
        switch (h % 3u) {
        case 0:
            sil_tank(s, x, 74 + (int)(h >> 8) % 34, h);
            x += 34 + 26 + (int)(h >> 16) % 24;
            break;
        case 1:
            sil_shelf(s, x, h);
            x += 56 + 24 + (int)(h >> 16) % 24;
            break;
        default:
            sil_press(s, x);
            x += 46 + 30 + (int)(h >> 16) % 24;
            break;
        }
        n++;
    }
    static const uint32_t k_lit_windows[] = { WINDOW, 0xffe8a0 };
    soft_glow_lit(s, k_lit_windows, 2, 11, WINDOW, 90.0f);
    return s;
}

/* ---- The cogs: brass, turning slowly behind the machines --------------------------------------------------------- */

static const int k_cog_radius[WORKSHOP_COG_KINDS] = { 24, 14 };
static const int k_cog_teeth[WORKSHOP_COG_KINDS] = { 12, 8 };

/* Is the pixel (dx, dy) from the cog's middle part of the cog turned by `turn` radians? */
static bool cog_solid(int kind, float dx, float dy, float turn)
{
    const float radius = (float)k_cog_radius[kind];
    const float body = radius * 0.8f;
    const float r = sqrtf(dx * dx + dy * dy);
    const float a = atan2f(dy, dx) - turn;
    if (r < radius * 0.22f) {
        return false;                                           /* the axle hole */
    }
    if (r <= body) {
        if (r > radius * 0.62f) {
            return true;                                        /* the rim */
        }
        const float spokes = fabsf(sinf(a * 3.0f));             /* six spokes */
        return r < radius * 0.34f || spokes < 0.34f;
    }
    if (r <= radius) {
        const float tooth = fmodf(fmodf(a * (float)k_cog_teeth[kind] / TAU_F, 1.0f) + 1.0f, 1.0f);
        return tooth < 0.5f;
    }
    return false;
}

static SDL_Surface *paint_cog(int kind, int frame)
{
    const int size = 2 * k_cog_radius[kind] + 6;
    SDL_Surface *s = paint_surface(size, size);
    if (s == NULL) {
        return NULL;
    }
    const float turn = TAU_F / (float)k_cog_teeth[kind] * (float)frame / (float)WORKSHOP_COG_FRAMES;
    const float mid = (float)size / 2.0f;
    for (int py = 0; py < size; py++) {
        for (int px = 0; px < size; px++) {
            const float dx = (float)px + 0.5f - mid;
            const float dy = (float)py + 0.5f - mid;
            if (!cog_solid(kind, dx, dy, turn)) {
                continue;
            }
            const bool edge = !cog_solid(kind, dx - 1.0f, dy, turn) || !cog_solid(kind, dx + 1.0f, dy, turn) ||
                              !cog_solid(kind, dx, dy - 1.0f, turn) || !cog_solid(kind, dx, dy + 1.0f, turn);
            const float lit = (dx - dy) / (float)k_cog_radius[kind];        /* the light is upper right */
            uint32_t rgb = lit > 0.55f ? BRASS_LIT : (lit > 0.0f ? BRASS : (lit > -0.6f ? BRASS_DARK : 0x5a3a10));
            if (edge && lit <= 0.0f) {
                rgb = OUTLINE;
            } else if (edge) {
                rgb = lit > 0.55f ? BRASS_HI : BRASS_LIT;
            }
            paint_put(s, px, py, rgb, 255);
        }
    }
    return s;
}

/* ---- Near: brass pipes, gauges, valve wheels, the string of lights ------------------------------------------------ */

static void pipe_run(SDL_Surface *s, int x, int y, int len, int thick)
{
    for (int k = 0; k < thick; k++) {
        const uint32_t rgb = k == 0 ? OUTLINE : (k == 1 ? BRASS_HI : (k < thick / 2 ? BRASS_LIT : (k == thick - 1 ? OUTLINE : (k == thick - 2 ? BRASS_DARK : BRASS))));
        rect(s, x, y + k, len, 1, rgb);
    }
    for (int fx = x + 14; fx < x + len - 4; fx += 40) {         /* flanges with bolts */
        rect(s, fx, y - 2, 5, thick + 4, BRASS_DARK);
        rect(s, fx, y - 2, 1, thick + 4, OUTLINE);
        rect(s, fx + 4, y - 2, 1, thick + 4, OUTLINE);
        rect(s, fx + 2, y - 1, 1, 1, BRASS_HI);
        rect(s, fx + 2, y + thick, 1, 1, BRASS_HI);
    }
}

static void pipe_drop(SDL_Surface *s, int x, int y, int len, int thick)
{
    for (int k = 0; k < thick; k++) {
        const uint32_t rgb = k == 0 ? OUTLINE : (k == thick - 1 ? OUTLINE : (k == thick - 2 ? BRASS_DARK : (k >= thick / 2 ? BRASS_LIT : BRASS)));
        rect(s, x + k, y, 1, len, rgb);
    }
}

static void gauge(SDL_Surface *s, int cx, int cy, int radius, uint32_t salt)
{
    for (int py = -radius - 3; py <= radius + 3; py++) {                /* a thick brass bezel round a pale dial */
        for (int px = -radius - 3; px <= radius + 3; px++) {
            const int d2 = px * px + py * py;
            if (d2 > (radius + 3) * (radius + 3)) {
                continue;
            }
            uint32_t rgb;
            if (d2 > (radius + 2) * (radius + 2)) {
                rgb = OUTLINE;
            } else if (d2 > (radius - 0) * (radius - 0)) {
                rgb = px - py > 0 ? BRASS_HI : (px - py > -3 ? BRASS : BRASS_DARK);
            } else {
                rgb = py > radius / 2 ? 0xc8bca0 : 0xf6efd8;            /* the dial, shaded toward the foot */
            }
            paint_put(s, cx + px, cy + py, rgb, 255);
        }
    }
    const float angle = 3.7f + 2.0f * (float)(hash_of(cx, cy, salt) % 100u) / 100.0f;      /* the needle's rest: somewhere on the upper arc */
    for (int i = 0; i <= radius - 2; i++) {
        const int nx = cx + (int)lroundf(cosf(angle) * (float)i);
        const int ny = cy + (int)lroundf(sinf(angle) * (float)i);
        paint_put(s, nx, ny, i > radius / 2 ? 0xe83a30 : 0x7a1818, 255);
    }
    rect(s, cx - 1, cy - 1, 2, 2, OUTLINE);
    for (int tick = 0; tick < 7; tick++) {                              /* the scale along the upper arc, the last ticks red */
        const float t = 3.5f + 0.4f * (float)tick;
        paint_put(s, cx + (int)lroundf(cosf(t) * (float)(radius - 1)), cy + (int)lroundf(sinf(t) * (float)(radius - 1)), tick >= 5 ? 0xc0242c : OUTLINE, 255);
    }
    rect(s, cx - 3, cy + radius / 2, 6, 1, 0x9a8c70);                   /* a printed label under the hub */
}

static void wheel(SDL_Surface *s, int cx, int cy, int radius)
{
    for (int a = 0; a < 360; a += 4) {
        const float t = (float)a * 0.0174533f;
        paint_put(s, cx + (int)(cosf(t) * (float)radius), cy + (int)(sinf(t) * (float)radius), (a < 90 || a > 270) ? 0xd8343c : 0x8a1c2e, 255);
        paint_put(s, cx + (int)(cosf(t) * (float)(radius - 1)), cy + (int)(sinf(t) * (float)(radius - 1)), 0xff7a72, 255);
    }
    for (int spoke = 0; spoke < 4; spoke++) {
        const float t = (float)spoke * 0.7854f;
        for (int i = -radius + 1; i < radius; i++) {
            paint_put(s, cx + (int)(cosf(t) * (float)i), cy + (int)(sinf(t) * (float)i), 0xb8282e, 255);
        }
    }
    rect(s, cx - 1, cy - 1, 3, 3, BRASS_LIT);
}

static SDL_Surface *paint_pipes(WorkshopBackdrop *bd)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    pipe_run(s, 0, 30, STRIP_W, 7);                             /* the high run, across the whole strip so it wraps */
    pipe_run(s, 0, 86, STRIP_W, 5);                             /* a thinner one below */
    for (int x = 54, n = 0; x < STRIP_W - 40; x += 118 + (int)hash_of(n, 1, 0x9a1u) % 60, n++) {
        const int len = 30 + (int)(hash_of(n, 2, 0x9a1u) % 40u);
        pipe_drop(s, x, 37, len, 6);                            /* a drop from the high run... */
        if (n % 2 == 0) {
            gauge(s, x + 3, 37 + len + 9, 8, (uint32_t)n);
        } else {
            wheel(s, x + 3, 37 + len + 8, 7);
        }
    }
    bd->bulb_count = 0;
    const int sag = 18;                                         /* the string of lights: a catenary between two hooks every 132 px */
    for (int x0 = 0; x0 < STRIP_W; x0 += 132) {
        for (int i = 0; i <= 132; i++) {
            const float u = (float)i / 132.0f;
            const int y = 8 + (int)((1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)) * (float)sag);
            paint_put(s, (x0 + i) % STRIP_W, y, 0x0c0a12, 255);
        }
        for (int b = 1; b < 6 && bd->bulb_count < WORKSHOP_BULBS; b++) {
            const float u = (float)b / 6.0f;
            const int bx = (x0 + b * 22) % STRIP_W;
            const int by = 8 + (int)((1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f)) * (float)sag) + 1;
            static const uint32_t k_bulb[4] = { 0xff4a52, 0xffd24a, 0x2ee0c8, 0x6ae060 };
            const uint32_t rgb = k_bulb[(b + x0 / 132) % 4];
            rect(s, bx - 1, by, 3, 3, rgb);
            rect(s, bx, by + 3, 1, 1, rgb);
            paint_put(s, bx, by, 0xffffff, 255);
            paint_put(s, bx, by - 1, 0x0c0a12, 255);
            bd->bulb_x[bd->bulb_count] = bx;
            bd->bulb_y[bd->bulb_count] = by + 1;
            bd->bulb_count++;
        }
    }
    return s;
}

/* ---- Making it, and drawing it --------------------------------------------------------------------------------------- */

enum { LAYER_SKYLIGHTS, LAYER_MIST, LAYER_MACHINES, LAYER_STEAM, LAYER_PIPES };

bool backdrop_workshop_create(WorkshopBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_sky(view_w));
    bool ok = bd->sky != NULL;
    for (int kind = 0; kind < WORKSHOP_COG_KINDS && ok; kind++) {
        for (int frame = 0; frame < WORKSHOP_COG_FRAMES && ok; frame++) {
            bd->cogs[kind][frame] = paint_texture(renderer, paint_cog(kind, frame));
            ok = bd->cogs[kind][frame] != NULL;
        }
    }
    for (int i = 0; i < WORKSHOP_COGS; i++) {                   /* spread along the strip, high up where the machines leave the wall free */
        bd->cog_x[i] = 70 + i * (STRIP_W - 140) / (WORKSHOP_COGS - 1);
        bd->cog_kind[i] = i % 3 == 1 ? 1 : 0;
        bd->cog_y[i] = 62 + (int)(hash_of(i, 3, 0xc06u) % 28u);
        bd->cog_dir[i] = i % 2 == 0 ? 1 : -1;
    }
    ok = ok &&
        backdrop_layer_make(&bd->layers[LAYER_SKYLIGHTS], renderer, paint_skylights(), 8, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MIST], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 40, 26, 0xc88a60, 60, 0.9f), 16, 2.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_MACHINES], renderer, paint_machines(), WORKSHOP_MACHINES_LAYER_PERCENT, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_STEAM], renderer, backdrop_build_mist(BACKDROP_HORIZON_Y - 8, 14, 0xffe2c0, 110, 2.0f), 44, -3.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_PIPES], renderer, paint_pipes(bd), 52, 0.0f);
    if (!ok) {
        backdrop_workshop_destroy(bd);
    }
    return ok;
}

void backdrop_workshop_destroy(WorkshopBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int kind = 0; kind < WORKSHOP_COG_KINDS; kind++) {
        for (int frame = 0; frame < WORKSHOP_COG_FRAMES; frame++) {
            if (bd->cogs[kind][frame] != NULL) {
                SDL_DestroyTexture(bd->cogs[kind][frame]);
            }
        }
    }
    for (int i = 0; i < WORKSHOP_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

#define HEAT_STEPS 6                                /* the hall warms in this many steps, not a smooth wash */

/* The colour a texture is multiplied by at `heat` (0..100): white to a glowing amber, in HEAT_STEPS steps. */
static void heat_tint(SDL_Texture *texture, int heat)
{
    const int step = clampi(heat, 0, 100) * HEAT_STEPS / 100;
    SDL_SetTextureColorMod(texture, 255, (Uint8)(255 - step * 12), (Uint8)(255 - step * 30));
}

static void draw_cogs(SDL_Renderer *renderer, const WorkshopBackdrop *bd, int camera_px, float time, int heat)
{
    const ParallaxLayer *machines = &bd->layers[LAYER_MACHINES];
    const int shift = (camera_px * machines->speed_percent / 100) % machines->width;
    for (int i = 0; i < WORKSHOP_COGS; i++) {
        const int kind = bd->cog_kind[i];
        const int size = 2 * k_cog_radius[kind] + 6;
        const int turns = (int)floorf(time * 3.0f * (float)bd->cog_dir[i]);      /* frames, one tooth every WORKSHOP_COG_FRAMES */
        const int frame = ((turns % WORKSHOP_COG_FRAMES) + WORKSHOP_COG_FRAMES) % WORKSHOP_COG_FRAMES;
        const int at = ((bd->cog_x[i] - shift) % machines->width + machines->width) % machines->width;
        for (int x = at - machines->width; x < bd->view_w + size; x += machines->width) {
            if (x < -size) {
                continue;
            }
            SDL_Texture *texture = bd->cogs[kind][frame];
            SDL_SetTextureColorMod(texture, 150, (Uint8)(130 - heat / 8), (Uint8)(120 - heat / 4));        /* behind the machines' haze */
            const SDL_Rect dst = { x - size / 2, bd->cog_y[i] - size / 2, size, size };
            SDL_RenderCopy(renderer, texture, NULL, &dst);
        }
    }
}

void backdrop_workshop_draw(SDL_Renderer *renderer, const WorkshopBackdrop *bd, const Lighting *lighting, int camera_px, float time, int heat, float lamps)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    heat_tint(bd->sky, heat);
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    for (int i = 0; i < WORKSHOP_BACKDROP_LAYERS; i++) {
        heat_tint(bd->layers[i].texture, heat);
        if (i == LAYER_MACHINES) {
            draw_cogs(renderer, bd, camera_px, time, heat);     /* behind the machines, in front of the wall */
        }
        backdrop_layer_draw(renderer, &bd->layers[i], camera_px, time, bd->view_w);
    }
    const ParallaxLayer *pipes = &bd->layers[LAYER_PIPES];
    const int shift = (camera_px * pipes->speed_percent / 100) % pipes->width;
    for (int i = 0; i < bd->bulb_count; i++) {                  /* the lights twinkle */
        const int at = ((bd->bulb_x[i] - shift) % pipes->width + pipes->width) % pipes->width;
        for (int x = at - pipes->width; x < bd->view_w + 8; x += pipes->width) {
            if (x >= -8) {
                lighting_glow(renderer, lighting, GLOW_WARM, x, bd->bulb_y[i], (int)((48.0f + 22.0f * sinf(time * 2.6f + (float)i * 1.9f)) * lamps));
            }
        }
    }
}
