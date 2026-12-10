/*
 * sprite_tree.[ch] - The pine trees, painted for each size and look from
 *   proportions.
 */
#include "render/sprite_tree.h"

#include "render/paint.h"
#include "world/tree.h"

/*
 * ---- Pine trees ---------------------------------------------------------------
 * Painted for each size and snow pattern from proportions, so every size is
 * crisp whole pixels. Tiers of boughs, lowest first and each upper tier laid
 * over the one below with its ragged, scalloped edge and a shadow cast under
 * it; the moonlit side (right) is lighter and the left sinks into deep green.
 * Snow lies along the upper edge of every bough, thicker and brighter on the
 * moonlit side, with a few clumps on the tiers, a cap at the tip and a mound
 * round the foot of the trunk. A dark outline goes round the lot. The look
 * (0..TREE_LOOKS-1) changes the raggedness, the width of the tiers and where
 * the clumps sit; the renderer mirrors some trees for more variety.
 */
enum { TREE_MAX_W = 52, TREE_MAX_H = 78 };

#define TREE_NONE (-1)

static const uint32_t k_tr_outline = 0x08191c;

static const uint32_t k_tr_deep = 0x0e2a2a;

static const uint32_t k_tr_body = 0x1a4239;

static const uint32_t k_tr_mid = 0x245a47;

static const uint32_t k_tr_lit = 0x34805a;

static const uint32_t k_tr_high = 0x56a876;

static const uint32_t k_tr_snow = 0xf4f9ff;

static const uint32_t k_tr_snow_lit = 0xffffff;

static const uint32_t k_tr_snow_shade = 0xb6c9ee;

static const uint32_t k_tr_snow_deep = 0x8197cf;

static const uint32_t k_tr_trunk = 0x4b2f24;

static const uint32_t k_tr_trunk_lit = 0x70492f;

static const uint32_t k_tr_trunk_deep = 0x2e1c17;

typedef struct TreeCanvas {
    int w, h;
    int px[TREE_MAX_H][TREE_MAX_W];             /* colour, or TREE_NONE */
    signed char tier[TREE_MAX_H][TREE_MAX_W];   /* which tier, -2 trunk, -3 mound */
} TreeCanvas;

static bool tr_on(const TreeCanvas *c, int x, int y)
{
    return x >= 0 && y >= 0 && x < c->w && y < c->h && c->px[y][x] != TREE_NONE;
}

static void tr_set(TreeCanvas *c, int x, int y, uint32_t rgb, int tier)
{
    if (x >= 0 && y >= 0 && x < c->w && y < c->h) {
        c->px[y][x] = (int)rgb;
        c->tier[y][x] = (signed char)tier;
    }
}

static uint32_t tr_hash(int a, int b, int c, uint32_t salt)
{
    return hash2(a * 131 + c, b, salt);
}

/* One needle-textured bough pixel: `side` is -1 (shaded) .. +1 (moonlit). */
static uint32_t tr_bough_colour(int dx, int y, int side, uint32_t noise)
{
    uint32_t rgb = side > 0 ? k_tr_lit : (side < 0 ? k_tr_deep : k_tr_body);
    if (side == 0 && (noise & 3u) == 0u) {
        rgb = k_tr_mid;                         /* a few lighter needles */
    }
    if (((dx * 2 + y) % 5 + 5) % 5 == 0) {      /* diagonal needle streaks */
        rgb = rgb == k_tr_deep ? k_tr_body
            : (rgb == k_tr_body ? k_tr_mid
            : (rgb == k_tr_mid ? k_tr_lit : k_tr_high));
    }
    return rgb;
}

void tree_paint(SDL_Surface *s, int ox, int oy, int size, int look, bool snowy)
{
    static TreeCanvas c;
    const int total = tree_height(size);
    const int width = tree_width(size);

    c.w = width + 2 * TREE_PAD_X;
    c.h = TREE_PAD_TOP + total + TREE_PAD_BELOW;
    for (int y = 0; y < TREE_MAX_H; y++) {
        for (int x = 0; x < TREE_MAX_W; x++) {
            c.px[y][x] = TREE_NONE;
            c.tier[y][x] = (signed char)TREE_NONE;
        }
    }
    const int cx = c.w / 2;
    const int ground = TREE_PAD_TOP + total;            /* the snow line's row */
    const int trunk_h = 4 + size / 2;
    const int trunk_half = size < 4 ? 1 : 2;

    /* The trunk, its foot sunk into the snow. */
    for (int y = ground - trunk_h; y < ground + TREE_PAD_BELOW; y++) {
        for (int dx = -trunk_half; dx <= trunk_half; dx++) {
            tr_set(&c, cx + dx, y,
                   dx == -trunk_half ? k_tr_trunk_deep
                   : (dx == trunk_half ? k_tr_trunk_lit : k_tr_trunk), -2);
        }
    }

    /* The boughs, lowest tier first. */
    const int first_row = TREE_PAD_TOP;
    const int last_row = ground - trunk_h;
    const int rows = last_row - first_row + 1;
    const int tiers = 2 + size / 2;
    int th = (rows * 2 + tiers) / (tiers + 1);          /* a tier's height */
    th = th < 6 ? 6 : th;
    const int max_half = (width - 1) / 2;
    int tier_top[8];
    int tier_half[8];

    for (int i = tiers - 1; i >= 0; i--) {
        const int top = first_row + (tiers > 1 ? i * (rows - th) / (tiers - 1) : 0);
        const float grow = 0.40f + 0.60f * (float)i / (float)(tiers > 1 ? tiers - 1 : 1);
        float reach = (float)max_half * grow * (0.88f + 0.12f * (float)look);
        reach = reach > (float)max_half ? (float)max_half : reach;
        const int bottom_half = (int)(reach + 0.5f);
        tier_top[i] = top;
        tier_half[i] = bottom_half;

        for (int r = 0; r < th; r++) {
            const int y = top + r;
            const int half = bottom_half * (r + 1) / th;
            const uint32_t h = tr_hash(i, r, look, 0x7ee1u);
            const int left = half + ((r >= 2 && (h & 7u) == 0u) ? 1 : 0) +
                             (r == th - 1 ? 1 : 0);
            const int right = half + ((r >= 2 && ((h >> 5) & 7u) == 0u) ? 1 : 0) +
                              (r == th - 1 ? 1 : 0);
            for (int dx = -left; dx <= right; dx++) {
                const int ext = dx < 0 ? left : right;
                int side = 0;
                if (dx > ext / 3 && dx > 0) {
                    side = 1;
                } else if (dx < -ext / 2) {
                    side = -1;
                }
                tr_set(&c, cx + dx, y,
                       tr_bough_colour(dx, y, side, tr_hash(dx, y, look, 0x11u)),
                       i);
            }
        }
        /* Scalloped boughs hanging from the tier's lower edge. */
        for (int dx = -bottom_half + 1; dx <= bottom_half - 1; dx++) {
            if ((((dx + look + i) % 3) + 3) % 3 == 0) {
                tr_set(&c, cx + dx, top + th, dx > 0 ? k_tr_mid : k_tr_body, i);
            }
        }
    }
    /* Shadow cast on a tier by the one above it: two rows under its edge. */
    for (int i = 0; i < tiers - 1; i++) {
        for (int x = 0; x < c.w; x++) {
            int bottom = -1;
            for (int y = 0; y < c.h; y++) {
                if (c.tier[y][x] == i) {
                    bottom = y;
                }
            }
            for (int k = 1; k <= 2 && bottom >= 0; k++) {
                const int y = bottom + k;
                if (y < c.h && c.tier[y][x] > i) {
                    c.px[y][x] = (int)(k == 1 ? k_tr_deep : k_tr_body);
                    if (k == 2 && x > cx) {
                        c.px[y][x] = (int)k_tr_deep;
                    }
                }
            }
        }
    }

    /* Snow along the upper edge of every bough, richer on the moonlit side. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            const int t = c.tier[y][x];
            if (t < 0 || (y > 0 && c.tier[y - 1][x] != TREE_NONE)) {
                continue;
            }
            const bool lit = x >= cx;
            const uint32_t h = tr_hash(x, y, look, 0x5a0u);
            const int inward = lit ? -1 : 1;
            tr_set(&c, x, y, lit ? k_tr_snow_lit : k_tr_snow_shade, t);
            /* Underneath, and a pixel or two further in along the bough. */
            if (c.tier[y + 1][x] == t) {
                tr_set(&c, x, y + 1, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (c.tier[y][x + inward] == t && ((h & 3u) != 0u || snowy)) {
                tr_set(&c, x + inward, y, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (c.tier[y][x + 2 * inward] == t && ((h & 1u) == 0u || snowy)) {
                tr_set(&c, x + 2 * inward, y, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if (c.tier[y][x + 3 * inward] == t && snowy && (h & 1u) != 0u) {
                tr_set(&c, x + 3 * inward, y, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
            if ((lit || snowy) && c.tier[y + 2][x] == t && (((h >> 4) & 1u) != 0u || snowy)) {
                tr_set(&c, x, y + 2, lit ? k_tr_snow : k_tr_snow_shade, t);
            }
        }
    }
    /* A few clumps resting on the tiers, in places that differ per look. */
    for (int i = 0; i < tiers; i++) {
        const int clumps = 2 + (int)(tr_hash(i, size, look, 0xc1u) % 3u) + (snowy ? 3 : 0);
        for (int k = 0; k < clumps; k++) {
            const uint32_t h = tr_hash(i, k, look + 3 * size, 0xc2u);
            const int span = tier_half[i] > 3 ? tier_half[i] - 2 : 1;
            const int x = cx + (int)(h % (uint32_t)(2 * span + 1)) - span;
            const int y = tier_top[i] + th / 3 + (int)((h >> 9) % (uint32_t)(th / 2 + 1));
            const bool lit = x >= cx;
            for (int dx = 0; dx < 3; dx++) {
                if (c.tier[y][x + dx] == i) {
                    tr_set(&c, x + dx, y, lit ? k_tr_snow : k_tr_snow_shade, i);
                }
            }
            if (c.tier[y + 1][x + 1] == i) {
                tr_set(&c, x + 1, y + 1, lit ? k_tr_snow : k_tr_snow_deep, i);
            }
        }
    }
    /* A snowy cap on the very tip. */
    tr_set(&c, cx, TREE_PAD_TOP, k_tr_snow_lit, 0);
    tr_set(&c, cx, TREE_PAD_TOP + 1, k_tr_snow, 0);
    tr_set(&c, cx + 1, TREE_PAD_TOP + 2, k_tr_snow_lit, 0);

    /* A little bank of snow banked round the foot of the trunk. */
    for (int k = 0; k < 2; k++) {
        const int y = ground - 2 + k;
        const int half = trunk_half + 1 + 2 * k;
        for (int dx = -half; dx <= half; dx++) {
            tr_set(&c, cx + dx, y, dx < -half / 2 ? k_tr_snow_shade : k_tr_snow, -3);
        }
    }

    /* A dark outline round everything, then the pixels themselves. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (tr_on(&c, x, y)) {
                continue;
            }
            /* The drift of snow has no outline: it melts into the ground. */
            #define TR_EDGE(px, py) (tr_on(&c, (px), (py)) && c.tier[(py)][(px)] != -3)
            if (TR_EDGE(x - 1, y) || TR_EDGE(x + 1, y) ||
                TR_EDGE(x, y - 1) || TR_EDGE(x, y + 1)) {
                paint_put(s, ox + x, oy + y, k_tr_outline, 255);
            }
            #undef TR_EDGE
        }
    }
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (c.px[y][x] != TREE_NONE) {
                paint_put(s, ox + x, oy + y, (uint32_t)c.px[y][x], 255);
            }
        }
    }
}

static void paint_tree(SDL_Surface *s, int ox, int oy, int arg)
{
    tree_paint(s, ox, oy, arg / TREE_LOOKS, arg % TREE_LOOKS, false);
}

SpriteId sprite_tree(int size, int look)
{
    size = size < 0 ? 0 : (size >= TREE_SIZES ? TREE_SIZES - 1 : size);
    look = look < 0 ? 0 : (look >= TREE_LOOKS ? TREE_LOOKS - 1 : look);
    return (SpriteId)(SPRITE_TREE_0 + size * TREE_LOOKS + look);
}

void tree_sprites_define(SpriteDef *defs)
{
    for (int size = 0; size < TREE_SIZES; size++) {
        for (int look = 0; look < TREE_LOOKS; look++) {
            sprite_define(defs, SPRITE_TREE_0 + size * TREE_LOOKS + look,
                          tree_width(size) + 2 * TREE_PAD_X,
                          TREE_PAD_TOP + tree_height(size) + TREE_PAD_BELOW,
                          paint_tree, size * TREE_LOOKS + look);
        }
    }
}
