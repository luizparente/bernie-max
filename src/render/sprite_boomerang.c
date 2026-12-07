/*
 * sprite_boomerang.[ch] - The golden boomerang: spinning and standing.
 */
#include "render/sprite_boomerang.h"

#include "render/paint.h"
#include "world/tree.h"

/*
 * ---- The golden boomerang ------------------------------------------------------
 * Painted by sampling a shape, so every angle is a clean whole-pixel picture
 * (not a turned one): two tapering arms meeting at an elbow, opening 105
 * degrees, in four golds lit from the upper right, with a dark outline that the
 * moonlit finish (polish_sprite) then tints.
 */
#define BOOM_OPENING_DEGREES 105.0f     /* between the arms */

#define BOOM_ARM_LENGTH 7.5f

#define BOOM_HALF_WIDTH_ELBOW 1.8f

#define BOOM_HALF_WIDTH_TIP 1.25f

#define BOOM_RAD 0.017453293f

enum { BOOM_NONE, BOOM_OUTLINE, BOOM_LIGHT, BOOM_MID, BOOM_SHADE, BOOM_DEEP };

typedef struct BoomShape {
    Vec2 elbow;
    float dir[2];       /* each arm's direction, degrees clockwise from +x */
    float length[2];
} BoomShape;

/* What a point is: BOOM_NONE (empty), the outline, or one of the golds. */
static int boom_tone(const BoomShape *shape, float px, float py)
{
    static const float k_light_x = 0.55f;       /* toward the moon: up and right */
    static const float k_light_y = -0.83f;
    float best = 1e9f;
    float lateral = 0.0f;

    for (int i = 0; i < 2; i++) {
        const float dx = cosf(shape->dir[i] * BOOM_RAD);
        const float dy = sinf(shape->dir[i] * BOOM_RAD);
        const float rx = px - shape->elbow.x;
        const float ry = py - shape->elbow.y;
        float along = rx * dx + ry * dy;
        along = along < 0.0f ? 0.0f : (along > shape->length[i] ? shape->length[i] : along);
        const float qx = shape->elbow.x + dx * along;
        const float qy = shape->elbow.y + dy * along;
        const float ox = px - qx;
        const float oy = py - qy;
        const float t = along / shape->length[i];
        const float half = BOOM_HALF_WIDTH_ELBOW +
                           (BOOM_HALF_WIDTH_TIP - BOOM_HALF_WIDTH_ELBOW) * t;
        const float d = sqrtf(ox * ox + oy * oy) - half;
        if (d < best) {
            best = d;
            lateral = (ox * k_light_x + oy * k_light_y) / half;
        }
    }
    if (best > 0.95f) {
        return BOOM_NONE;
    }
    if (best > 0.0f) {
        return BOOM_OUTLINE;
    }
    if (lateral > 0.35f) {
        return BOOM_LIGHT;
    }
    if (lateral < -0.8f) {
        return BOOM_DEEP;
    }
    return lateral < -0.3f ? BOOM_SHADE : BOOM_MID;
}

static void boom_put(SDL_Surface *s, int x, int y, int tone)
{
    static const uint32_t k_gold[6] = { 0, 0x1b1018, 0xfff0a0, 0xffd23f, 0xc8922a,
                                        0x8f5f1a };
    if (tone != BOOM_NONE) {
        paint_put(s, x, y, k_gold[tone], 255);
    }
}

/* Argument: the spin step (0 .. BOOMERANG_SPIN_FRAMES - 1), or, from there on,
 * a planted one leaning by (arg - BOOMERANG_SPIN_FRAMES) steps. */
static void paint_boomerang(SDL_Surface *s, int x, int y, int arg)
{
    if (arg < BOOMERANG_SPIN_FRAMES) {
        /* Open to the right, then turned about its middle. */
        const float angle = (float)arg * 360.0f / (float)BOOMERANG_SPIN_FRAMES;
        const float half_open = BOOM_OPENING_DEGREES / 2.0f;
        BoomShape shape = { { 0.0f, 0.0f },
                            { angle - half_open, angle + half_open },
                            { BOOM_ARM_LENGTH, BOOM_ARM_LENGTH } };
        /* The middle of the two arms is what stays still. */
        const float centre = BOOM_ARM_LENGTH / 2.0f * cosf(half_open * BOOM_RAD);
        shape.elbow = (Vec2){ -centre * cosf(angle * BOOM_RAD),
                              -centre * sinf(angle * BOOM_RAD) };
        const float mid = (float)BOOMERANG_SPIN_SIZE / 2.0f;
        for (int py = 0; py < BOOMERANG_SPIN_SIZE; py++) {
            for (int px = 0; px < BOOMERANG_SPIN_SIZE; px++) {
                boom_put(s, x + px, y + py,
                         boom_tone(&shape, (float)px + 0.5f - mid,
                                   (float)py + 0.5f - mid));
            }
        }
        return;
    }

    /* Stuck in the snow: one arm buried upright, the other held out to the
     * right and a little up, the whole turned about the foot. */
    const float lean = (float)(arg - BOOMERANG_SPIN_FRAMES - BOOMERANG_TILT_VARIANTS / 2) *
                       (float)BOOMERANG_TILT_STEP_DEGREES;
    const float upright = 11.0f;
    const float foot_x = (float)BOOMERANG_STAND_BASE_X + 0.5f;
    const float foot_y = (float)BOOMERANG_STAND_BASE_Y;
    const float c = cosf(lean * BOOM_RAD);
    const float sn = sinf(lean * BOOM_RAD);
    /* The elbow, `upright` above the foot, turned about it. */
    BoomShape shape = { { foot_x + upright * sn, foot_y - upright * c },
                        { 90.0f + lean, -15.0f + lean },
                        { upright, BOOM_ARM_LENGTH + 1.0f } };
    char grid[BOOMERANG_STAND_H][BOOMERANG_STAND_W];
    memset(grid, 0, sizeof grid);
    for (int py = 0; py < BOOMERANG_STAND_H; py++) {
        for (int px = 0; px < BOOMERANG_STAND_W; px++) {
            grid[py][px] = (char)boom_tone(&shape, (float)px + 0.5f,
                                           (float)py + 0.5f);
        }
    }
    for (int py = 0; py < BOOMERANG_STAND_H; py++) {
        for (int px = 0; px < BOOMERANG_STAND_W; px++) {
            boom_put(s, x + px, y + py, grid[py][px]);
        }
    }
    /* The heap of snow it stands in, over the foot. */
    static const int k_half_width[4] = { 3, 5, 6, 4 };
    const int base_y = BOOMERANG_STAND_BASE_Y;
    for (int i = 0; i < 4; i++) {
        for (int dx = -k_half_width[i]; dx < k_half_width[i]; dx++) {
            const int px = BOOMERANG_STAND_BASE_X + dx;
            const int py = base_y - 1 + i;
            if (px >= 0 && px < BOOMERANG_STAND_W && py < BOOMERANG_STAND_H) {
                paint_put(s, x + px, y + py,
                          (i == 3 || dx < -k_half_width[i] + 2) ? 0xb4cdee : 0xf1f6ff,
                          255);
            }
        }
    }
}

SpriteId sprite_boomerang_spin(float degrees)
{
    int step = (int)floorf(degrees * (float)BOOMERANG_SPIN_FRAMES / 360.0f + 0.5f);
    step = ((step % BOOMERANG_SPIN_FRAMES) + BOOMERANG_SPIN_FRAMES) %
           BOOMERANG_SPIN_FRAMES;
    return (SpriteId)(SPRITE_BOOMERANG_SPIN_0 + step);
}

SpriteId sprite_boomerang_stand(float tilt, bool flipped)
{
    const float lean = flipped ? -tilt : tilt;
    int step = (int)floorf(lean / (float)BOOMERANG_TILT_STEP_DEGREES + 0.5f);
    const int limit = BOOMERANG_TILT_VARIANTS / 2;
    step = step < -limit ? -limit : (step > limit ? limit : step);
    return (SpriteId)(SPRITE_BOOMERANG_STAND_0 + limit + step);
}

void boomerang_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < BOOMERANG_SPIN_FRAMES; i++) {
        sprite_define(defs, SPRITE_BOOMERANG_SPIN_0 + i, BOOMERANG_SPIN_SIZE,
                      BOOMERANG_SPIN_SIZE, paint_boomerang, i);
    }
    for (int i = 0; i < BOOMERANG_TILT_VARIANTS; i++) {
        sprite_define(defs, SPRITE_BOOMERANG_STAND_0 + i, BOOMERANG_STAND_W,
                      BOOMERANG_STAND_H, paint_boomerang,
                      BOOMERANG_SPIN_FRAMES + i);
    }
}
