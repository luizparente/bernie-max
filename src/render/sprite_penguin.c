/*
 * sprite_penguin.[ch] - The evil penguins, painted for each size and frame
 *   from proportions.
 */
#include "render/sprite_penguin.h"

#include "npc/penguin.h"
#include "render/frost.h"
#include "render/paint.h"

/*
 * ---- Evil penguins -----------------------------------------------------------
 * Painted for each size and frame from proportions, so every size is crisp
 * whole pixels (nothing is scaled): an egg of dark moonlit blue with an
 * ice-white belly, white eye patches with red eyes under angry brows, an
 * orange beak and feet, two flippers. The cell is the box plus a margin
 * (PENGUIN_PAD_X sideways, PENGUIN_PAD_Y above) for the beak, the flippers and
 * the dark outline; the penguin faces right.
 */
enum { PENGUIN_MAX_W = 28, PENGUIN_MAX_H = 34 };

#define PENGUIN_NONE (-1)

static const uint32_t k_pg_outline = 0x14122a;

static const uint32_t k_pg_body = 0x2c3160;

static const uint32_t k_pg_body_lit = 0x3f4a86;

static const uint32_t k_pg_rim = 0x6a79bd;

static const uint32_t k_pg_flipper = 0x232852;

static const uint32_t k_pg_belly = 0xe8eefc;

static const uint32_t k_pg_belly_shade = 0xaab8e0;

static const uint32_t k_pg_belly_deep = 0x8394cc;

static const uint32_t k_pg_beak = 0xffb02e;

static const uint32_t k_pg_beak_shade = 0xd9781e;

static const uint32_t k_pg_mouth = 0x8e1c2c;

static const uint32_t k_pg_foot = 0xff9a1f;

static const uint32_t k_pg_foot_shade = 0xc9601a;

static const uint32_t k_pg_eye = 0xe0352b;

static const uint32_t k_pg_eye_glint = 0xffe9a8;

typedef struct PenguinCanvas {
    int w, h;
    int32_t px[PENGUIN_MAX_H][PENGUIN_MAX_W];
} PenguinCanvas;

static void pg_set(PenguinCanvas *c, int x, int y, uint32_t rgb)
{
    if (x >= 0 && y >= 0 && x < c->w && y < c->h) {
        c->px[y][x] = (int32_t)rgb;
    }
}

static bool pg_on(const PenguinCanvas *c, int x, int y)
{
    return x >= 0 && y >= 0 && x < c->w && y < c->h &&
           c->px[y][x] != PENGUIN_NONE;
}

/* A flipper: a two-pixel-wide stroke from the shoulder to the tip. */
static void pg_flipper(PenguinCanvas *c, float sx, float sy, float tx, float ty,
                       uint32_t rgb, uint32_t rim)
{
    const int steps = (int)(fmaxf(fabsf(tx - sx), fabsf(ty - sy)) * 2.0f) + 1;
    for (int i = 0; i <= steps; i++) {
        const float t = (float)i / (float)steps;
        const int x = (int)floorf(sx + (tx - sx) * t);
        const int y = (int)floorf(sy + (ty - sy) * t);
        pg_set(c, x, y, rgb);
        pg_set(c, x + 1, y, t < 0.5f ? rgb : rim);
        if (t < 0.7f) {
            pg_set(c, x, y + 1, rgb);
        }
    }
}

static void paint_penguin(SDL_Surface *s, int ox, int oy, int arg)
{
    const int size = arg / PENGUIN_FRAMES;
    const PenguinFrame frame = (PenguinFrame)(arg % PENGUIN_FRAMES);
    const int bw = (int)penguin_width(size);
    const int bh = (int)penguin_height(size);

    PenguinCanvas c;
    c.w = bw + 2 * PENGUIN_PAD_X;
    c.h = bh + 1 + PENGUIN_PAD_Y;
    for (int y = 0; y < PENGUIN_MAX_H; y++) {
        for (int x = 0; x < PENGUIN_MAX_W; x++) {
            c.px[y][x] = PENGUIN_NONE;
        }
    }

    const float lean = frame == PENGUIN_STEP_A ? 1.0f
                     : frame == PENGUIN_STEP_B ? -1.0f
                     : frame == PENGUIN_HURT ? -1.0f : 0.0f;
    const int foot_h = bh >= 24 ? 3 : 2;
    const float top = (float)PENGUIN_PAD_Y;
    const float bottom = (float)(PENGUIN_PAD_Y + bh - foot_h + 1);   /* exclusive */
    const float height = bottom - top;
    const float cx = (float)PENGUIN_PAD_X + (float)bw / 2.0f;
    const float rx = (float)bw / 2.0f;

    /* The head and shoulders sway; the feet stay put. */
    #define SWAY(y) (lean * (1.0f - ((float)(y) + 0.5f - top) / height))
    #define HALF(y) (rx * sqrtf(fmaxf(0.0f, 1.0f - powf(2.0f * (((float)(y) + 0.5f - top) / height) - 1.0f, 2.0f))))

    /* Rear flipper first, so the body covers its root. */
    const float shoulder_y = top + height * 0.40f;
    const float arm = height * 0.40f;
    const float swing = frame == PENGUIN_STEP_A ? -1.0f
                      : frame == PENGUIN_STEP_B ? 1.0f : 0.0f;
    if (frame == PENGUIN_HURT) {
        pg_flipper(&c, cx - rx + 1.0f, shoulder_y + 1.0f, cx - rx - 2.0f,
                   shoulder_y - arm * 0.9f, k_pg_flipper, k_pg_flipper);
    } else {
        pg_flipper(&c, cx - rx + 1.0f + SWAY(shoulder_y), shoulder_y,
                   cx - rx - 1.0f + swing, shoulder_y + arm,
                   k_pg_flipper, k_pg_flipper);
    }

    /* The body: an egg, wide at the belly. */
    for (int y = (int)top; y < (int)bottom; y++) {
        const float t = ((float)y + 0.5f - top) / height;
        const float centre = cx + SWAY(y);
        const float half = HALF(y) * (0.84f + 0.16f * t);
        for (int x = 0; x < c.w; x++) {
            const float dx = (float)x + 0.5f - centre;
            if (fabsf(dx) > half) {
                continue;
            }
            uint32_t rgb = k_pg_body;
            if (dx > half * 0.45f) {
                rgb = k_pg_body_lit;                    /* the moon is up right */
            }
            if (dx > half - 1.0f || t < 0.10f) {
                rgb = k_pg_rim;
            }
            pg_set(&c, x, y, rgb);
        }
    }

    /* The belly. */
    const float belly_y = top + height * 0.64f;
    const float belly_ry = height * 0.33f;
    const float belly_rx = rx * 0.60f;
    for (int y = (int)floorf(belly_y - belly_ry); y <= (int)ceilf(belly_y + belly_ry); y++) {
        const float v = ((float)y + 0.5f - belly_y) / belly_ry;
        if (fabsf(v) > 1.0f) {
            continue;
        }
        const float centre = cx + SWAY(belly_y) + rx * 0.10f;
        const float half = belly_rx * sqrtf(1.0f - v * v);
        for (int x = 0; x < c.w; x++) {
            const float dx = (float)x + 0.5f - centre;
            if (fabsf(dx) > half || !pg_on(&c, x, y)) {
                continue;
            }
            uint32_t rgb = k_pg_belly;
            if (dx < -half * 0.45f || v > 0.55f) {
                rgb = k_pg_belly_shade;
            }
            if (dx < -half * 0.75f && v > 0.1f) {
                rgb = k_pg_belly_deep;
            }
            pg_set(&c, x, y, rgb);
        }
    }

    /* Feet. A foot lifted in a step is drawn a row higher. */
    const int fw = bw >= 15 ? 4 : 3;
    const int foot_top = PENGUIN_PAD_Y + bh - foot_h;           /* first row */
    const bool lift_rear = frame == PENGUIN_STEP_A || frame == PENGUIN_HURT;
    const bool lift_front = frame == PENGUIN_STEP_B || frame == PENGUIN_HURT;
    for (int pass = 0; pass < 2; pass++) {
        const bool front = pass == 1;
        const bool lifted = front ? lift_front : lift_rear;
        const int x0 = (int)floorf(cx + (front ? 0.15f * rx : -0.62f * rx) + 0.5f);
        for (int row = 0; row < foot_h; row++) {
            const int y = foot_top + row - (lifted ? 1 : 0);
            const uint32_t rgb = row == foot_h - 1 ? k_pg_foot_shade : k_pg_foot;
            for (int i = 0; i < fw + (front ? 1 : 0); i++) {
                pg_set(&c, x0 + i, y, rgb);
            }
        }
    }

    /* The front flipper, over the belly. */
    if (frame == PENGUIN_HURT) {
        pg_flipper(&c, cx + rx * 0.55f, shoulder_y + 1.0f, cx + rx + 2.0f,
                   shoulder_y - arm * 0.9f, k_pg_body_lit, k_pg_rim);
    } else {
        pg_flipper(&c, cx + rx * 0.50f + SWAY(shoulder_y), shoulder_y,
                   cx + rx * 0.62f - swing, shoulder_y + arm,
                   k_pg_body_lit, k_pg_rim);
    }

    /* The face: a white patch, red eyes, angry brows, a beak. */
    const int eye_w = bw >= 14 ? 3 : 2;
    const int eye_y = (int)floorf(top + height * 0.21f + 0.5f);
    const float face_x = cx + SWAY(eye_y) + rx * 0.22f;
    const int rear_x = (int)floorf(face_x - (float)(2 * eye_w + 1) / 2.0f + 0.5f);
    const int front_x = rear_x + eye_w + 1;
    for (int y = eye_y - 2; y <= eye_y + 2; y++) {
        for (int x = rear_x - 1; x <= front_x + eye_w; x++) {
            const bool corner = (y == eye_y - 2 || y == eye_y + 2) &&
                                (x == rear_x - 1 || x == front_x + eye_w);
            if (!corner && pg_on(&c, x, y)) {
                pg_set(&c, x, y, k_pg_belly);
            }
        }
    }
    for (int e = 0; e < 2; e++) {
        const int x0 = e == 0 ? rear_x : front_x;
        for (int i = 0; i < eye_w; i++) {
            pg_set(&c, x0 + i, eye_y, i == 0 && frame != PENGUIN_HURT
                                          ? k_pg_eye_glint : k_pg_eye);
            pg_set(&c, x0 + i, eye_y + 1, k_pg_eye);
        }
    }
    /* The brows slope down toward the beak and dip into the inner corner of
     * each eye: a scowl. A hurt penguin's are raised instead. */
    for (int e = 0; e < 2; e++) {
        for (int i = 0; i <= eye_w; i++) {
            const int drop = (int)floorf((float)i * 2.0f / (float)eye_w + 0.5f);
            const int x = e == 0 ? rear_x - 1 + i : front_x + eye_w - i;
            pg_set(&c, x, frame == PENGUIN_HURT ? eye_y - 2 : eye_y - 2 + drop,
                   k_pg_outline);
        }
    }

    /* The beak sticks out of the front of the face, open if it is hurt. */
    const int beak_y = eye_y + 3 + (frame == PENGUIN_HURT ? 0 : 0);
    const float beak_edge = cx + SWAY(beak_y) + HALF(beak_y) * (0.84f + 0.16f * (((float)beak_y + 0.5f - top) / height));
    const int beak_x = (int)floorf(beak_edge) - 2;
    const int beak_len = bh >= 22 ? 5 : 4;
    for (int i = 0; i < beak_len; i++) {
        pg_set(&c, beak_x + i, beak_y, k_pg_beak);
    }
    if (frame == PENGUIN_HURT) {
        for (int i = 0; i < beak_len - 1; i++) {
            pg_set(&c, beak_x + i, beak_y + 1, k_pg_mouth);
        }
        for (int i = 0; i < beak_len - 2; i++) {
            pg_set(&c, beak_x + i, beak_y + 2, k_pg_beak_shade);
        }
    } else {
        for (int i = 0; i < beak_len - 2; i++) {
            pg_set(&c, beak_x + i, beak_y + 1, k_pg_beak_shade);
        }
    }

    /* A dark outline round everything. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (pg_on(&c, x, y)) {
                continue;
            }
            if (pg_on(&c, x - 1, y) || pg_on(&c, x + 1, y) ||
                pg_on(&c, x, y - 1) || pg_on(&c, x, y + 1)) {
                paint_put(s, ox + x, oy + y, k_pg_outline, 255);
            }
        }
    }
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (c.px[y][x] != PENGUIN_NONE) {
                paint_put(s, ox + x, oy + y, (uint32_t)c.px[y][x], 255);
            }
        }
    }
    #undef SWAY
    #undef HALF
}

/* The same penguin, painted and then frozen. */
static void paint_penguin_frozen(SDL_Surface *s, int ox, int oy, int arg)
{
    paint_penguin(s, ox, oy, arg);
    const int size = arg / PENGUIN_FRAMES;
    frost_surface(s, (SDL_Rect){ ox, oy, (int)penguin_width(size) + 2 * PENGUIN_PAD_X, (int)penguin_height(size) + 1 + PENGUIN_PAD_Y });
}

SpriteId sprite_penguin_frozen(int size, PenguinFrame frame)
{
    return (SpriteId)(sprite_penguin(size, frame) - SPRITE_PENGUIN_0 + SPRITE_PENGUIN_FROZEN_0);
}

SpriteId sprite_penguin(int size, PenguinFrame frame)
{
    size = size < 0 ? 0 : (size >= PENGUIN_SIZES ? PENGUIN_SIZES - 1 : size);
    return (SpriteId)(SPRITE_PENGUIN_0 + size * PENGUIN_FRAMES + (int)frame);
}

void penguin_sprites_define(SpriteDef *defs)
{
    for (int size = 0; size < PENGUIN_SIZES; size++) {
        for (int frame = 0; frame < PENGUIN_FRAMES; frame++) {
            sprite_define(defs, SPRITE_PENGUIN_0 + size * PENGUIN_FRAMES + frame,
                          (int)penguin_width(size) + 2 * PENGUIN_PAD_X,
                          (int)penguin_height(size) + 1 + PENGUIN_PAD_Y,
                          paint_penguin, size * PENGUIN_FRAMES + frame);
            sprite_define(defs, SPRITE_PENGUIN_FROZEN_0 + size * PENGUIN_FRAMES + frame,
                          (int)penguin_width(size) + 2 * PENGUIN_PAD_X,
                          (int)penguin_height(size) + 1 + PENGUIN_PAD_Y,
                          paint_penguin_frozen, size * PENGUIN_FRAMES + frame);
        }
    }
}
