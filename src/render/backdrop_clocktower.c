/*
 * backdrop_clocktower.[ch] - The scenery behind the Clocktower (see backdrop_clocktower.h).
 */
#include "render/backdrop_clocktower.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "render/backdrop_parts.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define STRIP_W BACKDROP_STRIP_W
#define TAU_F   6.28318531f

#define FACE_GAP    528             /* two faces to a strip */
#define FACE_X      190
#define FACE_Y      92
#define FACE_R      82

static void put(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    if (x >= 0 && x < s->w && y >= 0 && y < s->h) {
        paint_put(s, x, y, rgb, 255);
    }
}

static void rect(SDL_Surface *s, int x, int y, int w, int h, uint32_t rgb)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            put(s, px, py, rgb);
        }
    }
}

/* Of two colours, which this pixel takes when `level` of 16 are the second (ordered, never blended). */
static uint32_t mixed(int x, int y, uint32_t a, uint32_t b, int level)
{
    return bayer4(x, y) < level ? b : a;
}

/* ---- The wall: navy brickwork, warmer toward the floor --------------------------------------------------------- */

static SDL_Surface *paint_wall(int view_w)
{
    SDL_Surface *s = paint_surface(view_w, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    static const uint32_t k_brick[5] = { 0x0c1028, 0x11152f, 0x171a36, 0x1f1d38, 0x2a2038 };
    for (int y = 0; y < SCREEN_H; y++) {
        const float u = (float)y / (float)SCREEN_H * 4.0f;
        const int band = (int)u;
        for (int x = 0; x < view_w; x++) {
            const int row = y / 9;
            const int off = (row % 2) * 10;
            const bool mortar = y % 9 == 0 || (x + off) % 20 == 0;
            const int step = bayer4(x, y) < (int)((u - (float)band) * 16.0f) ? band + 1 : band;
            uint32_t rgb = k_brick[step > 4 ? 4 : step];
            if (mortar) {
                rgb = rgb_mix(rgb, 0x000006, 110);
            } else if (y % 9 == 1) {
                rgb = rgb_mix(rgb, 0x6a6aa0, 26);
            } else if (hash2((x + off) / 20, row, 0x77u) % 7u == 0) {
                rgb = rgb_mix(rgb, 0x000010, 50);
            }
            put(s, x, y, rgb);
        }
    }
    return s;
}

/* ---- Far: the backs of the great faces --------------------------------------------------------------------------- */

/* The town beyond the glass, under snow: a hazy far row of roofs, then houses of all shapes with chimneys and lit windows, and the church's spire. {left, width, eaves height, roof rise}. */
static const struct { int x, w, h, roof; } k_house[] = {
    { -84, 17, 12, 7 }, { -68, 11, 22, 5 }, { -58, 21, 9, 10 }, { -38, 13, 17, 8 }, { -26, 19, 8, 6 }, { -8, 9, 20, 9 }, { 0, 23, 13, 11 },
    { 22, 12, 24, 4 }, { 35, 17, 10, 9 }, { 51, 10, 18, 7 }, { 60, 22, 11, 10 } };

static uint32_t town_pixel(int x, int y, uint32_t sky)
{
    const int base = FACE_Y + 42;
    uint32_t rgb = sky;
    const int far_top = base - 24 - (int)(hash2((x + 200) / 9, 7, 0xabu) % 9u) + abs((x + 200) % 9 - 4) / 2;
    if (y >= far_top) {
        rgb = y == far_top ? 0x8090c0 : 0x2e3c72;              /* the far roofs, lost in the night air */
    }
    const int off = x - 14;                                    /* the church: its tower, its spire, one lit round window */
    const int spire_top = base - 54;
    if (y >= spire_top && ((y < base - 36 && abs(off) <= (y - spire_top) / 4) || (y >= base - 36 && abs(off) <= 5))) {
        if (y >= base - 31 && y <= base - 28 && abs(off) <= 1) {
            return 0xffd47a;
        }
        if (y == base - 36 || (y < base - 36 && off == (y - spire_top) / 4)) {
            return 0x9db4dc;
        }
        rgb = off > 1 ? 0x222c58 : 0x161e42;
    }
    for (size_t k = 0; k < sizeof k_house / sizeof k_house[0]; k++) {
        const int in = x - k_house[k].x;
        if (in < 0 || in >= k_house[k].w) {
            continue;
        }
        const int eaves = base - k_house[k].h;
        const int slope = in < k_house[k].w / 2 ? in : k_house[k].w - 1 - in;
        const int rise = slope >= k_house[k].w / 2 ? k_house[k].roof : slope * k_house[k].roof / (k_house[k].w / 2);
        const int top = eaves - rise;
        if (k % 3 == 0 && in >= 3 && in <= 4 && y >= eaves - k_house[k].roof - 2 && y < top) {
            return y == eaves - k_house[k].roof - 2 ? 0xc8d8f4 : 0x1a2248;      /* a chimney with its cap of snow */
        }
        if (y < top) {
            continue;
        }
        if (y < eaves + 1) {                                   /* snow on the roof, thick on the lit side */
            return y < top + 2 ? (in > k_house[k].w / 2 ? 0xc8d8f4 : 0x90a8d4) : 0x4a5c94;
        }
        const int wy = (y - eaves - 3) % 6;
        const int wx = (in - 2) % 5;
        if (y > eaves + 2 && wy >= 0 && wy < 3 && wx >= 0 && wx < 2 && in < k_house[k].w - 2 && hash2((int)k * 8 + (in - 2) / 5, (y - eaves - 3) / 6, 0x5eu) % 5u < 2u) {
            return wy == 0 ? 0xffe0a0 : 0xf0a848;
        }
        rgb = in >= k_house[k].w - 2 ? 0x2a366a : 0x171f46;
    }
    return rgb;
}

/* A numeral seen from behind: its strokes mirrored. Each glyph is 5 rows. */
static void numeral(SDL_Surface *s, int cx, int cy, int hour, uint32_t ink)
{
    static const char *const k_text[12] = { "XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI" };
    static const char *const k_glyph[3][5] = { { "#", "#", "#", "#", "#" }, { "#.#", "#.#", "#.#", "#.#", ".#." }, { "#.#", "#.#", ".#.", "#.#", "#.#" } };
    const char *text = k_text[hour % 12];
    int width = -1;
    for (const char *c = text; *c != '\0'; c++) {
        width += *c == 'I' ? 2 : 4;
    }
    int x = width;                                             /* laid down from the right: the back of the face reads backwards */
    for (const char *c = text; *c != '\0'; c++) {
        const int g = *c == 'I' ? 0 : (*c == 'V' ? 1 : 2);
        const int w = g == 0 ? 1 : 3;
        for (int r = 0; r < 5; r++) {
            for (int i = 0; i < w; i++) {
                if (k_glyph[g][r][i] == '#') {
                    const int px = cx - width / 2 + x - 1 - i;
                    rect(s, px, cy - 4 + r * 2, 1, 2, ink);
                }
            }
        }
        x -= w + 1;
    }
}

static void paint_face(SDL_Surface *s, int cx, int cy)
{
    for (int y = cy - FACE_R - 9; y <= cy + FACE_R + 9; y++) {
        for (int x = cx - FACE_R - 9; x <= cx + FACE_R + 9; x++) {
            const float dx = (float)(x - cx) + 0.5f;
            const float dy = (float)(y - cy) + 0.5f;
            const float d = sqrtf(dx * dx + dy * dy);
            const bool upper = dx - dy > 0.0f;
            if (d > (float)FACE_R + 8.0f) {
                if (d < (float)FACE_R + 15.0f && bayer4(x, y) < (int)((float)FACE_R + 15.0f - d)) {
                    put(s, x, y, 0x3a3458);                    /* its light on the brickwork */
                }
                continue;
            }
            if (d > (float)FACE_R) {                           /* the brass bezel */
                const float ring = d - (float)FACE_R;
                uint32_t rgb = upper ? 0x6e5438 : 0x42322c;
                if (ring > 6.5f || ring < 1.2f) {
                    rgb = 0x1c1420;
                } else if (ring > 5.0f) {
                    rgb = upper ? 0x9a7a48 : 0x54402e;
                } else if (ring < 2.4f) {
                    rgb = upper ? 0x42322c : 0x6e5438;
                }
                put(s, x, y, rgb);
                continue;
            }
            /* the glass: night sky, darker overhead, then the town */
            const int level = (int)((dy + (float)FACE_R) * 16.0f / (float)(2 * FACE_R));
            uint32_t glass = mixed(x, y, 0x1c2a5c, 0x40589c, level);
            if (hash2(x, y, 0x51au) % 97u == 0 && dy < 20.0f) {
                glass = 0xc8d8ff;
            }
            glass = town_pixel(x - cx, y - cy + FACE_Y, glass);
            if (d > (float)FACE_R - 22.0f) {                   /* the enamel chapter ring: cream, translucent (the night shows through in a fine weave) */
                uint32_t enamel = upper ? 0x6e6680 : 0x5a5270;       /* kept low: it is far away, and the play is in front of it */
                if (bayer4(x, y) < 3) {
                    enamel = rgb_mix(enamel, glass, 150);           /* the night showing faintly through */
                }
                if (d > (float)FACE_R - 1.5f || d < (float)FACE_R - 20.5f) {
                    enamel = 0x2a2440;
                } else if (d > (float)FACE_R - 3.0f) {
                    const float a = atan2f(dy, dx) * 60.0f / TAU_F;
                    enamel = fabsf(a - floorf(a + 0.5f)) < 0.16f ? 0x2a2030 : enamel;      /* the minute marks */
                }
                put(s, x, y, enamel);
                continue;
            }
            put(s, x, y, glass);
        }
    }
    for (int k = 0; k < 12; k++) {                              /* the frame's iron spokes, and the numerals */
        const float a = TAU_F * (float)k / 12.0f;
        for (int r = 8; r < FACE_R - 22; r++) {
            if (k % 3 == 0 || r > FACE_R - 34) {
                const int x = cx + (int)lroundf(sinf(a) * (float)r);
                const int y = cy - (int)lroundf(cosf(a) * (float)r);
                put(s, x, y, 0x1c1830);
                put(s, x + 1, y, 0x3c3450);
            }
        }
        numeral(s, cx - (int)lroundf(sinf(a) * (float)(FACE_R - 11)), cy - (int)lroundf(cosf(a) * (float)(FACE_R - 11)), k, 0x2a1c28);      /* (and they run the other way round) */
    }
    const int moon_x = cx + 24;
    for (int y = -7; y <= 7; y++) {
        for (int x = -7; x <= 7; x++) {
            if (x * x + y * y <= 49) {
                put(s, moon_x + x, cy - 26 + y, x - y > 4 ? 0xfff6d8 : (x - y < -5 ? 0xb8b4a8 : 0xe8e2c8));
            }
        }
    }
    static const uint32_t k_moon_lit[] = { 0xfff6d8, 0xb8b4a8, 0xe8e2c8 }, k_town_lit[] = { 0xffe0a0, 0xf0a848, 0xffd47a };      /* the moon and the town's windows shed the glow */
    soft_glow_lit(s, k_moon_lit, 3, 12, 0x8fb0c4, SOFT_GLOW_PEAK);
    soft_glow_lit(s, k_town_lit, 3, 5, 0xf0a848, 96.0f);
    static const float k_hand[2][2] = { { -12.0f, 58.0f }, { -2.0f, 40.0f } };     /* two minutes to midnight, and stuck there (mirrored) */
    for (int h = 0; h < 2; h++) {
        const float a = -k_hand[h][0] * TAU_F / 360.0f;
        for (int r = -10; r < (int)k_hand[h][1]; r++) {
            const int x = cx + (int)lroundf(sinf(a) * (float)r);
            const int y = cy - (int)lroundf(cosf(a) * (float)r);
            const int wide = h == 0 ? 2 : 3;
            rect(s, x - wide / 2, y, wide, 2, 0x120e1e);
        }
        const int tx = cx + (int)lroundf(sinf(a) * k_hand[h][1]);
        const int ty = cy - (int)lroundf(cosf(a) * k_hand[h][1]);
        for (int i = 0; i < 5; i++) {
            rect(s, tx - (4 - i), ty - i, (4 - i) * 2 + 1, 1, 0x120e1e);
        }
    }
    for (int y = -6; y <= 6; y++) {
        for (int x = -6; x <= 6; x++) {
            if (x * x + y * y <= 36) {
                put(s, cx + x, cy + y, x - y > 3 ? 0xb8904c : 0x5a4430);
            }
        }
    }
}

/* A tall pointed window between the faces, a slice of the night. */
static void paint_lancet(SDL_Surface *s, int cx, int top, int bottom)
{
    for (int y = top; y < bottom; y++) {
        const int rise = y - top;
        const int half = rise < 14 ? 2 + (int)sqrtf((float)(rise * 6)) : 11;
        rect(s, cx - half - 2, y, 2 * half + 4, 1, 0x2e2838);
        for (int x = -half; x <= half; x++) {
            uint32_t rgb = mixed(cx + x, y, 0x1a2654, 0x35488a, (y - top) * 16 / (bottom - top));
            if (x == 0 || rise % 18 == 0) {
                rgb = 0x1c1830;
            } else if (hash2(cx + x, y, 0x51bu) % 71u == 0) {
                rgb = 0xbccaf0;
            }
            put(s, cx + x, y, rgb);
        }
        put(s, cx + half + 1, y, 0x6a5444);
    }
    rect(s, cx - 15, bottom, 30, 3, 0x4a3a3a);
    rect(s, cx - 15, bottom, 30, 1, 0x8a6a50);
}

static SDL_Surface *paint_faces(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int i = 0; i < 2; i++) {
        const int cx = FACE_X + i * FACE_GAP;
        for (int y = FACE_Y; y < SCREEN_H; y++) {              /* the light falling from it: two dithered shafts */
            const int drop = y - FACE_Y;
            for (int shaft = 0; shaft < 2; shaft++) {
                const int mid = cx - 30 + shaft * 58 - drop * 2 / 5;
                const int half = 9 + drop / 9 + shaft * 4;
                for (int x = mid - half; x <= mid + half; x++) {
                    if (bayer4(x, y) < 6 - drop / 28 && abs(x - mid) < half - 1) {
                        paint_put(s, x, y, 0xc8c0e0, 120);
                    }
                }
            }
        }
        paint_face(s, cx, FACE_Y);
        paint_lancet(s, cx + FACE_GAP / 2 - 46, 44, 132);
        paint_lancet(s, cx + FACE_GAP / 2 + 46, 44, 132);
    }
    return s;
}

/* ---- Mid: the gear trains in silhouette -------------------------------------------------------------------------- */

static const int k_cog_radius[CLOCK_COG_KINDS] = { 34, 21, 13 };
static const int k_cog_teeth[CLOCK_COG_KINDS] = { 18, 12, 8 };
static const struct { int x, y, kind, dir; } k_train[CLOCK_COGS] = {
    { 40, 150, 0, 1 }, { 88, 122, 1, -1 }, { 112, 96, 2, 1 }, { 372, 60, 1, 1 }, { 400, 86, 2, -1 },
    { 560, 168, 0, -1 }, { 612, 148, 2, 1 }, { 850, 70, 0, 1 }, { 898, 108, 1, -1 } };

static bool cog_solid(int kind, float dx, float dy, float turn)
{
    const float radius = (float)k_cog_radius[kind];
    const float body = radius - 4.0f;
    const float r = sqrtf(dx * dx + dy * dy);
    const float a = atan2f(dy, dx) - turn;
    if (r < 3.0f) {
        return false;
    }
    if (r <= body) {
        return r > body - 6.0f || r < radius * 0.28f || fabsf(sinf(a * 2.0f)) * r < 3.0f;
    }
    if (r <= radius) {
        const float tooth = fmodf(fmodf(a * (float)k_cog_teeth[kind] / TAU_F, 1.0f) + 1.0f, 1.0f);
        return tooth < 0.5f;
    }
    return false;
}

static SDL_Surface *paint_cog(int kind, int frame)
{
    const int size = 2 * k_cog_radius[kind] + 4;
    SDL_Surface *s = paint_surface(size, size);
    if (s == NULL) {
        return NULL;
    }
    const float turn = TAU_F / (float)k_cog_teeth[kind] * (float)frame / (float)CLOCK_COG_FRAMES;
    const float mid = (float)size / 2.0f;
    for (int py = 0; py < size; py++) {
        for (int px = 0; px < size; px++) {
            const float dx = (float)px + 0.5f - mid;
            const float dy = (float)py + 0.5f - mid;
            if (!cog_solid(kind, dx, dy, turn)) {
                continue;
            }
            const bool lit = !cog_solid(kind, dx + 1.0f, dy - 1.0f, turn);
            const bool shade = !cog_solid(kind, dx - 1.0f, dy + 1.0f, turn);
            put(s, px, py, lit ? 0x6c4c3c : (shade ? 0x161024 : 0x342638));
        }
    }
    return s;
}

static SDL_Surface *paint_works(void)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    for (int x = 0; x < STRIP_W; x++) {                        /* two great beams across the tower */
        for (int k = 0; k < 7; k++) {
            put(s, x, 34 + k, k == 0 ? 0x5a4038 : (k == 6 ? 0x120c1c : 0x2c2032));
            put(s, x, 186 + k, k == 0 ? 0x5a4038 : (k == 6 ? 0x120c1c : 0x2c2032));
        }
        if (x % 32 == 5) {
            rect(s, x, 36, 2, 2, 0x7a5a40);
            rect(s, x, 188, 2, 2, 0x7a5a40);
        }
    }
    for (int x = 150; x < STRIP_W - 40; x += 264) {            /* uprights */
        rect(s, x, 40, 9, 146, 0x261c30);
        rect(s, x + 8, 40, 1, 146, 0x584038);
        rect(s, x, 40, 1, 146, 0x120c1c);
        for (int y = 52; y < 180; y += 24) {
            rect(s, x + 3, y, 2, 2, 0x6a4c40);
        }
    }
    static const int k_weight[4][2] = { { 262, 104 }, { 302, 76 }, { 702, 126 }, { 966, 142 } };
    for (int i = 0; i < 4; i++) {                              /* the hanging weights: slim turned bobs, a ring at the head, a point at the foot */
        const int x = k_weight[i][0];
        const int y = k_weight[i][1];
        for (int c = 40; c < y - 5; c++) {
            put(s, x + (c % 4 < 2 ? 0 : 1), c, c % 4 == 0 ? 0x5a4458 : 0x342638);
        }
        static const int k_half[30] = { 1, 2, 2, 1, 1, 3, 4, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 4, 3, 2, 2, 1, 0 };
        for (int r = 0; r < 30; r++) {
            const int half = k_half[r];
            const bool band = r == 7 || r == 8 || r == 22 || r == 23;
            for (int px = -half; px <= half + 1; px++) {
                uint32_t rgb = px <= -half ? 0x161024 : (px >= half + 1 ? 0x6a4a3c : (px > half - 2 ? 0x4a3240 : 0x2c1f34));
                if (band && px > -half) {
                    rgb = px > 0 ? 0x74523c : 0x4a3440;
                }
                put(s, x + px, y - 5 + r, rgb);
            }
        }
    }
    for (int i = 0; i < CLOCK_COGS; i++) {                     /* axle brackets down to the lower beam */
        rect(s, k_train[i].x - 2, k_train[i].y, 4, 186 - k_train[i].y, 0x20182a);
    }
    return s;
}

/* ---- Near: pipes, girders, chains, plates and lamps ------------------------------------------------------------- */

static uint32_t pipe_tone(int k, int thick)
{
    if (k == 0 || k == thick - 1) {
        return 0x140c14;
    }
    if (k == 1) {
        return 0xa87444;
    }
    if (k < thick / 2) {
        return 0x7a4e30;
    }
    return k == thick - 2 ? 0x34222a : 0x523428;
}

static void pipe_run(SDL_Surface *s, int x, int y, int len, int thick, bool upright)
{
    for (int k = 0; k < thick; k++) {
        const int across = upright ? thick - 1 - k : k;
        if (upright) {
            rect(s, x + k, y, 1, len, pipe_tone(across, thick));
        } else {
            rect(s, x, y + k, len, 1, pipe_tone(across, thick));
        }
    }
    for (int at = 18; at < len - 6; at += 46) {                /* flanges */
        if (upright) {
            rect(s, x - 2, y + at, thick + 4, 5, 0x140c14);
            rect(s, x - 1, y + at + 1, thick + 2, 3, 0x6a4430);
            rect(s, x - 1, y + at + 1, thick + 2, 1, 0xa87444);
        } else {
            rect(s, x + at, y - 2, 5, thick + 4, 0x140c14);
            rect(s, x + at + 1, y - 1, 3, thick + 2, 0x6a4430);
            rect(s, x + at + 3, y - 1, 1, thick + 2, 0xa87444);
        }
    }
}

static void gauge(SDL_Surface *s, int cx, int cy)
{
    for (int y = -9; y <= 9; y++) {
        for (int x = -9; x <= 9; x++) {
            const int d2 = x * x + y * y;
            if (d2 > 81) {
                continue;
            }
            uint32_t rgb = d2 > 64 ? 0x140c14 : (d2 > 36 ? (x - y > 0 ? 0xb08048 : 0x5c3c2c) : 0xb8ac90);
            put(s, cx + x, cy + y, rgb);
        }
    }
    for (int i = 0; i < 5; i++) {
        put(s, cx - i * 2 / 3, cy - i, 0x8a1c2e);
    }
    put(s, cx, cy, 0x140c14);
}

static SDL_Surface *paint_pipes(ClockBackdrop *bd)
{
    SDL_Surface *s = paint_surface(STRIP_W, SCREEN_H);
    if (s == NULL) {
        return NULL;
    }
    pipe_run(s, 0, 8, STRIP_W, 8, false);                      /* the high main, round the whole strip so it wraps */
    static const int k_column[4] = { 20, 330, 560, 800 };
    for (int i = 0; i < 4; i++) {
        pipe_run(s, k_column[i], 16, SCREEN_H - 16, i % 2 == 0 ? 11 : 7, true);
    }
    pipe_run(s, 31, 160, 62, 6, false);
    pipe_run(s, 87, 160, SCREEN_H - 160, 6, true);
    pipe_run(s, 742, 62, 58, 6, false);
    pipe_run(s, 742, 16, 52, 6, true);
    gauge(s, 90, 148);
    gauge(s, 564, 96);
    gauge(s, 745, 76);
    static const int k_chain[5][2] = { { 130, 70 }, { 146, 46 }, { 470, 96 }, { 690, 58 }, { 1000, 84 } };
    for (int i = 0; i < 5; i++) {                              /* chains with a hook at the end */
        const int x = k_chain[i][0];
        for (int y = 16; y < k_chain[i][1]; y++) {
            const int k = y % 6;
            put(s, x - (k < 3 ? 1 : 0), y, 0x7a5a48);
            put(s, x + (k < 3 ? 1 : 0), y, 0x34222a);
        }
        for (int a = 0; a < 6; a++) {
            static const int k_hook[6][2] = { { 0, 0 }, { 0, 1 }, { 1, 2 }, { 2, 2 }, { 3, 1 }, { 3, 0 } };
            put(s, x + k_hook[a][0] - 1, k_chain[i][1] + k_hook[a][1], 0xa87444);
        }
    }
    static const int k_plate[2] = { 262, 980 };
    for (int i = 0; i < 2; i++) {                              /* engraved medallions, each slung from the main on a chain */
        const int cx = k_plate[i];
        const int cy = 52 + (i % 2) * 8;
        for (int y = 16; y < cy - 13; y++) {
            put(s, cx - (y % 6 < 3 ? 1 : 0), y, 0x8a6650);
            put(s, cx + (y % 6 < 3 ? 1 : 0), y, 0x4a3038);
            put(s, cx + (y % 6 < 3 ? 2 : -1), y, 0x140c14);
        }
        for (int y = -14; y <= 14; y++) {
            for (int x = -14; x <= 14; x++) {
                const float d = sqrtf((float)(x * x + y * y));
                if (d > 13.4f) {
                    continue;
                }
                uint32_t rgb = x - y > 0 ? 0x664434 : 0x523630;
                if (d > 12.2f) {
                    rgb = 0x140c14;
                } else if (d > 10.0f) {
                    rgb = x - y > 0 ? 0x9a6c42 : 0x5c3c2c;
                } else if (d > 9.0f) {
                    rgb = x - y > 0 ? 0x2c1c22 : 0x7a5238;
                }
                put(s, cx + x, cy + y, rgb);
            }
        }
        for (int k = 0; k < 12; k++) {                         /* the hours engraved round it, and its two hands */
            const float a = TAU_F * (float)k / 12.0f;
            for (int r = 6; r <= (k % 3 == 0 ? 8 : 7); r++) {
                put(s, cx + (int)lroundf(sinf(a) * (float)r), cy - (int)lroundf(cosf(a) * (float)r), 0x24161c);
            }
        }
        for (int r = 0; r < 6; r++) {
            put(s, cx - r / 3, cy - r, 0xc89858);
        }
        for (int r = 0; r < 4; r++) {
            put(s, cx + r, cy + r / 2, 0xc89858);
        }
    }
    for (int i = 0; i < CLOCK_LAMPS; i++) {                    /* bracket lamps on the columns */
        const int x = k_column[i] + (i % 2 == 0 ? 11 : 7);
        const int y = 70 + (i % 2) * 34;
        rect(s, x, y, 9, 2, 0x8a5c38);
        rect(s, x + 7, y + 2, 2, 3, 0x8a5c38);
        rect(s, x + 4, y + 5, 8, 2, 0x5c3c2c);
        rect(s, x + 5, y + 7, 6, 7, 0xffc258);
        rect(s, x + 7, y + 8, 2, 4, 0xfff2b0);
        rect(s, x + 4, y + 14, 8, 2, 0x5c3c2c);
        rect(s, x + 4, y + 7, 1, 7, 0x34222a);
        rect(s, x + 11, y + 7, 1, 7, 0x34222a);
        bd->lamp_x[i] = x + 8;
        bd->lamp_y[i] = y + 10;
    }
    return s;
}

/* ---- Making it, and drawing it --------------------------------------------------------------------------------- */

enum { LAYER_FACES, LAYER_WORKS, LAYER_PIPES };

bool backdrop_clocktower_create(ClockBackdrop *bd, SDL_Renderer *renderer, int view_w)
{
    memset(bd, 0, sizeof *bd);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    bd->view_w = view_w;
    bd->sky = paint_texture(renderer, paint_wall(view_w));
    bool ok = bd->sky != NULL;
    for (int kind = 0; kind < CLOCK_COG_KINDS && ok; kind++) {
        for (int frame = 0; frame < CLOCK_COG_FRAMES && ok; frame++) {
            bd->cogs[kind][frame] = paint_texture(renderer, paint_cog(kind, frame));
            ok = bd->cogs[kind][frame] != NULL;
        }
    }
    ok = ok && backdrop_layer_make(&bd->layers[LAYER_FACES], renderer, paint_faces(), 9, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_WORKS], renderer, paint_works(), 27, 0.0f) &&
        backdrop_layer_make(&bd->layers[LAYER_PIPES], renderer, paint_pipes(bd), 52, 0.0f);
    if (!ok) {
        backdrop_clocktower_destroy(bd);
    }
    return ok;
}

void backdrop_clocktower_destroy(ClockBackdrop *bd)
{
    if (bd->sky != NULL) {
        SDL_DestroyTexture(bd->sky);
    }
    for (int kind = 0; kind < CLOCK_COG_KINDS; kind++) {
        for (int frame = 0; frame < CLOCK_COG_FRAMES; frame++) {
            if (bd->cogs[kind][frame] != NULL) {
                SDL_DestroyTexture(bd->cogs[kind][frame]);
            }
        }
    }
    for (int i = 0; i < CLOCK_BACKDROP_LAYERS; i++) {
        if (bd->layers[i].texture != NULL) {
            SDL_DestroyTexture(bd->layers[i].texture);
        }
    }
    memset(bd, 0, sizeof *bd);
}

static void draw_cogs(SDL_Renderer *renderer, const ClockBackdrop *bd, int camera_px, float time)
{
    const ParallaxLayer *works = &bd->layers[LAYER_WORKS];
    const int shift = (camera_px * works->speed_percent / 100) % works->width;
    for (int i = 0; i < CLOCK_COGS; i++) {
        const int kind = k_train[i].kind;
        const int size = 2 * k_cog_radius[kind] + 4;
        const int steps = (int)floorf(time * 5.0f) * k_train[i].dir;           /* one tooth at a tick, meshed wheels against each other */
        const int frame = ((steps % CLOCK_COG_FRAMES) + CLOCK_COG_FRAMES) % CLOCK_COG_FRAMES;
        const int at = ((k_train[i].x - shift) % works->width + works->width) % works->width;
        for (int x = at - works->width; x < bd->view_w + size; x += works->width) {
            if (x >= -size) {
                const SDL_Rect dst = { x - size / 2, k_train[i].y - size / 2, size, size };
                SDL_RenderCopy(renderer, bd->cogs[kind][frame], NULL, &dst);
            }
        }
    }
}

void backdrop_clocktower_draw(SDL_Renderer *renderer, const ClockBackdrop *bd, const Lighting *lighting, int camera_px, float time)
{
    const SDL_Rect screen = { 0, 0, bd->view_w, SCREEN_H };
    SDL_RenderCopy(renderer, bd->sky, NULL, &screen);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_FACES], camera_px, time, bd->view_w);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_WORKS], camera_px, time, bd->view_w);
    draw_cogs(renderer, bd, camera_px, time);
    backdrop_layer_draw(renderer, &bd->layers[LAYER_PIPES], camera_px, time, bd->view_w);
    const ParallaxLayer *pipes = &bd->layers[LAYER_PIPES];
    const int shift = (camera_px * pipes->speed_percent / 100) % pipes->width;
    for (int i = 0; i < CLOCK_LAMPS; i++) {
        const int at = ((bd->lamp_x[i] - shift) % pipes->width + pipes->width) % pipes->width;
        for (int x = at - pipes->width; x < bd->view_w + 24; x += pipes->width) {
            if (x >= -24) {
                lighting_glow(renderer, lighting, GLOW_WARM, x, bd->lamp_y[i], 120 + (int)(18.0f * sinf(time * 6.0f + (float)i * 2.0f)));
            }
        }
    }
}
