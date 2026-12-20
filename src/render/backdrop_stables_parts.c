/*
 * backdrop_stables_parts.[ch] - The things that stand in Reindeer Stables' backdrop (see backdrop_stables_parts.h).
 */
#include "render/backdrop_stables_parts.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_parts.h"
#include "render/paint.h"

#define INK        0x120a10
#define BEAM       0x241410
#define BEAM_LIT   0x4a2e22
#define WALL       0x4a2a24
#define WALL_DARK  0x2c1a1c
#define WALL_LIT   0x6a3c2c
#define ROOF_DARK  0x1c1420
#define ROOF       0x30243a
#define ROOF_LIT   0x4c3c5c
#define SNOW       0xdce8f8
#define SNOW_SHADE 0x9cb0d4
#define AMBER      0xffc45a
#define AMBER_DEEP 0xd88a2c
#define AMBER_HOT  0xfff0b0
#define IRON       0x5a5a6c
#define IRON_LIT   0x9a9ab4
#define IRON_DARK  0x2a2a38

static int maxi(int a, int b)
{
    return a > b ? a : b;
}

static void box(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            backdrop_put_wrapped(s, x + dx, y + dy, rgb, 255);
        }
    }
}

static void dot(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    backdrop_put_wrapped(s, x, y, rgb, 255);
}

static const int k_bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

/* A round glow in bands: solid warm rings getting fainter outward (a pooled light, not scattered dots), with the dither only on the one-pixel seam between two bands so the edges are never hard. */
static void glow(SDL_Surface *s, int cx, int cy, int radius, uint32_t rgb)
{
    static const int k_alpha[6] = { 150, 104, 70, 44, 24, 10 };
    for (int y = cy - radius; y <= cy + radius; y++) {
        for (int x = cx - radius; x <= cx + radius; x++) {
            const float d = sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy)));
            if (d > (float)radius) {
                continue;
            }
            const float t = (d / (float)radius) * 6.0f;                   /* 0 at the middle .. 6 at the rim */
            int band = (int)t;
            if (band > 5) {
                band = 5;
            }
            const float into = t - (float)band;
            if (into > 0.78f && band < 5 && ((x + y) & 1) == 0) {
                band++;                                                   /* the seam: a checker of the next band's alpha */
            }
            const int wx = ((x % s->w) + s->w) % s->w;                      /* over a painted pixel it tints it (so a wall stays a wall); over nothing it is a translucent glow */
            uint32_t under;
            int under_alpha;
            if (!paint_get(s, wx, y, &under, &under_alpha)) {
                continue;
            }
            if (under_alpha == 255) {
                backdrop_put_wrapped(s, x, y, rgb_mix(under, rgb, k_alpha[band] * 255 / 255 * 7 / 10), 255);
            } else if (under_alpha == 0) {
                backdrop_put_wrapped(s, x, y, rgb, k_alpha[band]);
            }
        }
    }
}

/* ---- Fir -------------------------------------------------------------------------------------------------------------- */

void stables_paint_fir(SDL_Surface *s, int x, int base, int tall, int tone)
{
    static const uint32_t k_dark[3] = { 0x0c1a18, 0x0a1514, 0x08110f };
    static const uint32_t k_mid[3] = { 0x163a30, 0x112e26, 0x0d241e };
    static const uint32_t k_lit[3] = { 0x26584a, 0x1d4439, 0x15332a };
    static const uint32_t k_snow[3] = { 0xdce8f8, 0xa8bcdc, 0x7488b0 };
    const int trunk = maxi(2, tall / 12);
    box(s, x - trunk / 2, base - tall / 8, trunk, tall / 8, 0x2a1810);
    const int tiers = maxi(3, tall / 8);
    const int top = base - tall;
    const int body = tall - tall / 10;
    for (int row = 0; row < body; row++) {
        const int y = top + row;
        const float u = (float)row / (float)body;                       /* 0 at the tip, 1 at the skirt */
        const int tier = (int)(u * (float)tiers);
        const float in_tier = u * (float)tiers - (float)tier;           /* 0 at a tier's top, 1 at its drooping edge */
        const float half_cone = 1.0f + u * (float)tall * 0.27f;
        const float half = half_cone * (0.62f + 0.38f * in_tier);       /* each tier steps in under the one above it */
        const int w = (int)lroundf(half);
        for (int dx = -w; dx <= w; dx++) {
            const float edge = (float)dx / (float)(w > 0 ? w : 1);
            uint32_t c = k_mid[tone];
            if (edge > 0.35f) {
                c = k_lit[tone];                                        /* the right side catches the moon */
            } else if (edge < -0.45f) {
                c = k_dark[tone];
            }
            if (in_tier > 0.8f && (dx + row) % 3 == 0) {
                c = k_dark[tone];                                       /* the shadow under a drooping tier */
            }
            dot(s, x + dx, y, c);
        }
        if (in_tier < 0.28f && row > 1) {                               /* snow lies along the top of each tier, thicker on the lit side */
            for (int dx = -w / 2; dx <= w; dx++) {
                if (dx > 0 || (dx + row) % 2 == 0) {
                    dot(s, x + dx, y, dx > w / 2 ? k_snow[tone] : (tone == 0 ? 0xa8bcdc : k_lit[tone]));
                }
            }
        }
        if (in_tier > 0.9f && w > 2) {
            dot(s, x - w, y + 1, k_dark[tone]);                         /* a drooping tip at each edge */
            dot(s, x + w, y + 1, k_mid[tone]);
        }
    }
    dot(s, x, top - 1, k_snow[tone]);
    dot(s, x, top, k_snow[tone]);
}

/* ---- Lantern ---------------------------------------------------------------------------------------------------------- */

#define BRASS_LT   0xffe08a
#define BRASS_MID  0xc8923a
#define BRASS_DK   0x6a4418

/* An iron-and-brass storm lantern, 11 px wide and 19 high: a ringed cap with a finial, a collar, a body of four glass panes round a real flame (white heart, yellow body, a tongue of orange), lit from the upper right, a brass base on three feet. */
void stables_paint_lantern(SDL_Surface *s, int cx, int top, int radius)
{
    if (radius > 0) {
        glow(s, cx, top + 10, radius, AMBER);
    }
    dot(s, cx, top, INK);                                                       /* the finial */
    dot(s, cx, top + 1, IRON_LIT);
    for (int r = 0; r < 4; r++) {                                               /* the cap: a cone in four steps */
        const int half = 1 + r;
        for (int dx = -half; dx <= half; dx++) {
            const bool edge = dx == -half || dx == half;
            dot(s, cx + dx, top + 2 + r, edge ? INK : (dx >= half - 1 ? IRON_LIT : (dx <= -half + 1 ? IRON_DARK : IRON)));
        }
    }
    for (int dx = -5; dx <= 5; dx++) {                                          /* the collar */
        dot(s, cx + dx, top + 6, dx == -5 || dx == 5 ? INK : (dx > 2 ? BRASS_LT : (dx < -2 ? BRASS_DK : BRASS_MID)));
    }
    for (int r = 0; r < 8; r++) {                                               /* the body */
        const int y = top + 7 + r;
        for (int dx = -5; dx <= 5; dx++) {
            uint32_t c;
            if (dx == -5 || dx == 5) {
                c = INK;
            } else if (dx == -4 || dx == 4 || dx == 0) {
                c = dx == 4 ? BRASS_LT : (dx == 0 ? BRASS_MID : BRASS_DK);      /* the frame: two uprights and a mullion */
                if (dx == 0 && r >= 1 && r <= 6) {
                    c = AMBER_HOT;                                              /* the flame stands in the middle, in front of the mullion */
                }
            } else {
                const int d = abs(dx);                                           /* the glass, hotter near the flame */
                c = d <= 1 ? AMBER_HOT : (d == 2 ? AMBER : AMBER_DEEP);
                if (r == 0 || r == 7) {
                    c = d <= 1 ? AMBER : AMBER_DEEP;
                }
            }
            dot(s, cx + dx, y, c);
        }
    }
    dot(s, cx, top + 8, AMBER);                                                 /* the flame: a tongue of orange over a yellow body over a white heart */
    dot(s, cx, top + 9, AMBER_HOT);
    dot(s, cx, top + 10, 0xffffff);
    dot(s, cx, top + 11, 0xffffff);
    dot(s, cx, top + 12, AMBER_HOT);
    dot(s, cx + 1, top + 10, AMBER_HOT);
    dot(s, cx - 1, top + 11, AMBER_HOT);
    for (int dx = -5; dx <= 5; dx++) {                                          /* the base */
        dot(s, cx + dx, top + 15, dx == -5 || dx == 5 ? INK : (dx > 2 ? BRASS_LT : (dx < -2 ? BRASS_DK : BRASS_MID)));
    }
    for (int dx = -3; dx <= 3; dx++) {
        dot(s, cx + dx, top + 16, dx == -3 || dx == 3 ? INK : (dx > 0 ? IRON : IRON_DARK));
    }
    dot(s, cx - 3, top + 17, INK);                                              /* three feet */
    dot(s, cx, top + 17, INK);
    dot(s, cx + 3, top + 17, INK);
    dot(s, cx, top + 18, INK);
}

/* ---- Foundation ------------------------------------------------------------------------------------------------------- */

void stables_paint_foundation(SDL_Surface *s, int x, int w, int ground)
{
    static const uint32_t k_stone[4] = { 0x34324a, 0x282638, 0x1c1a2a, 0x100e1a };
    const int depth = s->h - ground;
    for (int y = ground; y < s->h; y++) {
        const float t = (float)(y - ground) / (float)maxi(depth - 1, 1);
        for (int dx = 0; dx < w; dx++) {
            const int step = (int)(t * 3.0f);
            const float frac = t * 3.0f - (float)step;
            const int level = clampi(step + (frac * 16.0f > (float)k_bayer[y & 3][(x + dx) & 3] ? 1 : 0), 0, 3);
            uint32_t c = k_stone[level];
            if (((y - ground) % 6 == 5) || (((x + dx) + ((y - ground) / 6) * 5) % 11 == 0)) {
                c = k_stone[clampi(level + 1, 0, 3)];                  /* the mortar of the courses */
            }
            dot(s, x + dx, y, c);
        }
    }
    box(s, x, ground, w, 1, 0x4a4864);                                  /* the sill's lit top */
}

/* ---- Silo ------------------------------------------------------------------------------------------------------------- */

void stables_paint_silo(SDL_Surface *s, int x, int w, int ground, int tall)
{
    static const uint32_t k_tone[5] = { 0x1e1d2c, 0x2c2b40, 0x403f5c, 0x5a5c7e, 0x8a8cb0 };
    const int top = ground - tall;
    for (int dx = 0; dx < w; dx++) {
        const float t = ((float)dx + 0.5f) / (float)w;
        const int tone = t < 0.2f ? 0 : (t < 0.45f ? 1 : (t < 0.72f ? 2 : (t < 0.92f ? 3 : 4)));      /* a cylinder lit from the upper right */
        for (int y = top; y < ground; y++) {
            uint32_t c = k_tone[tone];
            if (dx % 3 == 0) {
                c = k_tone[maxi(tone - 1, 0)];                          /* the staves' joints */
            }
            dot(s, x + dx, y, c);
        }
    }
    for (int y = top + 7; y < ground - 4; y += 10) {                    /* iron hoops with rivets */
        box(s, x, y, w, 2, 0x12101c);
        box(s, x, y + 2, w, 1, k_tone[3]);
        for (int dx = 2; dx < w - 1; dx += 4) {
            dot(s, x + dx, y, 0x6a6c88);
        }
    }
    box(s, x + w / 2 - 3, ground - 13, 7, 13, 0x120a0c);                /* the door, an arch of timber with a bar */
    box(s, x + w / 2 - 2, ground - 12, 5, 12, 0x3a2418);
    box(s, x + w / 2, ground - 12, 1, 12, 0x241410);
    dot(s, x + w / 2 + 2, ground - 6, AMBER_DEEP);
    box(s, x + 2, top + 12, 4, 5, 0x120a0c);                            /* a small lit window under the roof */
    box(s, x + 3, top + 13, 2, 3, AMBER);
    const int roof_h = w * 7 / 10 + 4;                                  /* the conical roof: slate, snow on the lit side, an eave that casts a shadow */
    box(s, x - 2, top, w + 4, 2, 0x161420);
    box(s, x - 2, top - 1, w + 4, 1, ROOF_LIT);
    for (int k = 0; k < roof_h; k++) {
        const float half = ((float)w / 2.0f + 1.0f) * (1.0f - (float)k / (float)roof_h);
        const int hw = (int)lroundf(half);
        const int y = top - 2 - k;
        for (int dx = -hw; dx <= hw; dx++) {
            uint32_t c = dx > hw / 3 ? ROOF_LIT : (dx < -hw / 2 ? ROOF_DARK : ROOF);
            if (k % 4 == 3) {
                c = ROOF_DARK;
            }
            if (k > roof_h - 6 || (dx > hw / 2 && k % 2 == 0)) {
                c = dx > 0 ? SNOW : SNOW_SHADE;
            }
            dot(s, x + w / 2 + dx, y, c);
        }
    }
    box(s, x + w / 2, top - 2 - roof_h - 3, 1, 4, IRON);                  /* the vent on the point of the roof */
    dot(s, x + w / 2, top - 2 - roof_h - 4, SNOW);
    stables_paint_foundation(s, x - 3, w + 6, ground);
    for (int dx = -4; dx < w + 4; dx++) {                               /* a drift against its foot */
        const int h = 2 - (dx < 0 || dx >= w ? 1 : 0);
        for (int k = 0; k < h; k++) {
            dot(s, x + dx, ground - 1 - k, k == h - 1 ? SNOW : SNOW_SHADE);
        }
    }
}

/* ---- Windmill --------------------------------------------------------------------------------------------------------- */

#define PLASTER_LT 0xd8e0f0
#define PLASTER    0xa4aecc
#define PLASTER_DK 0x6c7498
#define PLASTER_DP 0x464c6c
#define BRICK      0x8a4a3c
#define BRICK_LT   0xb06a52
#define BRICK_DK   0x4c2a2a
#define CLOTH_LT   0xf0e8d0
#define CLOTH      0xc8c0a8
#define CLOTH_DK   0x8a8470
#define SPAR_LT    0xc08a58
#define SPAR       0x8a5a38
#define SPAR_DK    0x4a2c1c

/* One sail: a heavy spar from the hub, a frame round the sail with battens across it, and canvas stretched on the lower two thirds of the frame (the upper third is open lattice), moonlit on the side that faces up. */
static void sail(SDL_Surface *s, int hx, int hy, float angle)
{
    const float ca = cosf(angle);
    const float sa = sinf(angle);
    const float nx = -sa;
    const float ny = ca;
    const int length = 44;
    const int width = 11;
    for (int r = 12; r <= length; r++) {                                /* the canvas, between the battens */
        for (int k = 2; k <= width; k++) {
            const bool open = ((r - 12) % 4) == 3;                      /* a gap every fourth row: the lattice */
            if (open) {
                continue;
            }
            const int px = hx + (int)lroundf(ca * (float)r + nx * (float)k);
            const int py = hy + (int)lroundf(sa * (float)r + ny * (float)k);
            const bool lit = k > width - 4;
            dot(s, px, py, lit ? CLOTH_LT : (k > width - 8 ? CLOTH : CLOTH_DK));
        }
    }
    for (int r = 4; r <= length; r++) {                                 /* the spar, three wide: ink, lit wood, dark wood */
        const int px = hx + (int)lroundf(ca * (float)r);
        const int py = hy + (int)lroundf(sa * (float)r);
        dot(s, px - 1, py, SPAR_DK);
        dot(s, px, py, SPAR_LT);
        dot(s, px + 1, py, SPAR);
        dot(s, px, py + 1, SPAR_DK);
    }
    for (int k = 2; k <= width + 1; k++) {                              /* the end bar and the root bar of the frame, and its outer rail */
        for (int r = 12; r <= length; r += length - 12) {
            const int px = hx + (int)lroundf(ca * (float)r + nx * (float)k);
            const int py = hy + (int)lroundf(sa * (float)r + ny * (float)k);
            dot(s, px, py, k > 6 ? SPAR_LT : SPAR);
            dot(s, px + 1, py, SPAR_DK);
        }
    }
    for (int r = 12; r <= length; r++) {
        const int px = hx + (int)lroundf(ca * (float)r + nx * (float)(width + 1));
        const int py = hy + (int)lroundf(sa * (float)r + ny * (float)(width + 1));
        dot(s, px, py, SPAR);
        dot(s, px, py + 1, SPAR_DK);
    }
    for (int r = 15; r <= length; r += 4) {                             /* the battens */
        for (int k = 2; k <= width; k++) {
            const int px = hx + (int)lroundf(ca * (float)r + nx * (float)k);
            const int py = hy + (int)lroundf(sa * (float)r + ny * (float)k);
            dot(s, px, py, SPAR);
        }
    }
}

void stables_paint_windmill(SDL_Surface *s, int x, int ground, int tall, float turn)
{
    const int base_h = tall * 22 / 100;
    for (int dy = 0; dy < tall; dy++) {                                 /* a tapering tower: a brick plinth, then plaster lit on the right with a shadow side on the left */
        const float f = (float)dy / (float)tall;
        const int half = (int)lroundf(15.0f - 7.0f * f);
        const int y = ground - 1 - dy;
        for (int dx = -half; dx < half; dx++) {
            const float t = (float)(dx + half) / (float)(2 * half);
            uint32_t c;
            if (dy < base_h) {
                c = ((dy % 4 == 3) || ((dx + half + (dy / 4) * 3) % 6 == 0)) ? BRICK_DK : (t > 0.7f ? BRICK_LT : BRICK);
            } else {
                c = t < 0.22f ? PLASTER_DP : (t < 0.5f ? PLASTER_DK : (t < 0.82f ? PLASTER : PLASTER_LT));
                if ((dy - base_h) % 14 == 13) {
                    c = t < 0.5f ? PLASTER_DP : PLASTER_DK;             /* a band of timber framing line */
                }
                if (((dy * 7 + dx * 3) % 23) == 0) {
                    c = t < 0.5f ? PLASTER_DP : PLASTER;                /* plaster crazing */
                }
            }
            dot(s, x + dx, y, c);
        }
        dot(s, x - half - 1, y, INK);
        dot(s, x + half, y, INK);
    }
    box(s, x - 5, ground - 17, 11, 17, INK);                            /* the arched door, with a stone step */
    box(s, x - 4, ground - 16, 9, 16, 0x5a3a20);
    box(s, x - 3, ground - 17, 7, 1, 0x5a3a20);
    box(s, x, ground - 16, 1, 16, 0x2c1a10);
    box(s, x - 4, ground - 8, 9, 1, 0x2c1a10);
    dot(s, x + 2, ground - 8, BRASS_LT);
    box(s, x - 6, ground, 13, 1, PLASTER_LT);
    const int win = ground - tall * 55 / 100;                           /* a round-topped window, lit from inside, with a sill and shutters */
    box(s, x - 4, win - 2, 9, 12, INK);
    box(s, x - 3, win - 1, 7, 10, AMBER);
    box(s, x - 2, win, 5, 8, AMBER_HOT);
    box(s, x, win - 1, 1, 10, INK);
    box(s, x - 3, win + 4, 7, 1, INK);
    box(s, x - 7, win - 1, 3, 10, SPAR_DK);                             /* shutters */
    box(s, x + 5, win - 1, 3, 10, SPAR);
    box(s, x - 5, win + 10, 11, 2, PLASTER_LT);
    const int gal = ground - tall * 76 / 100;                           /* the gallery: a plank walk round the tower under the cap, with a rail and posts */
    box(s, x - 17, gal, 34, 3, INK);
    box(s, x - 16, gal, 32, 1, SPAR_LT);
    box(s, x - 16, gal + 1, 32, 1, SPAR);
    for (int dx = -15; dx <= 15; dx += 5) {
        box(s, x + dx, gal - 6, 1, 6, SPAR);
    }
    box(s, x - 16, gal - 6, 32, 1, SPAR_LT);
    const int cap = ground - tall;                                      /* the cap: a boat-shaped roof of dark shingles with snow, a ridge and a finial */
    for (int k = 0; k < 12; k++) {
        const int half = (int)lroundf(11.0f * sqrtf(1.0f - (float)(k * k) / 150.0f));
        for (int dx = -half; dx <= half; dx++) {
            uint32_t c = dx > half / 3 ? ROOF_LIT : (k % 4 == 3 ? ROOF_DARK : ROOF);
            if (k > 7 || (dx > 0 && k % 3 == 0)) {
                c = dx > 0 ? SNOW : SNOW_SHADE;
            }
            if (dx == -half || dx == half) {
                c = INK;
            }
            dot(s, x + dx, cap - k - 1, c);
        }
    }
    box(s, x, cap - 17, 1, 5, IRON);
    dot(s, x, cap - 18, SNOW);
    const int hx = x;
    const int hy = cap + 5;
    for (int k = 0; k < 4; k++) {                                       /* the four sails */
        sail(s, hx, hy, turn + (float)k * 1.5707963f);
    }
    for (int dy = -4; dy <= 4; dy++) {                                  /* the hub: a round wooden boss with a brass cap */
        for (int dx = -4; dx <= 4; dx++) {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= 17) {
                dot(s, hx + dx, hy + dy, d2 > 12 ? INK : (dx + dy > 1 ? SPAR_LT : (dx + dy < -2 ? SPAR_DK : SPAR)));
            }
        }
    }
    box(s, hx - 1, hy - 1, 3, 3, BRASS_MID);
    dot(s, hx + 1, hy - 1, BRASS_LT);
    stables_paint_foundation(s, x - 17, 34, ground);
    for (int dx = -19; dx < 19; dx++) {                                 /* a drift against its foot */
        dot(s, x + dx, ground - 1, dx > 0 ? SNOW : SNOW_SHADE);
        if (abs(dx) < 15) {
            dot(s, x + dx, ground - 2, dx > 0 ? SNOW : SNOW_SHADE);
        }
    }
}

/* ---- Fence and lamp post ---------------------------------------------------------------------------------------------- */

void stables_paint_fence(SDL_Surface *s, int x0, int x1, int ground)
{
    for (int x = x0; x <= x1; x += 16) {
        box(s, x, ground - 17, 4, 18, BEAM);                            /* a post: lit on its right, snow on its head */
        box(s, x + 3, ground - 17, 1, 18, BEAM_LIT);
        box(s, x, ground - 19, 5, 2, SNOW);
        dot(s, x + 4, ground - 19, SNOW_SHADE);
    }
    for (int rail = 0; rail < 2; rail++) {
        const int y = ground - 14 + rail * 7;
        box(s, x0, y, x1 - x0 + 5, 3, BEAM);
        box(s, x0, y, x1 - x0 + 5, 1, BEAM_LIT);
        for (int x = x0 + 2; x < x1; x += 3) {
            dot(s, x, y - 1, SNOW);                                      /* snow lies along each rail */
            if ((x / 3) % 3 == 0) {
                dot(s, x + 1, y - 1, SNOW);
            }
        }
    }
}

void stables_paint_lamp_post(SDL_Surface *s, int x, int ground, int tall)
{
    const int top = ground - tall;
    stables_paint_lantern(s, x + 22, top + 10, 30);                       /* first: its glow lies under the post and the arm, never over them */
    for (int y = top + 4; y < ground + 4; y++) {                          /* the post: four wide, dark left, lit right, a fluting line; it goes 4 rows into the ground (the snow is drawn over that: draw_plant_in_snow) */
        dot(s, x - 2, y, IRON_DARK);
        dot(s, x - 1, y, IRON);
        dot(s, x, y, (y % 6 == 0) ? IRON : IRON_LIT);
        dot(s, x + 1, y, IRON_LIT);
        dot(s, x - 3, y, INK);
        dot(s, x + 2, y, INK);
    }
    static const int k_drift[3] = { 7, 5, 3 };                            /* a drift round its foot, no plinth: the post comes up out of a heap of snow */
    for (int r = 0; r < 3; r++) {
        for (int dx = -k_drift[r]; dx <= k_drift[r]; dx++) {
            dot(s, x + dx, ground - 1 - r, dx > 1 - r ? SNOW : SNOW_SHADE);
        }
    }
    for (int k = 0; k < 3; k++) {                                         /* collars */
        const int y = k == 0 ? top + 10 : (k == 1 ? top + tall / 2 : ground - 22);
        box(s, x - 4, y, 9, 3, INK);
        box(s, x - 3, y + 1, 7, 1, BRASS_MID);
        dot(s, x + 2, y + 1, BRASS_LT);
    }
    box(s, x - 4, top + 2, 9, 3, INK);                                    /* the capital where the arm leaves */
    box(s, x - 3, top + 3, 7, 1, IRON_LIT);
    for (int k = 0; k <= 22; k++) {                                       /* the arm: a thick wrought arc up and over to the right, 3 px thick, outlined */
        const float u = (float)k / 22.0f;
        const int ax = x + 1 + (int)lroundf(20.0f * u);
        const int ay = top + 1 - (int)lroundf(7.0f * sinf(u * 3.1416f * 0.92f));
        box(s, ax - 1, ay - 1, 4, 5, INK);
    }
    for (int k = 0; k <= 22; k++) {
        const float u = (float)k / 22.0f;
        const int ax = x + 1 + (int)lroundf(20.0f * u);
        const int ay = top + 1 - (int)lroundf(7.0f * sinf(u * 3.1416f * 0.92f));
        box(s, ax, ay, 2, 3, IRON);
        dot(s, ax + 1, ay, IRON_LIT);
        dot(s, ax, ay + 2, IRON_DARK);
    }
    for (int k = 0; k <= 16; k++) {                                       /* the scroll under the arm: a curl that springs from the post and winds in */
        const float a = 3.4f + (float)k * 0.34f;
        const float r = 8.0f - (float)k * 0.38f;
        const int px = x + 8 + (int)lroundf(r * cosf(a));
        const int py = top + 11 + (int)lroundf(r * sinf(a));
        box(s, px, py, 2, 2, k > 12 ? IRON_LIT : IRON);
    }
    const int lx = x + 22;                                                /* the lantern hangs from a hook and three links of chain */
    box(s, lx, top + 2, 1, 2, INK);
    for (int k = 0; k < 3; k++) {
        box(s, lx - (k & 1), top + 4 + k * 2, 2, 2, k & 1 ? IRON_LIT : IRON);
        dot(s, lx - (k & 1), top + 4 + k * 2, INK);
    }
    box(s, x - 4, top - 1, 9, 2, SNOW);                                   /* snow on the capital */
    dot(s, x - 3, top + 1, SNOW_SHADE);
}
