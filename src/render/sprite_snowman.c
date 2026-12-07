/*
 * sprite_snowman.[ch] - The snowman's parts: body balls, heads with three
 *   faces, the hat and the ball in hand.
 */
#include "render/sprite_snowman.h"

#include "npc/snowman.h"
#include "render/paint.h"
#include "render/sprite_snowball.h"

#define SM_PUT(x, y, rgb) paint_put(s, ox + (x), oy + (y), (rgb), 255)

static void paint_coal(SDL_Surface *s, int ox, int oy, int x, int y)
{
    SM_PUT(x, y, 0x6b6488);                             /* the glint */
    SM_PUT(x + 1, y, 0x1b1724);
    SM_PUT(x, y + 1, 0x1b1724);
    SM_PUT(x + 1, y + 1, 0x0c0a11);
}

static int snowman_body_w(void)
{
    return snowman_body_diameter() + 2 * SNOWMAN_BODY_PAD_X;
}

static int snowman_head_w(void)
{
    return snowman_head_diameter() + 2 * SNOWMAN_HEAD_PAD;
}

/* The bottom ball at crouch level `arg`: wider and lower the more it crouches. */
static void paint_snowman_body(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d1 = snowman_body_diameter();
    const float rx = snowman_body_rx(arg);
    const float ry = snowman_body_ry(arg);
    const float cx = (float)snowman_body_w() / 2.0f;
    const float cy = (float)d1 - ry;                    /* its base is the row d1 */
    const float d2 = (float)snowman_head_diameter();
    const Ball head = { cx, cy - ry + 2.0f - d2 / 2.0f, d2 / 2.0f, d2 / 2.0f };

    paint_snowball(s, ox, oy, (Ball){ cx, cy, rx, ry }, head);

    /* Coal buttons down the belly, a little forward of the middle. */
    const int mid = snowman_body_w() / 2;
    for (int i = 0; i < 3; i++) {
        const int y = (int)(cy - ry + (9.0f + 4.0f * (float)i) * ry /
                                          ((float)d1 / 2.0f) + 0.5f);
        paint_coal(s, ox, oy, mid + 1 + (i == 1 ? 1 : 0), y);
    }
}

/* The head with face `arg` (a SnowmanFace). */
static void paint_snowman_head(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d2 = snowman_head_diameter();
    const int w = snowman_head_w();
    const int mid = w / 2;
    const int head_top = SNOWMAN_HEAD_PAD;
    const float r = (float)d2 / 2.0f;
    paint_snowball(s, ox, oy, (Ball){ (float)w / 2.0f, (float)head_top + r, r, r },
                   (Ball){ 0, 0, 0, 0 });

    const int face = mid + 1;                           /* looks a little forward */
    const int eye_y = head_top + SNOWMAN_EYE_ROW;
    const int nose_y = eye_y + 3;
    const bool evil = arg != 0;

    if (!evil) {
        paint_coal(s, ox, oy, face - 4, eye_y);
        paint_coal(s, ox, oy, face + 2, eye_y);
        for (int y = 0; y < 2; y++) {                   /* a rosy cheek, dithered */
            for (int x = 0; x < 3; x++) {
                if (bayer4(face - 6 + x, y) < 9) {
                    SM_PUT(face - 6 + x, eye_y + 3 + y, 0xf0a3b8);
                }
            }
        }
    } else {
        /* Hollow sockets for the glowing eyes, deep red-black, with a heavy
         * coal brow slanting down toward the nose over each. */
        static const signed char k_far[][2] = {
            { -4, 0 }, { -3, 0 }, { -3, 1 }, { -2, 1 } };
        static const signed char k_near[][2] = {
            { 3, 0 }, { 4, 0 }, { 2, 1 }, { 3, 1 } };
        for (int i = 0; i < 4; i++) {
            SM_PUT(mid + 1 + k_far[i][0], eye_y + k_far[i][1], 0x2a0a10);
            SM_PUT(mid + 1 + k_near[i][0], eye_y + k_near[i][1], 0x2a0a10);
        }
        static const signed char k_brow_far[][2] = {
            { -6, -2 }, { -5, -2 }, { -4, -2 }, { -3, -1 }, { -2, -1 }, { -1, 0 },
            { -5, -3 }, { -6, -1 } };
        for (int i = 0; i < 8; i++) {
            SM_PUT(mid + 1 + k_brow_far[i][0], eye_y + k_brow_far[i][1], 0x15111b);
            SM_PUT(mid + 1 - k_brow_far[i][0] + 1, eye_y + k_brow_far[i][1], 0x15111b);
        }
    }

    /* The carrot, point forward; evil faces wrinkle it with a ridge or two. */
    for (int x = face - 1; x <= face + 3; x++) {
        SM_PUT(x, nose_y, 0xff9e3a);
    }
    for (int x = face - 1; x <= face + 6; x++) {
        SM_PUT(x, nose_y + 1, x < face + 6 ? 0xf47c1c : 0xd35f12);
    }
    SM_PUT(face + 1, nose_y, 0xffb35c);
    SM_PUT(face + 4, nose_y + 1, 0xd8650f);
    SM_PUT(face + 7, nose_y + 1, 0xa8420b);

    if (arg == 0) {                                     /* a smile of little coals */
        static const signed char k_smile[][2] = {
            { -3, 0 }, { -2, 1 }, { 0, 1 }, { 2, 1 }, { 3, 0 } };
        for (int i = 0; i < 5; i++) {
            SM_PUT(face + k_smile[i][0], nose_y + 3 + k_smile[i][1], 0x1b1724);
        }
    } else if (arg == 1) {                              /* a jagged, toothy grin */
        for (int x = -4; x <= 3; x++) {
            SM_PUT(face + x, nose_y + 3 + ((x & 1) ? 1 : 0), 0x15111b);
        }
        SM_PUT(face - 3, nose_y + 4, 0xf4f8ff);         /* fangs */
        SM_PUT(face - 1, nose_y + 4, 0xf4f8ff);
        SM_PUT(face + 1, nose_y + 4, 0xf4f8ff);
        SM_PUT(face + 3, nose_y + 4, 0xf4f8ff);
    } else {                                            /* roaring */
        for (int y = 0; y < 3; y++) {
            for (int x = -3; x <= 3; x++) {
                const bool edge = y == 2 || x == -3 || x == 3;
                SM_PUT(face + x, nose_y + 3 + y, edge ? 0x15111b : 0x3a0610);
            }
        }
        for (int x = -2; x <= 2; x += 2) {              /* top fangs */
            SM_PUT(face + x, nose_y + 3, 0xf4f8ff);
        }
        SM_PUT(face, nose_y + 5, 0xc4283a);             /* a tongue */
        SM_PUT(face + 1, nose_y + 5, 0xc4283a);
    }
}

/* The top hat: a crown with shine, a band with a buckle, a brim; snow on top. */
static void paint_snowman_hat(SDL_Surface *s, int ox, int oy, int arg)
{
    (void)arg;
    const int hat = snowman_hat_height();
    const int mid = (snowman_head_diameter() + 2 * SNOWMAN_HEAD_PAD) / 2;
    const int crown_left = mid - 5;
    const int crown_right = mid + 4;
    const int crown_rows = hat - 2;                     /* the brim is two rows */
    for (int y = 0; y < crown_rows; y++) {
        for (int x = crown_left; x <= crown_right; x++) {
            uint32_t rgb = 0x26222f;
            if (x >= crown_right - 2) {
                rgb = 0x38334a;                         /* lit side */
            }
            if (x == crown_right - 3) {
                rgb = 0x5b5578;                         /* the shine */
            }
            if (x <= crown_left + 1) {
                rgb = 0x17141d;                         /* shaded side */
            }
            if (y >= crown_rows - 4 && y <= crown_rows - 3) {
                rgb = x >= crown_right - 3 ? 0xd1384e : 0xa42338;   /* the band */
                if (x <= crown_left + 1) {
                    rgb = 0x7a1a2a;
                }
            }
            if (y == 0 || x == crown_left || x == crown_right) {
                rgb = 0x0c0a10;
            }
            SM_PUT(x, y, rgb);
        }
    }
    for (int x = mid + 1; x <= mid + 3; x++) {          /* the gold buckle */
        SM_PUT(x, crown_rows - 4, 0xf6cf45);
        SM_PUT(x, crown_rows - 3, x == mid + 2 ? 0x2b2218 : 0xd0a12e);
    }
    SM_PUT(mid + 2, crown_rows - 4, 0xfff0a0);
    for (int x = crown_left + 1; x < crown_right; x++) {    /* snow on top */
        if (hash2(x, 0, 0x55u) % 3u != 0u) {
            SM_PUT(x, 0, x % 2 == 0 ? 0xffffff : 0xdbe8f8);
        }
    }
    SM_PUT(crown_left + 2, 1, 0xdbe8f8);
    SM_PUT(crown_right - 2, 1, 0xffffff);
    for (int x = mid - 8; x <= mid + 7; x++) {          /* the brim, curving down */
        const bool end = x == mid - 8 || x == mid + 7;
        SM_PUT(x, hat - 2, end ? 0x0c0a10 : (x >= mid + 3 ? 0x3d3752 : 0x221e2b));
        if (!end && x > mid - 7 && x < mid + 6) {
            SM_PUT(x, hat - 1, x > mid + 2 ? 0x15121c : 0x0c0a10);
        }
    }
    SM_PUT(mid - 7, hat - 1, 0x0c0a10);
    SM_PUT(mid + 6, hat - 1, 0x0c0a10);
    SM_PUT(mid - 6, hat - 2, 0xf0f6ff);                 /* a fleck of snow on the brim */
    SM_PUT(mid - 5, hat - 2, 0xc9d9f0);
    SM_PUT(mid + 5, hat - 2, 0xf0f6ff);
}

int snowman_ball_diameter(int size)
{
    return 3 + 2 * (size < 0 ? 0 : (size >= SNOWMAN_BALL_SIZES ? SNOWMAN_BALL_SIZES - 1 : size));
}

/* A packed snowball of size step `arg`, shaded like the rest. */
static void paint_snowman_ball(SDL_Surface *s, int ox, int oy, int arg)
{
    const int d = snowman_ball_diameter(arg);
    const float r = (float)d / 2.0f;
    if (d <= 3) {                                       /* a lump: too small to shade */
        SM_PUT(1, 0, 0xd2e1f6);
        SM_PUT(0, 1, 0xedf4ff);
        SM_PUT(1, 1, 0xffffff);
        SM_PUT(2, 1, 0xb0c6ea);
        SM_PUT(1, 2, 0x8aa2d4);
        return;
    }
    paint_snowball(s, ox, oy, (Ball){ r, r, r, r }, (Ball){ 0, 0, 0, 0 });
}

SpriteId sprite_snowman_body(int squash_level)
{
    squash_level = squash_level < 0 ? 0
        : (squash_level >= SNOWMAN_SQUASH_LEVELS ? SNOWMAN_SQUASH_LEVELS - 1
                                                 : squash_level);
    return (SpriteId)(SPRITE_SNOWMAN_BODY_0 + squash_level);
}

SpriteId sprite_snowman_head(int face)
{
    face = face < 0 ? 0 : (face > 2 ? 2 : face);
    return (SpriteId)(SPRITE_SNOWMAN_HEAD_FRIENDLY + face);
}

SpriteId sprite_snowman_ball(int size)
{
    size = size < 0 ? 0 : (size >= SNOWMAN_BALL_SIZES ? SNOWMAN_BALL_SIZES - 1 : size);
    return (SpriteId)(SPRITE_SNOWMAN_BALL_0 + size);
}

void snowman_sprites_define(SpriteDef *defs)
{
    for (int level = 0; level < SNOWMAN_SQUASH_LEVELS; level++) {
        sprite_define(defs, SPRITE_SNOWMAN_BODY_0 + level, snowman_body_w(),
                      snowman_body_diameter() + SNOWMAN_PAD_BELOW,
                      paint_snowman_body, level);
    }
    for (int face = 0; face < 3; face++) {
        sprite_define(defs, SPRITE_SNOWMAN_HEAD_FRIENDLY + face, snowman_head_w(),
                      snowman_head_w(), paint_snowman_head, face);
    }
    sprite_define(defs, SPRITE_SNOWMAN_HAT, snowman_head_w(), snowman_hat_height(),
                  paint_snowman_hat, 0);
    for (int size = 0; size < SNOWMAN_BALL_SIZES; size++) {
        sprite_define(defs, SPRITE_SNOWMAN_BALL_0 + size, snowman_ball_diameter(size),
                      snowman_ball_diameter(size), paint_snowman_ball, size);
    }
}
