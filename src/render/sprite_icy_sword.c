/*
 * sprite_icy_sword.[ch] - The Icy Sword's sprites (see sprite_icy_sword.h).
 */
#include "render/sprite_icy_sword.h"

#include <math.h>

#include "render/paint.h"
#include "render/sprites.h"

#define OUTLINE    0x14336b
#define BLADE_RIM  0xf2fcff
#define BLADE_LIT  0xb8f0ff
#define BLADE_MID  0x74c8f0
#define BLADE_DEEP 0x3a86c8
#define FULLER     0xe2f9ff
#define GUARD_LIT  0xd8e9ff
#define GUARD_MID  0x93a9d8
#define GUARD_DARK 0x5a6eb0
#define HILT_A     0x2c4a96
#define HILT_B     0x4a6cc4
#define GEM        0x7ff4ff
#define GEM_HOT    0xffffff
#define HALO       0xa6e6ff

typedef struct SwordShape {
    int w, h;
    float x, y;             /* the grip: where the hilt begins */
    float degrees;          /* the way the blade points, y down: -90 is up */
    float blade;            /* the blade's length */
} SwordShape;

enum { SWORD_VARIANTS = 4 };

/* Same slots and grips as the cane's carry, back and swing sprites, and the same bounding sizes. */
static const SwordShape k_shapes[SWORD_VARIANTS] = {
    { 28, 28, 0.0f, 0.0f, 0.0f, 17.0f },        /* stand: placed by the tilt, below */
    { 22, 22, 3.0f, 20.0f, -52.0f, 13.0f },     /* carry */
    { 22, 22, 19.0f, 20.0f, -118.0f, 13.0f },   /* back */
    { 22, 12, 1.0f, 8.0f, 0.0f, 13.5f },        /* swing */
};

#define HILT_END      4.6f
#define GUARD_END     6.2f
#define POMMEL_START (-1.6f)

static SwordShape sword_shape(int arg)
{
    if (arg < SWORD_VARIANTS) {
        return k_shapes[arg];
    }
    if (arg >= SWORD_VARIANTS + CANE_TILT_VARIANTS) {
        SwordShape shape = k_shapes[3];
        shape.w = shape.h = SLASH_SIZE;
        shape.x = shape.y = (float)(SLASH_SIZE / 2);
        shape.blade = 15.0f;
        shape.degrees = (float)(SLASH_FIRST_DEGREES + (arg - SWORD_VARIANTS - CANE_TILT_VARIANTS) * SLASH_STEP_DEGREES);
        return shape;
    }
    /* Planted point down in the snow, leaning `tilt` about its foot (14, 25), the same foot as the cane's. */
    SwordShape shape = k_shapes[0];
    const float lean = (float)(arg - SWORD_VARIANTS - CANE_TILT_VARIANTS / 2) * (float)CANE_TILT_STEP_DEGREES;
    const float up = (-90.0f + lean) * (3.14159265f / 180.0f);
    const float total = shape.blade + GUARD_END;                   /* from the grip to the tip */
    shape.degrees = -90.0f + lean + 180.0f;                        /* the blade points down into the snow */
    shape.x = 14.0f + cosf(up) * (total - 1.5f);
    shape.y = 25.0f + sinf(up) * (total - 1.5f);
    return shape;
}

static float rect_out(float s, float v, float s0, float s1, float half)
{
    const float ds = fmaxf(fmaxf(s0 - s, s - s1), 0.0f);
    const float dv = fmaxf(fabsf(v) - half, 0.0f);
    return hypotf(ds, dv) + ((ds == 0.0f && dv == 0.0f) ? -0.01f : 0.0f);
}

static float blade_half(const SwordShape *shape, float s)
{
    const float taper_from = GUARD_END + shape->blade - 5.0f;
    const float k = s > taper_from ? (s - taper_from) / 5.0f : 0.0f;
    return 2.4f * (1.0f - powf(k < 1.0f ? k : 1.0f, 1.5f)) + 0.15f;
}

static float blade_out(const SwordShape *shape, float s, float v)
{
    const float tip = GUARD_END + shape->blade;
    const float lateral = fabsf(v) - blade_half(shape, fminf(fmaxf(s, GUARD_END), tip));
    const float along = fmaxf(GUARD_END - s, s - tip);
    return fmaxf(lateral, along) > 0.0f ? hypotf(fmaxf(lateral, 0.0f), fmaxf(along, 0.0f)) : -0.01f;
}

/* The colour at (s, v) in the sword's own frame (s along it from the grip, v across, up negative), -1 for none. */
static int sword_colour(const SwordShape *shape, float s, float v, int px, int py, uint32_t *rgb)
{
    const float tip = GUARD_END + shape->blade;
    const float guard_half = 3.9f - (s < GUARD_END - 0.9f ? 0.0f : 0.0f);
    const float guard = rect_out(s, v, HILT_END, GUARD_END, guard_half);
    const float hilt = rect_out(s, v, 0.4f, HILT_END, 1.2f);
    const float pommel = rect_out(s, v, POMMEL_START, 0.4f, 1.7f);
    const float blade = blade_out(shape, s, v);
    const float near = fminf(fminf(guard, hilt), fminf(pommel, blade));

    if (near > 0.0f) {
        if (near > 1.0f) {
            /* The glow: a pale halo, dithered, thinning with the distance from the blade. */
            const float halo = fminf(blade, guard) + 0.0f;
            if (halo <= 3.2f && bayer4(px, py) < (int)(9.0f - 3.0f * halo)) {
                *rgb = HALO;
                return 1;
            }
            return -1;
        }
        *rgb = OUTLINE;
        return 255;
    }
    if (guard <= 0.0f) {
        const bool end = fabsf(v) > 2.6f;
        *rgb = end ? GUARD_DARK : (v < -0.6f ? GUARD_LIT : GUARD_MID);
        return 255;
    }
    if (pommel <= 0.0f) {
        *rgb = (s < -0.4f && fabsf(v) < 0.8f) ? GEM_HOT : GEM;
        return 255;
    }
    if (hilt <= 0.0f) {
        *rgb = (((int)floorf(s * 1.2f)) & 1) ? HILT_B : HILT_A;
        return 255;
    }
    /* The blade: a lit fuller down the middle, a bright rim on the lit side, a deeper edge on the other, a few glints. */
    const float half = blade_half(shape, s);
    const float edge = half - fabsf(v);
    uint32_t c = BLADE_MID;
    if (fabsf(v) < 0.45f && s < tip - 3.0f) {
        c = FULLER;
    } else if (v < 0.0f) {
        c = edge < 0.9f ? BLADE_RIM : BLADE_LIT;
    } else {
        c = edge < 0.9f ? BLADE_MID : BLADE_DEEP;
    }
    if (s > tip - 2.2f) {
        c = BLADE_RIM;
    }
    const uint32_t h = hash2(px, py, 0x1c35u);
    if (s > GUARD_END + 2.0f && s < tip - 2.0f && h % 17u == 0) {
        c = GEM_HOT;
    }
    *rgb = c;
    return 255;
}

static void paint_sword(SDL_Surface *surface, int x, int y, int arg)
{
    const SwordShape shape = sword_shape(arg);
    const float rad = shape.degrees * (3.14159265f / 180.0f);
    const float ax = cosf(rad);
    const float ay = sinf(rad);
    for (int py = 0; py < shape.h; py++) {
        for (int px = 0; px < shape.w; px++) {
            const float dx = (float)px + 0.5f - shape.x;
            const float dy = (float)py + 0.5f - shape.y;
            const float s = dx * ax + dy * ay;
            const float v = dx * ay - dy * ax;        /* the side facing the sun is negative */
            uint32_t rgb;
            const int alpha = sword_colour(&shape, s, v, x + px, y + py, &rgb);
            if (alpha > 1) {
                paint_put(surface, x + px, y + py, rgb, 255);
            } else if (alpha == 1) {
                paint_put(surface, x + px, y + py, rgb, 110);
            }
        }
    }
}

void icy_sword_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CANE_TILT_VARIANTS; i++) {
        sprite_define(defs, SPRITE_ICY_STAND_0 + i, k_shapes[0].w, k_shapes[0].h, paint_sword, SWORD_VARIANTS + i);
    }
    for (int i = 0; i < SLASH_VARIANTS; i++) {
        sprite_define(defs, SPRITE_ICY_SLASH_0 + i, SLASH_SIZE, SLASH_SIZE, paint_sword, SWORD_VARIANTS + CANE_TILT_VARIANTS + i);
    }
    for (int i = 1; i < SWORD_VARIANTS; i++) {
        sprite_define(defs, SPRITE_ICY_CARRY + i - 1, k_shapes[i].w, k_shapes[i].h, paint_sword, i);
    }
}

SpriteId sprite_icy_stand(float tilt, bool flipped)
{
    return (SpriteId)(SPRITE_ICY_STAND_0 + (sprite_cane_stand(tilt, flipped) - SPRITE_CANE_STAND_0));
}

SpriteId sprite_icy_slash(float degrees)
{
    return (SpriteId)(SPRITE_ICY_SLASH_0 + (sprite_cane_slash(degrees) - SPRITE_CANE_SLASH_0));
}
