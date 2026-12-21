/*
 * draw_fort_props.[ch] - What is scattered over the Snow Fort (see draw_fort_props.h).
 */
#include "render/draw_fort_props.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_flame_light.h"
#include "render/draw_util.h"
#include "render/lighting.h"

#define INK        0x0e1330
#define SNOW       0xf6faff
#define SNOW_SHADE 0xb9cdee
#define SNOW_DEEP  0x8aa2d8
#define ICE        0xa5d8ff
#define WOOD       0x6a4c3a
#define WOOD_LIT   0x9a7656
#define WOOD_DARK  0x3a2820
#define STEEL      0x9aa6cc
#define STEEL_LIT  0xdfe6fa
#define IRON       0x3a4260
#define IRON_DARK  0x20263f
#define RED        0xb8283c
#define RED_LIT    0xe85a64
#define RED_DARK   0x6a1428
#define GOLD       0xf2c14e
#define GOLD_DARK  0xa6761f
#define PLUM       0x7a3a8e
#define PLUM_LIT   0xb06ac2
#define STRAW      0xd8b869
#define STRAW_DARK 0x9c7f3c
#define CLOTH      0xb89462
#define CLOTH_DARK 0x7a5f38
#define CHALK      0xdfe9ff
#define PRINT      0x6a82bc

/* One pixel, `up` px above the floor and `x` px right of the prop's middle. */
typedef struct Pen {
    SDL_Renderer *renderer;
    int sx;
    int sy;
    int pass;               /* 0: the ink round everything (one pixel out on four sides), 1: the colours */
} Pen;

static void put(const Pen *pen, int x, int up, uint32_t rgb)
{
    if (pen->pass == 0) {                                               /* the ink never goes under the floor line: a prop stands ON the snow, no dark line under it (the user, 2026-12-20) */
        const int y = pen->sy - 1 - up;
        for (int dy = 0; dy < 3 && y + dy < pen->sy; dy++) {         /* the same 3 x 3 square, cut at the floor line */
            fill_row(pen->renderer, pen->sx + x - 1, y + dy, 3, INK);
        }
        fill_square(pen->renderer, INK, pen->sx + x, y - 1, 1);
        return;
    }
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

/* A snow heap `w` across and `h` tall, lit from the upper right. */
static void mound(const Pen *pen, int x, int w, int h)
{
    if (pen->pass == 0) {                                               /* snow on the floor is not inked */
        return;
    }
    for (int dx = -w / 2; dx <= w / 2; dx++) {
        const float t = (float)dx / ((float)w / 2.0f);
        const int top = (int)floorf((float)h * sqrtf(fmaxf(0.0f, 1.0f - t * t)) + 0.5f);
        for (int up = 0; up < top; up++) {
            put(pen, x + dx, up, up == top - 1 ? SNOW : (dx < -w / 4 ? SNOW_DEEP : SNOW_SHADE));
        }
    }
}

/* A snowball of radius r centred (x, up): bright upper right, blue shade lower left, an ink-blue edge. */
static void ball(const Pen *pen, int x, int up, int r)
{
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            const float d = sqrtf((float)(dx * dx + dy * dy));
            if (d > (float)r + 0.3f) {
                continue;
            }
            const float lit = ((float)dx - (float)dy) / (2.0f * (float)r);
            const uint32_t colour = d > (float)r - 0.6f && lit < 0.2f ? SNOW_DEEP : (lit > 0.25f ? SNOW : (lit > -0.35f ? SNOW_SHADE : SNOW_DEEP));
            put(pen, x + dx, up + dy, colour);
        }
    }
}

static void paint_snowballs(const Pen *pen, int variant)
{
    mound(pen, 0, 18, 3);
    ball(pen, -5, 4, 3);
    ball(pen, 2, 4, 3);
    ball(pen, -1, 9, 3);
    if (variant == 1) {
        ball(pen, 8, 3, 2);
    } else if (variant == 2) {
        ball(pen, -9, 3, 2);
    }
}

static void paint_shovel(const Pen *pen, int variant)
{
    mound(pen, 0, 13, 3);
    const int lean = variant == 1 ? 1 : 0;
    for (int up = 2; up < 21; up++) {                                   /* the shaft, a little aslant */
        const int x = (up - 2) * (lean == 1 ? 1 : -1) / 9;
        put(pen, x, up, up % 6 == 5 ? WOOD_DARK : WOOD_LIT);
        put(pen, x + 1, up, WOOD_DARK);
    }
    const int top = (20 - 2) * (lean == 1 ? 1 : -1) / 9;
    rect(pen, top - 2, 21, top + 3, 21, WOOD_LIT);                      /* the T-grip */
    rect(pen, top - 2, 22, top + 3, 22, WOOD);
    rect(pen, -2, 0, 3, 5, STEEL);                                      /* the blade in the snow */
    rect(pen, 2, 1, 3, 5, STEEL_LIT);
    rect(pen, -2, 0, -2, 4, IRON);
}

static void paint_bucket(const Pen *pen, int variant)
{
    mound(pen, 3, 11, 2);
    const int w = 5;                                                    /* a tin bucket, tipped on its side half in the snow when variant 2 */
    if (variant == 2) {
        rect(pen, -7, 0, 2, 7, STEEL);
        rect(pen, 0, 0, 2, 7, STEEL_LIT);
        rect(pen, -7, 0, -7, 7, IRON);
        rect(pen, -3, 7, 1, 7, IRON);
        rect(pen, -6, 2, 0, 2, IRON);
        ball(pen, 5, 3, 3);
        return;
    }
    for (int up = 0; up < 9; up++) {
        const int half = w + (up > 6 ? 1 : 0) - (up < 2 ? 1 : 0);
        rect(pen, -half, up, half, up, up % 4 == 3 ? IRON : STEEL);
        put(pen, half, up, STEEL_LIT);
        put(pen, half - 1, up, STEEL_LIT);
        put(pen, -half, up, IRON);
    }
    rect(pen, -w - 1, 9, w + 1, 9, STEEL_LIT);                          /* the rim */
    rect(pen, -w + 1, 9, w - 1, 9, IRON_DARK);
    ball(pen, 0, 11, 3);                                                /* a snowball in it */
    for (int x = -w; x <= w; x += 1) {                                  /* the handle's wire */
        put(pen, x, 12 + (abs(x) > 3 ? 0 : 1) + (abs(x) > 4 ? -1 : 0), IRON);
    }
}

static void paint_sled(const Pen *pen, int variant)
{
    mound(pen, 0, 26, 3);
    rect(pen, -13, 1, 12, 2, WOOD_DARK);                                /* the runners... */
    rect(pen, -13, 1, 12, 1, STEEL);
    put(pen, -14, 2, STEEL);
    put(pen, -14, 3, STEEL_LIT);
    put(pen, -15, 3, STEEL);
    rect(pen, -11, 3, 10, 4, WOOD);                                     /* ...the deck... */
    rect(pen, -11, 5, 10, 5, WOOD_LIT);
    for (int x = -9; x <= 9; x += 6) {
        rect(pen, x, 3, x, 6, WOOD_DARK);                               /* ...the knees between */
    }
    rect(pen, -11, 6, -9, 8, RED);                                      /* a red seat-back cushion: it is the Baron's */
    rect(pen, -10, 8, -9, 8, RED_LIT);
    for (int x = 10; x <= 15 + variant; x++) {                          /* the pull rope trailing into the snow */
        put(pen, x, 4 - (x - 10) / 3, CLOTH);
    }
}

static void paint_keep_out(const Pen *pen, int variant)
{
    (void)variant;
    mound(pen, 0, 11, 2);
    rect(pen, -1, 0, 0, 22, WOOD);                                      /* a post... */
    rect(pen, 0, 0, 0, 22, WOOD_LIT);
    rect(pen, -9, 14, 9, 21, WOOD_DARK);                                /* ...a board, red with a white band and the bars of a gate... */
    rect(pen, -8, 15, 8, 20, RED);
    rect(pen, -8, 19, 8, 20, RED_LIT);
    rect(pen, -8, 15, 8, 15, RED_DARK);
    for (int d = 0; d < 6; d++) {                                       /* ...crossed out in white */
        put(pen, -6 + d * 2, 15 + d, SNOW);
        put(pen, -5 + d * 2, 15 + d, SNOW);
        put(pen, 6 - d * 2, 15 + d, SNOW);
        put(pen, 5 - d * 2, 15 + d, SNOW);
    }
    rect(pen, -9, 21, 9, 21, SNOW);                                     /* snow along the top edge */
    rect(pen, -9, 13, -7, 13, SNOW_SHADE);
}

/* The prisoners' day board: a slate on two posts planted in the floor, scratched with groups of five, a day each. */
static void paint_tally(const Pen *pen, int variant)
{
    rect(pen, -10, 0, -9, 17, WOOD);                                    /* the posts, in the floor... */
    rect(pen, 9, 0, 10, 17, WOOD);
    rect(pen, -9, 0, -9, 17, WOOD_LIT);
    rect(pen, 10, 0, 10, 17, WOOD_LIT);
    rect(pen, -11, 0, -8, 1, STEEL);                                    /* ...each on a stone footing */
    rect(pen, 8, 0, 11, 1, STEEL);
    rect(pen, -11, 1, -11, 1, IRON);
    rect(pen, -11, 6, 11, 21, WOOD_DARK);                               /* the frame... */
    rect(pen, -10, 7, 10, 20, IRON_DARK);                               /* ...and the slate */
    rect(pen, -10, 20, 10, 20, IRON);
    for (int row = 0; row < 2; row++) {
        const int up = 15 - row * 6;
        const int groups = 3 - row + variant % 2;
        for (int g = 0; g < groups; g++) {
            for (int bar = 0; bar < 4; bar++) {
                rect(pen, -8 + g * 6 + bar, up, -8 + g * 6 + bar, up + 3, CHALK);
            }
            for (int d = 0; d < 6; d++) {
                put(pen, -9 + g * 6 + d, up + 1 + d / 3, PRINT);        /* the slash through them */
            }
        }
    }
}

/* The Baron's standard: a tall pole planted in a heap of snow and stones, a gold ball on top, a red swallow-tailed flag along it streaming in the wind with the Sugar Plum on it. */
static void paint_standard(const Pen *pen, int variant)
{
    mound(pen, 0, 15, 3);
    rect(pen, -3, 0, 3, 2, STEEL);                                      /* the footing */
    rect(pen, 1, 0, 3, 2, STEEL_LIT);
    rect(pen, -3, 0, -3, 1, IRON);
    const int top = 42 + variant * 2;
    rect(pen, -1, 2, 0, top, WOOD);
    rect(pen, 0, 2, 0, top, WOOD_LIT);
    rect(pen, -1, 2, -1, top, WOOD_DARK);
    rect(pen, -1, 14, 0, 14, IRON);                                     /* iron bands */
    rect(pen, -1, top - 8, 0, top - 8, IRON);
    rect(pen, -1, top + 1, 0, top + 2, GOLD);                           /* the gold ball finial */
    put(pen, 0, top + 3, GOLD);
    put(pen, 0, top + 1, GOLD_DARK);
    const int flag_top = top - 1;
    const int cols = 19;
    const int rows = 15;
    for (int col = 1; col <= cols; col++) {                             /* the flag streams to the left of the pole, its far end rippling more than its root; the end is a swallow tail: a V cut into it */
        const int wave = (int)lroundf((0.4f + (float)col * 0.11f) * sinf((float)col * 0.5f + (float)variant));
        for (int dy = 0; dy < rows; dy++) {
            const int notch = col - (cols - 7);
            if (notch > 0 && fabsf((float)dy - (float)(rows - 1) / 2.0f) < (float)notch * 1.2f) {
                continue;
            }
            const uint32_t colour = dy == 0 ? GOLD : (dy == rows - 1 ? RED_DARK : (dy >= rows - 4 ? RED : (col % 6 == 0 ? RED : RED_LIT)));
            put(pen, -col - 1, flag_top - dy + wave, colour);
        }
    }
    for (int dy = -3; dy <= 3; dy++) {                                  /* the Sugar Plum: a plum diamond with a gold heart, on the middle of the flag */
        for (int dx = -3; dx <= 3; dx++) {
            if (abs(dx) + abs(dy) <= 3) {
                const int wave = (int)lroundf((0.4f + 7.0f * 0.11f) * sinf(7.0f * 0.5f + (float)variant));
                put(pen, -8 + dx, flag_top - 7 + dy + wave, abs(dx) + abs(dy) <= 1 ? GOLD : (dx - dy > 1 ? PLUM_LIT : PLUM));
            }
        }
    }
}

static void paint_footprints(const Pen *pen, int variant)
{
    for (int i = 0; i < 4; i++) {                                       /* alternate boot prints in the snow, a drag mark beside them... */
        const int x = -12 + i * 7;
        const int up = i % 2;
        rect(pen, x, up, x + 2, up + 1, SNOW_DEEP);
        put(pen, x + 3, up + 1, SNOW_SHADE);
        put(pen, x, up, SNOW_SHADE);
    }
    if (variant != 0) {
        for (int x = -13; x <= 14; x++) {
            put(pen, x, 0, x % 4 == 0 ? SNOW_SHADE : SNOW_DEEP);        /* ...two furrows of something dragged to the cells */
            put(pen, x, 2, x % 5 == 0 ? SNOW_SHADE : SNOW_DEEP);
        }
    }
}

static void paint_dummy(const Pen *pen, int variant)
{
    mound(pen, 0, 13, 2);
    rect(pen, -1, 1, 0, 25, WOOD);                                      /* the post */
    rect(pen, 0, 1, 0, 25, WOOD_LIT);
    rect(pen, -9, 14, 9, 15, WOOD_DARK);                                /* the arms, tied to the post */
    rect(pen, -9, 15, 9, 15, WOOD);
    rect(pen, -5, 9, 5, 21, CLOTH);                                     /* a burlap body... */
    rect(pen, 1, 9, 5, 21, STRAW);
    rect(pen, -5, 9, -4, 21, CLOTH_DARK);
    for (int up = 11; up < 21; up += 3) {
        rect(pen, -5, up, 5, up, CLOTH_DARK);                           /* ...stitched */
    }
    for (int dy = -3; dy <= 3; dy++) {                                  /* a red target ring on its chest */
        for (int dx = -3; dx <= 3; dx++) {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= 9 && d2 >= 4) {
                put(pen, dx, 16 + dy, RED);
            }
        }
    }
    put(pen, 0, 16, RED_LIT);
    rect(pen, -4, 22, 4, 28, STRAW_DARK);                               /* the straw head... */
    rect(pen, 1, 22, 4, 28, STRAW);
    rect(pen, -5, 26, 5, 27, SNOW_SHADE);                               /* ...a snow cap, as the weather left it... */
    rect(pen, 0, 27, 5, 27, SNOW);
    put(pen, -2, 24, IRON_DARK);                                        /* ...and a stitched face */
    put(pen, 2, 24, IRON_DARK);
    if (variant == 2) {
        rect(pen, 7, 17, 11, 17, STEEL);                                /* a blade-cut sword stuck in it */
        rect(pen, 11, 15, 11, 19, WOOD_DARK);
    }
}

static void paint_rack(const Pen *pen, int variant)
{
    rect(pen, -14, 0, -13, 24, WOOD);                                   /* a weapon rack: two posts, two rails... */
    rect(pen, 13, 0, 14, 24, WOOD);
    rect(pen, -14, 0, -14, 24, WOOD_DARK);
    rect(pen, -14, 21, 14, 23, WOOD);
    rect(pen, -14, 23, 14, 23, WOOD_LIT);
    rect(pen, -14, 8, 14, 9, WOOD);
    rect(pen, -14, 9, 14, 9, WOOD_LIT);
    for (int i = 0; i < 4; i++) {                                       /* ...spears with leaf heads standing in it... */
        const int x = -10 + i * 4;
        rect(pen, x, 1, x, 30 - (i + variant) % 3 * 2, WOOD_LIT);
        put(pen, x, 31 - (i + variant) % 3 * 2, STEEL_LIT);
        put(pen, x - 1, 30 - (i + variant) % 3 * 2, STEEL);
        put(pen, x + 1, 30 - (i + variant) % 3 * 2, STEEL);
    }
    rect(pen, 7, 11, 12, 20, WOOD_DARK);                                /* ...and a round shield hung on it */
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            if (dx * dx + dy * dy <= 18) {
                put(pen, 9 + dx, 15 + dy, dx - dy > 2 ? WOOD_LIT : (dx * dx + dy * dy <= 4 ? STEEL : WOOD));
            }
        }
    }
}

/* The lamp post: a wooden pole planted in a heap of snow and stones, an iron-framed lantern with glowing panes standing on its top, a snow cap on the lantern. The pole's height is 26 + 3 per variant. */
#define LAMP_POLE_BASE   26
#define LAMP_POLE_STEP   3
static int lamp_top(int variant)
{
    return LAMP_POLE_BASE + variant * LAMP_POLE_STEP;
}

static void paint_torch(const Pen *pen, int variant)
{
    mound(pen, 0, 13, 3);
    rect(pen, -3, 0, 3, 2, STEEL);                                      /* the footing */
    rect(pen, 1, 0, 3, 2, STEEL_LIT);
    rect(pen, -3, 0, -3, 1, IRON);
    const int top = lamp_top(variant);
    rect(pen, -1, 2, 1, top, WOOD);                                     /* the pole: dark left, lit right */
    rect(pen, -1, 2, -1, top, WOOD_DARK);
    rect(pen, 1, 2, 1, top, WOOD_LIT);
    rect(pen, -1, 10, 1, 10, IRON);                                     /* an iron band, and a brace under the lantern */
    rect(pen, -2, top - 1, 2, top, IRON);
    put(pen, -3, top - 2, IRON);
    put(pen, 3, top - 2, IRON);
    rect(pen, -4, top + 1, 4, top + 1, IRON);                           /* the lantern's iron floor... */
    for (int up = top + 2; up <= top + 8; up++) {                       /* ...its glowing panes between iron posts... */
        rect(pen, -3, up, 3, up, up > top + 4 ? 0xffe9a0 : GOLD);
        put(pen, -4, up, IRON);
        put(pen, 4, up, IRON);
        put(pen, 0, up, IRON_DARK);
    }
    rect(pen, -4, top + 9, 4, top + 9, IRON);                           /* ...its roof, with a ring on top and snow on it */
    rect(pen, -3, top + 10, 3, top + 10, IRON_DARK);
    rect(pen, -2, top + 10, 2, top + 10, SNOW);
    rect(pen, -1, top + 11, 1, top + 11, SNOW_SHADE);
    put(pen, 0, top + 12, IRON);
}

static void paint_kind(const Pen *pen, FortPropKind kind, int variant)
{
    switch (kind) {
    case FORT_PROP_SNOWBALLS:
        paint_snowballs(pen, variant);
        break;
    case FORT_PROP_SHOVEL:
        paint_shovel(pen, variant);
        break;
    case FORT_PROP_BUCKET:
        paint_bucket(pen, variant);
        break;
    case FORT_PROP_SLED:
        paint_sled(pen, variant);
        break;
    case FORT_PROP_KEEP_OUT:
        paint_keep_out(pen, variant);
        break;
    case FORT_PROP_TALLY:
        paint_tally(pen, variant);
        break;
    case FORT_PROP_STANDARD:
        paint_standard(pen, variant);
        break;
    case FORT_PROP_FOOTPRINTS:
        if (pen->pass == 1) {                                           /* marks in the snow: not inked */
            paint_footprints(pen, variant);
        }
        break;
    case FORT_PROP_DUMMY:
        paint_dummy(pen, variant);
        break;
    case FORT_PROP_RACK:
        paint_rack(pen, variant);
        break;
    case FORT_PROP_TORCH:
    case FORT_PROP_KIND_COUNT:
        paint_torch(pen, variant);
        break;
    }
}

void draw_fort_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, FortPropKind kind, int variant, int sx, int sy, float time)
{
    const Pen ink = { renderer, sx, sy, 0 };
    const Pen colour = { renderer, sx, sy, 1 };
    paint_kind(&ink, kind, variant);
    if (kind == FORT_PROP_TORCH) {                                      /* the lantern's glow under its panes, then the panes, then the spark over them */
        FlameLight flame = { sx, sy - 1 - (lamp_top(variant) + 5), FLAME_TORCH, 0.8f, time, (float)(sx % 97), -1, 0.5f, 0 };
        flame_light_under(renderer, &sheet->lighting, &flame);
        paint_kind(&colour, kind, variant);
        flame_light_over(renderer, &sheet->lighting, &flame);
        return;
    }
    paint_kind(&colour, kind, variant);
}

void draw_fort_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < game->fort.props.count; i++) {
        const FortProp *prop = &game->fort.props.items[i];
        const int sx = origin_x + to_pixel(prop->x);
        if (!prop->active || sx < -FORT_PROP_REACH_X || sx > view_w + FORT_PROP_REACH_X) {
            continue;
        }
        draw_fort_prop_at(renderer, sheet, prop->kind, prop->variant, sx, to_pixel(prop->y), time);
    }
}
