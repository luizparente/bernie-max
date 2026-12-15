/*
 * draw_pass_props.[ch] - What is scattered over Blizzard Pass (see draw_pass_props.h).
 */
#include "render/draw_pass_props.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"

#define INK        0x0e1330
#define BONE_LIT   0xfaf5e4
#define BONE       0xe6e0cc
#define BONE_SHADE 0xaeb2c4
#define SOCKET     0x0c0c18
#define SNOW       0xf6faff
#define SNOW_SHADE 0xb9cdee
#define SNOW_DEEP  0x8aa2d8
#define RUST       0xa6683a
#define RUST_LIT   0xe2a46c
#define STEEL      0x9aa6cc
#define WOOD       0x6a4c3a
#define WOOD_LIT   0x9a7656
#define WOOD_DARK  0x3a2820
#define ROCK       0x2a3668
#define ROCK_LIT   0x6a7fc0
#define ROCK_DARK  0x161d44
#define STONE      0x7a86ac
#define STONE_LIT  0xc3cde8
#define STONE_DARK 0x4a5580
#define CLOTH      0x2a3d86
#define CLOTH_LIT  0x5873c4
#define CLOTH_TEAL 0x2f9aa6
#define IRON       0x3a4260
#define AMBER      0xffb347
#define AMBER_HOT  0xffe19a
#define PRINT      0x6a82bc

/* One pixel, `up` px above the snow and `x` px right of the prop's middle. */
typedef struct Pen {
    SDL_Renderer *renderer;
    int sx;
    int sy;
} Pen;

static void put(const Pen *pen, int x, int up, uint32_t rgb)
{
    fill_square(pen->renderer, rgb, pen->sx + x, pen->sy - 1 - up, 1);
}

static void rect(const Pen *pen, int x0, int up0, int x1, int up1, uint32_t rgb)
{
    for (int up = up0; up <= up1; up++) {
        for (int x = x0; x <= x1; x++) {
            put(pen, x, up, rgb);
        }
    }
}

/* A mound of snow `w` px across and `h` tall at (x, 0): what the half-buried things sit in. */
static void mound(const Pen *pen, int x, int w, int h)
{
    for (int dx = -w / 2; dx <= w / 2; dx++) {
        const float t = (float)dx / ((float)w / 2.0f);
        const int top = (int)floorf((float)h * sqrtf(fmaxf(0.0f, 1.0f - t * t)) + 0.5f);
        for (int up = 0; up < top; up++) {
            put(pen, x + dx, up, up == top - 1 ? SNOW : (dx < -w / 4 ? SNOW_DEEP : SNOW_SHADE));
        }
    }
}

static void skull(const Pen *pen, int x, int up, int variant)
{
    rect(pen, x - 2, up, x + 2, up + 3, BONE);
    rect(pen, x - 1, up + 4, x + 1, up + 4, BONE_LIT);
    put(pen, x + 2, up + 3, BONE_LIT);
    put(pen, x + 1, up + 4, BONE_LIT);
    put(pen, x - 1, up + 2, SOCKET);
    put(pen, x + 1, up + 2, SOCKET);
    put(pen, x, up + 1, BONE_SHADE);
    if (variant == 1) {
        put(pen, x - 2, up + 3, BONE_SHADE);                          /* a crack */
        put(pen, x - 2, up + 2, SOCKET);
    }
    for (int dx = -2; dx <= 2; dx += 2) {
        put(pen, x + dx, up - 1, BONE_SHADE);                         /* the teeth, if the jaw is still there */
    }
}

static void paint_skull(const Pen *pen, int variant)
{
    mound(pen, 0, 11, 3);
    skull(pen, variant == 2 ? 2 : -1, 1, variant);
    if (variant == 2) {
        put(pen, -4, 1, BONE);                                       /* a vertebra beside it */
        put(pen, -5, 1, BONE_SHADE);
    }
}

static void paint_ribcage(const Pen *pen, int variant)
{
    mound(pen, 0, 16, 3);
    for (int rib = 0; rib < 4 + variant % 2; rib++) {                  /* ribs standing up out of the snow in an arc */
        const int x = -6 + rib * 3;
        const int h = 4 + (rib == 0 || rib == 4 ? 0 : (rib == 2 ? 3 : 2));
        for (int up = 1; up < h + 1; up++) {
            put(pen, x, up, up > h - 1 ? BONE_LIT : BONE);
            put(pen, x + 1, up, up > 2 ? BONE_SHADE : BONE);
        }
        put(pen, x + 1, h + 1, BONE_SHADE);
    }
    rect(pen, -6, 0, 6, 1, SNOW_SHADE);
}

static void paint_femurs(const Pen *pen, int variant)
{
    mound(pen, 0, 12, 2);
    for (int i = 0; i < 2; i++) {
        const int dir = i == 0 ? 1 : -1;
        for (int k = -5; k <= 5; k++) {
            put(pen, k, 1 + (k * dir + 5) / 3, k * dir > 0 ? BONE_LIT : BONE);
        }
        put(pen, -5 * dir, 1 + (-5 * dir * dir + 5) / 3 + 1, BONE_LIT);                  /* the knobs at the ends */
        put(pen, 5 * dir, 1 + (5 + 5) / 3 + 1, BONE_LIT);
    }
    (void)variant;
}

static void paint_spine(const Pen *pen, int variant)
{
    mound(pen, 0, 14, 2);
    for (int k = 0; k < 6; k++) {
        const int x = -6 + k * 2 + variant % 2;
        const int up = 1 + (k % 2);
        rect(pen, x, up, x + 1, up + 1, k % 2 ? BONE : BONE_LIT);
        put(pen, x, up + 2, BONE_SHADE);
    }
}

static void paint_sword(const Pen *pen, int variant)
{
    mound(pen, 0, 7, 3);
    const int lean = variant - 1;
    for (int k = 0; k < 11; k++) {
        const int x = lean * k / 6;
        put(pen, x, 2 + k, k > 8 ? STEEL : (k % 4 == 3 ? RUST_LIT : RUST));
        put(pen, x + 1, 2 + k, k > 3 ? STEEL : 0x6a4020);
    }
    const int gx = lean * 11 / 6;
    rect(pen, gx - 2, 11, gx + 3, 11, RUST_LIT);                       /* the crossguard high on the blade */
    put(pen, gx, 12, WOOD_LIT);
    put(pen, gx, 13, WOOD_DARK);
    put(pen, gx, 14, STEEL);
}

static void paint_shield(const Pen *pen, int variant)
{
    mound(pen, 0, 13, 4);
    for (int dy = 0; dy < 8; dy++) {
        for (int dx = -5; dx <= 5; dx++) {
            if (dx * dx + (dy - 4) * (dy - 4) > 28 || (variant == 1 && dx > 1 && dy < 4)) {                  /* a half-moon, broken */
                continue;
            }
            const bool rim = dx * dx + (dy - 4) * (dy - 4) > 19;
            const bool plank = (dx + 6) % 4 == 0;
            put(pen, dx, 1 + dy, rim ? STEEL : (plank ? WOOD_DARK : (dx > 0 ? WOOD_LIT : WOOD)));
        }
    }
    rect(pen, -1, 4, 0, 5, STEEL);                                       /* the boss */
    put(pen, 1, 6, RUST_LIT);
}

static void paint_footprints(const Pen *pen, int variant)
{
    for (int k = 0; k < 5; k++) {
        const int x = -14 + k * 7 + variant;
        const int off = k % 2;
        rect(pen, x, 0, x + 2, 0, PRINT);                                /* a pair of boot prints pressed into the snow */
        put(pen, x, -off, SNOW_DEEP);
        put(pen, x + 3, off ? 0 : -1, SNOW_DEEP);
    }
}

static void paint_drag(const Pen *pen, int variant)
{
    for (int x = -14; x <= 14; x++) {                                    /* two furrows, a little apart, wandering */
        const int wob = (x + variant * 5) % 9 < 4 ? 0 : 1;
        put(pen, x, 0 + wob, PRINT);
        put(pen, x + (x % 2 == 0 ? 1 : 0), -1 + wob, SNOW_DEEP);
    }
    put(pen, 15, 0, BONE_SHADE);                                         /* a fingerbone at the end of it */
    put(pen, 16, 0, BONE);
}

static void paint_bone_pile(const Pen *pen, int variant)
{
    mound(pen, 0, 15, 4);
    for (int k = 0; k < 7; k++) {
        const int x = -6 + k * 2;
        const int up = 2 + (k * 3 + variant) % 4;
        rect(pen, x, up, x + 1, up, k % 2 ? BONE : BONE_LIT);
        put(pen, x, up - 1, BONE_SHADE);
    }
    skull(pen, 1 + variant, 4, variant);
}

static void paint_wreck(const Pen *pen, int variant)
{
    mound(pen, 0, 15, 3);
    for (int k = 0; k < 14; k++) {                                       /* a plank leaning on a runner, another flat */
        put(pen, -6 + k, 1 + k / 4, k % 5 == 4 ? WOOD_DARK : WOOD_LIT);
        put(pen, -6 + k, 2 + k / 4, WOOD);
    }
    for (int k = 0; k < 10; k++) {
        put(pen, -2 + k, 1 + (k > 6 ? (k - 6) : 0), STEEL);
    }
    rect(pen, 4 + variant, 2, 5 + variant, 7, WOOD);
    put(pen, 5 + variant, 7, WOOD_LIT);
    rect(pen, -5, 2, -3, 2, 0x9c3a40);                                    /* a flake of red paint */
}

static void paint_dead_tree(const Pen *pen, int variant)
{
    const int height = 30 + variant * 3;
    for (int up = 0; up < height; up++) {                                /* a trunk that leans away from the wind and thins as it rises */
        const int lean = up * up / 90;
        const int w = up < 6 ? 3 : (up < 18 ? 2 : 1);
        for (int dx = 0; dx < w; dx++) {
            put(pen, -1 - lean + dx, up, dx == w - 1 ? WOOD_LIT : (dx == 0 ? WOOD_DARK : WOOD));
        }
        if (up > 7 && up % 6 == 1) {                                     /* boughs: long ones low, drooping, snow on top, twigs at the ends */
            const int side = (up / 6) % 2 ? 1 : -1;
            const int len = 3 + (height - up) / 4;
            for (int k = 1; k <= len; k++) {
                put(pen, -1 - lean + side * k, up + k / 3 - (k > len - 2 ? 1 : 0), WOOD);
                if (k % 2 == 0) {
                    put(pen, -1 - lean + side * k, up + k / 3 + 1, SNOW);
                }
            }
        }
    }
    put(pen, -3, 14, BONE);                                              /* bones tangled in the boughs: a rib, a skull */
    put(pen, -4, 15, BONE_LIT);
    put(pen, -4, 14, BONE_SHADE);
    skull(pen, 4 + variant, 9, 0);
    rect(pen, -3, 0, 1, 1, SNOW);                                        /* snow banked against the roots */
}

/*
 * The wind-shelter rock (the user, 2026-12-14: "I dont know what these are... this design needs improved"): a cluster of three rounded boulders, lit from the upper right (pale stone on
 * the right and the top, dark rock on the left and below), cracked, a cap of snow on the top of each, and the drift that the rock has made in its lee, sloping away to the left, where
 * the wind does not reach. Solid shapes with their own outline, so it reads as a rock at game scale.
 */
typedef struct Boulder {
    float cx;
    float cy;
    float rx;
    float ry;
} Boulder;

static const Boulder k_boulders[PASS_PROP_VARIANTS][3] = {
    { { 0.0f, 6.5f, 9.0f, 7.5f }, { -9.5f, 3.5f, 5.0f, 4.0f }, { 9.5f, 2.5f, 5.0f, 3.5f } },
    { { 0.5f, 8.0f, 10.0f, 9.0f }, { -10.5f, 4.0f, 5.5f, 4.5f }, { 10.5f, 3.0f, 4.5f, 3.5f } },
    { { -1.0f, 9.0f, 10.5f, 10.0f }, { -11.0f, 4.0f, 5.0f, 4.5f }, { 11.0f, 3.5f, 5.0f, 4.0f } } };

/* Is (x, up) inside the cluster? `light` is then how much the nearest boulder's surface there faces the upper right (-1 .. 1), `cap` how far up that boulder's face it is (-1 .. 1). */
static bool rock_inside(int variant, int x, int up, float *light, float *cap)
{
    bool inside = false;
    float best = 99.0f;
    for (int i = 0; i < 3; i++) {
        const Boulder *b = &k_boulders[variant][i];
        const float nx = ((float)x + 0.5f - b->cx) / b->rx;
        const float ny = ((float)up + 0.5f - b->cy) / b->ry;
        const float r2 = nx * nx + ny * ny;
        if (r2 <= 1.0f) {
            inside = true;
            if (r2 < best) {
                best = r2;
                *light = clampf(nx * 0.55f + ny * 0.8f, -1.0f, 1.0f);
                *cap = ny;
            }
        }
    }
    return inside;
}

static void paint_shelter_rock(const Pen *pen, int variant)
{
    const int v = variant < 0 ? 0 : (variant >= PASS_PROP_VARIANTS ? PASS_PROP_VARIANTS - 1 : variant);
    for (int x = -24; x <= 17; x++) {
        const int drift = x < -8 && x > -22 ? (int)floorf(6.0f * (1.0f - (float)(-8 - x) / 14.0f) + 0.5f) : 0;       /* the drift the rock has made in its lee */
        for (int up = 0; up < 22; up++) {
            float light = 0.0f;
            float cap = 0.0f;
            float l2;
            float c2;
            if (rock_inside(v, x, up, &light, &cap)) {
                const bool edge = (up > 0 && !rock_inside(v, x, up - 1, &l2, &c2)) || !rock_inside(v, x - 1, up, &l2, &c2) || !rock_inside(v, x + 1, up, &l2, &c2) ||
                                  !rock_inside(v, x, up + 1, &l2, &c2);
                uint32_t rgb = light > 0.55f ? STONE_LIT : (light > 0.1f ? STONE : (light > -0.45f ? STONE_DARK : ROCK));
                if ((x * 3 + up * 5) % 13 == 0 && cap < 0.5f && cap > -0.7f) {
                    rgb = light > 0.1f ? STONE_DARK : ROCK_DARK;                                                       /* a crack */
                }
                if (cap > 0.5f + 0.25f * (float)(((x + 40) * 7) % 3) / 2.0f) {
                    rgb = light > 0.0f ? SNOW : SNOW_SHADE;                                                            /* the snow on top */
                }
                put(pen, x, up, edge ? INK : rgb);
            } else if (up < drift) {
                put(pen, x, up, up == drift - 1 ? SNOW : SNOW_SHADE);
            }
        }
    }
    rect(pen, -9, 0, -8, 0, SNOW_SHADE);                                                                               /* the drift meets the rock's foot */
    put(pen, 5, 8 + v, STONE_LIT);                                                                                     /* a glint on a corner */
}

static void paint_lantern_post(const Pen *pen, int variant, float time)
{
    (void)variant;
    for (int up = 0; up < 24; up++) {
        put(pen, 0, up, up % 5 == 4 ? WOOD_DARK : WOOD);
        put(pen, 1, up, WOOD_LIT);
    }
    rect(pen, -1, 24, 3, 24, WOOD_DARK);                                  /* a crossbar and a hook */
    rect(pen, 2, 20, 2, 23, IRON);
    const int flick = (int)floorf(sinf(time * 7.0f + (float)pen->sx) * 0.9f + 0.5f);
    rect(pen, 0, 16, 5, 19, IRON);                                        /* the lantern's cage, glass lit amber */
    rect(pen, 1, 17, 4, 18, AMBER);
    put(pen, 2, 17 + (flick > 0 ? 1 : 0), AMBER_HOT);
    put(pen, 3, 18, AMBER_HOT);
    rect(pen, 0, 20, 5, 20, IRON);
    put(pen, 2, 21, SNOW);
    put(pen, 3, 21, SNOW);
    rect(pen, -2, 0, 3, 1, SNOW);
}

static void paint_headstone(const Pen *pen, int variant)
{
    const int lean = variant == 1 ? 1 : 0;
    const int w = variant == 2 ? 4 : 5;
    const int h = variant == 2 ? 15 : 12;
    for (int up = 0; up < h; up++) {
        const int arch = up >= h - 3 ? (h - up == 1 ? 3 : (h - up == 2 ? 1 : 0)) : 0;
        const int shift = lean * up / 6;
        for (int dx = -w + arch; dx <= w - arch; dx++) {
            put(pen, dx + shift, up, dx > w - 3 ? STONE_LIT : (up < 3 ? STONE_DARK : STONE));
        }
        put(pen, -w - 1 + arch + shift, up, INK);
        put(pen, w + 1 - arch + shift, up, INK);
    }
    if (variant == 2) {
        rect(pen, -1 + lean * 2, 5, 1 + lean * 2, 11, STONE_DARK);                    /* a cross cut into the face */
        rect(pen, -3 + lean * 2, 8, 3 + lean * 2, 9, STONE_DARK);
    } else {
        rect(pen, -2, 6, 2, 6, STONE_DARK);                                 /* worn lines of an epitaph */
        rect(pen, -2, 4, 1, 4, STONE_DARK);
        put(pen, 0, 9, STONE_DARK);
    }
    rect(pen, -w + lean * 2, h, w + lean * 2, h, INK);
    rect(pen, -w + 1, h - 1, w - 1, h - 1, SNOW);                         /* a cap of snow, snow banked at the foot */
    rect(pen, -w - 2, 0, w + 2, 1, SNOW);
    put(pen, -w - 3, 0, SNOW_SHADE);
}

static void paint_grave_marker(const Pen *pen, int variant)
{
    const int lean = variant - 1;
    for (int up = 0; up < 12; up++) {
        const int x = lean * up / 5;
        put(pen, x, up, WOOD);
        put(pen, x + 1, up, WOOD_LIT);
    }
    const int cx = lean * 8 / 5;
    rect(pen, cx - 3, 8, cx + 4, 8, WOOD_LIT);                                  /* the cross-piece */
    rect(pen, cx - 3, 9, cx + 4, 9, WOOD);
    put(pen, cx - 3, 10, SNOW);
    put(pen, cx + 2, 10, SNOW);
    rect(pen, -2, 0, 3, 1, SNOW);
    put(pen, cx + 5, 8, WOOD_DARK);                                                /* a rag tied to it */
    put(pen, cx + 6, 7, CLOTH);
    put(pen, cx + 6, 6, CLOTH_LIT);
}

#define BANNER_COLOURS 3
#define BANNER_COLS 16              /* the cloth's width... */
#define BANNER_ROWS 27              /* ...and its longest drop (at the two tails) */
#define BANNER_TOP 37               /* the height of the cross-piece's underside above the snow */
#define BANNER_GOLD 0xd9aa3c
#define BANNER_GOLD_DARK 0x8a6422
#define BANNER_INK 0x0a0e24
#define BANNER_EMBER 0xffa24a

/* Three colours, each against the night: a field in four tones (lit, mid, shade, deep) and the colour of its trim. Crimson and gold; black-violet and frost; rust and bone. */
static const uint32_t k_banner_cloth[BANNER_COLOURS][5] = {
    { 0xe04a58, 0xa82a40, 0x741a36, 0x440e24, 0xd9aa3c },
    { 0x5a4a98, 0x3a2e72, 0x261e50, 0x14102e, 0xb9d2f4 },
    { 0xd8742e, 0xa44c22, 0x742e1c, 0x44180f, 0xf0e4c0 },
};

/* The emblem sewn on the cloth, in cloth px (c across from the left, d down from the cross-piece): a horned skull with ember eyes over two crossed bones.
 * 0 none, 1 bone, 2 the dark of it, 3 ember, 4 a bone in shade. */
static int banner_emblem(int c, int d)
{
    static const char *const k_skull[9] = {
        "1..........1",
        "11.111111.11",
        ".1111111111.",
        "..11111111..",
        "..12211221..",
        "..12311321..",
        "..11122111..",
        "...111111...",
        "...1.11.1...",
    };
    const int sc = c - 2;
    const int sd = d - 3;
    if (sc >= 0 && sc < 12 && sd >= 0 && sd < 9) {
        const char g = k_skull[sd][sc];
        if (g == '1') {
            return sd >= 7 || sc <= 2 ? 4 : 1;                                                           /* lit from the upper right, shaded at the jaw and the left edge */
        }
        return g == '2' ? 2 : (g == '3' ? 3 : 0);
    }
    const int bd = d - 13;                                                                         /* the bones: two diagonals, two px wide, a knob at each end */
    if (bd >= 0 && bd < 6) {
        const int a = 3 + bd * 8 / 5;
        const int b = 12 - bd * 8 / 5;
        if (c == a || c == a + 1 || c == b || c == b - 1) {
            return bd == 0 || bd == 5 ? 1 : 4;
        }
    }
    return 0;
}

/* One pixel of the cloth: its colour (or SHAPE_NO_COLOUR = -1 for a tear), at column `c`, row `d` below the cross-piece, `drop` rows long in this column. */
static int banner_pixel(const uint32_t *cloth, int c, int d, int drop, float fold_phase)
{
    const bool edge = c == 0 || c == BANNER_COLS - 1 || d == drop - 1;
    if (edge) {
        return (int)BANNER_INK;
    }
    const bool tattered = d > 12 && ((c * 7 + d * 13) % 17 == 0 || (d > BANNER_ROWS - 8 && (c * 5 + d * 3) % 11 == 0));        /* bitten away */
    if (tattered) {
        return -1;
    }
    const bool trim = c == 1 || c == BANNER_COLS - 2 || d == 0 || d == 1 || d == drop - 2;
    if (trim) {
        return (int)((c + d) % 4 == 0 ? BANNER_GOLD_DARK : cloth[4]);
    }
    const int emblem = banner_emblem(c, d);
    if (emblem != 0) {
        return emblem == 1 ? BONE_LIT : (emblem == 2 ? SOCKET : (emblem == 3 ? BANNER_EMBER : BONE_SHADE));
    }
    int fold = (int)floorf(sinf((float)c * 0.9f + fold_phase) * 1.5f + 1.5f);                      /* soft vertical folds: lit, mid, shade */
    fold = fold < 0 ? 0 : (fold > 2 ? 2 : fold);
    int tone = 2 - fold;
    if (c >= BANNER_COLS - 4) {
        tone = tone > 0 ? tone - 1 : 0;                                                            /* the light comes from the upper right */
    }
    if (d > drop - 6) {
        tone = tone + 1 > 3 ? 3 : tone + 1;                                                         /* the hem is worn dark */
    }
    return (int)cloth[tone];
}

/*
 * The banner on its pole (the user, 2026-12-14: "the flags suck, redesign them", twice): a war banner hung from a cross-piece with brass ends and a spear-point, lashed with rope,
 * a deep swallow-tailed cloth in crimson, black-violet or rust (against the night, with a trim that shines), a sewn horned skull with ember eyes over crossed bones, edges worn and
 * bitten, the pole planted in a cairn. In the wind the cloth sways in waves down its length and its tails stream to the left (`wind`: 0 .. 1; a breath even on a calm night).
 */
static void paint_banner(const Pen *pen, int variant, float time, float wind)
{
    const uint32_t *cloth = k_banner_cloth[(unsigned)variant % BANNER_COLOURS];
    for (int up = 0; up < BANNER_TOP + 3; up++) {                                                 /* the pole: two px, lit on the right, ringed */
        put(pen, 0, up, up % 7 == 6 ? WOOD_DARK : WOOD);
        put(pen, 1, up, up % 7 == 6 ? WOOD : WOOD_LIT);
    }
    rect(pen, -3, 0, 4, 1, STONE_DARK);                                                          /* a cairn at its foot, snow on the stones */
    rect(pen, -2, 2, 3, 2, STONE);
    put(pen, 1, 2, STONE_LIT);
    put(pen, 2, 2, STONE_LIT);
    rect(pen, -3, 2, -3, 2, SNOW);
    rect(pen, 2, 0, 4, 0, SNOW);
    put(pen, 0, BANNER_TOP + 3, STEEL);                                                          /* the spear-point on top */
    put(pen, 1, BANNER_TOP + 3, BANNER_GOLD);
    put(pen, 0, BANNER_TOP + 4, STEEL);
    put(pen, 1, BANNER_TOP + 4, STEEL);
    put(pen, 0, BANNER_TOP + 5, BANNER_GOLD);
    rect(pen, -10, BANNER_TOP, 11, BANNER_TOP + 1, WOOD);                                         /* the cross-piece */
    rect(pen, -10, BANNER_TOP + 1, 11, BANNER_TOP + 1, WOOD_LIT);
    for (int end = 0; end < 2; end++) {                                                          /* a brass ball at each end */
        const int x = end == 0 ? -12 : 12;
        rect(pen, x, BANNER_TOP, x + 1, BANNER_TOP + 1, BANNER_GOLD);
        put(pen, x, BANNER_TOP, BANNER_GOLD_DARK);
    }
    const float stream = 0.05f + 0.25f * wind;                                                    /* how far each row down it the cloth is carried to the left */
    const float phase = time * 0.9f + (float)pen->sx * 0.17f;
    for (int c = 0; c < BANNER_COLS; c++) {
        const int from_edge = c < BANNER_COLS / 2 ? c : BANNER_COLS - 1 - c;
        const int drop = BANNER_ROWS - (from_edge < 4 ? 0 : (from_edge - 3) * 3);                 /* a swallow tail: the middle is cut up into a deep V */
        for (int d = 0; d < drop; d++) {
            const float depth = (float)d / (float)BANNER_ROWS;
            const float sway = sinf(time * 2.6f - (float)d * 0.42f + (float)pen->sx * 0.3f) * (0.35f + 1.5f * wind) * depth;
            const int dx = -(int)floorf((float)d * stream + sway + 0.5f);
            const int colour = banner_pixel(cloth, c, d, drop, phase + sway * 0.4f);
            if (colour >= 0) {
                put(pen, -8 + c + dx, BANNER_TOP - 1 - d, (uint32_t)colour);
            }
        }
    }
    for (int tie = 0; tie < 3; tie++) {                                                          /* the rope that lashes it to the cross-piece */
        const int x = -6 + tie * 6;
        put(pen, x, BANNER_TOP + 2, WOOD_DARK);
        put(pen, x, BANNER_TOP - 1, WOOD_DARK);
        put(pen, x + 1, BANNER_TOP - 1, WOOD);
    }
}

void draw_pass_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, PassPropKind kind, int variant, int sx, int sy, float time, float wind)
{
    const Pen pen = { renderer, sx, sy };
    switch (kind) {
    case PROP_SKULL:
        paint_skull(&pen, variant);
        break;
    case PROP_RIBCAGE:
        paint_ribcage(&pen, variant);
        break;
    case PROP_FEMURS:
        paint_femurs(&pen, variant);
        break;
    case PROP_SPINE:
        paint_spine(&pen, variant);
        break;
    case PROP_SWORD:
        paint_sword(&pen, variant);
        break;
    case PROP_SHIELD:
        paint_shield(&pen, variant);
        break;
    case PROP_FOOTPRINTS:
        paint_footprints(&pen, variant);
        break;
    case PROP_DRAG:
        paint_drag(&pen, variant);
        break;
    case PROP_BONE_PILE:
        paint_bone_pile(&pen, variant);
        break;
    case PROP_WRECK:
        paint_wreck(&pen, variant);
        break;
    case PROP_DEAD_TREE:
        paint_dead_tree(&pen, variant);
        break;
    case PROP_BANNER:
        paint_banner(&pen, variant, time, wind);
        break;
    case PROP_SHELTER_ROCK:
        paint_shelter_rock(&pen, variant);
        break;
    case PROP_LANTERN_POST:
        paint_lantern_post(&pen, variant, time);
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx + 3, sy - 19, (int)(150.0f + 22.0f * sinf(time * 5.0f + (float)sx)));
        break;
    case PROP_HEADSTONE:
        paint_headstone(&pen, variant);
        break;
    case PROP_GRAVE_MARKER:
    case PROP_KIND_COUNT:
        paint_grave_marker(&pen, variant);
        break;
    }
}

static void draw_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time, bool banners)
{
    for (int i = 0; i < game->pass.props.count; i++) {
        const PassProp *prop = &game->pass.props.items[i];
        if (!prop->active || (prop->kind == PROP_BANNER) != banners) {
            continue;
        }
        const int sx = origin_x + to_pixel(prop->x);
        if (sx < -24 || sx > view_w + 24) {
            continue;
        }
        draw_pass_prop_at(renderer, sheet, prop->kind, prop->variant, sx, to_pixel(prop->y), time, clampf(wind_strength(&game->pass.wind) / (WIND_BASE_PX + WIND_GUST_PX), 0.0f, 1.0f));
    }
}

void draw_pass_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    draw_props(renderer, sheet, game, origin_x, view_w, time, false);
}

void draw_pass_banners(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    draw_props(renderer, sheet, game, origin_x, view_w, time, true);
}
