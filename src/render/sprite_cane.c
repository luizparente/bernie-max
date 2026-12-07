/*
 * sprite_cane.[ch] - Candy canes: planted, carried, thrown and the sword's
 *   slash.
 */
#include "render/sprite_cane.h"

#include "render/paint.h"
#include "world/tree.h"

/* ---- Candy canes ---------------------------------------------------------- */
/*
 * Every cane sprite is painted from the same description: a path (a straight
 * shaft that ends in a crook) swept 4px wide, with red and white stripes that
 * run diagonally along it, a dark outline round it and a shaded side away from
 * the moon. The variants differ only in where the path starts, which way it
 * points and how big it is, so a cane looks the same planted, carried, swung
 * and flying. Every pixel is a whole square.
 */
typedef struct CaneShape {
    int w, h;               /* the sprite's size */
    float x, y;             /* where the path starts: the foot of the shaft */
    float degrees;          /* the direction it first heads, y down: -90 is up */
    float length;           /* of the straight shaft */
    float radius;           /* of the crook (0 for none) */
    int curl;               /* +1 turns the crook clockwise, -1 the other way */
    float half;             /* half the cane's width */
    float period;           /* length of one stripe */
    bool mound;             /* sunk in a little heap of snow */
} CaneShape;

enum { CANE_VARIANTS = 6, CANE_MAX_POINTS = 160, CANE_MAX_W = SLASH_SIZE, CANE_MAX_H = SLASH_SIZE };

static const CaneShape k_cane_shapes[CANE_VARIANTS] = {
    { 28, 28, 14.0f, 25.0f, -90.0f, 18.0f, 3.5f, +1, 2.0f, 4.0f, true },   /* stand */
    { 22, 22, 3.0f, 20.0f, -52.0f, 13.0f, 3.5f, -1, 2.0f, 4.0f, false },   /* carry */
    { 22, 22, 19.0f, 20.0f, -118.0f, 14.0f, 3.5f, -1, 2.0f, 4.0f, false }, /* back */
    { 22, 12, 1.0f, 8.0f, 0.0f, 13.0f, 3.0f, -1, 2.0f, 4.0f, false },      /* swing */
    { 24, 24, 15.0f, 20.0f, -90.0f, 13.0f, 3.5f, +1, 2.0f, 4.0f, false },  /* spin */
    { 8, 24, 4.0f, 24.0f, -90.0f, 24.0f, 0.0f, +1, 2.0f, 4.0f, false },    /* bits */
};

/* The path as points half a pixel apart, with how far along each one is. */
static int cane_path(const CaneShape *shape, Vec2 *points, float *along)
{
    const float rad = shape->degrees * (3.14159265f / 180.0f);
    const float step = 0.5f;
    int n = 0;

    for (float d = 0.0f; d <= shape->length && n < CANE_MAX_POINTS; d += step) {
        points[n] = (Vec2){ shape->x + cosf(rad) * d, shape->y + sinf(rad) * d };
        along[n++] = d;
    }
    if (shape->radius > 0.0f) {
        const float curl = (float)shape->curl;
        const Vec2 end = { shape->x + cosf(rad) * shape->length,
                           shape->y + sinf(rad) * shape->length };
        const Vec2 centre = { end.x - curl * shape->radius * -sinf(rad),
                              end.y - curl * shape->radius * cosf(rad) };
        const float start = rad - curl * (3.14159265f / 2.0f);
        const float sweep = 4.0f;               /* a little over 230 degrees */
        for (float t = step / shape->radius; t <= sweep && n < CANE_MAX_POINTS;
             t += step / shape->radius) {
            const float a = start + curl * t;
            points[n] = (Vec2){ centre.x + cosf(a) * shape->radius,
                                centre.y + sinf(a) * shape->radius };
            along[n++] = shape->length + t * shape->radius;
        }
    }
    return n;
}

/* The heap of snow a planted cane stands in, over the foot of the shaft. */
static void cane_mound(char grid[CANE_MAX_H][CANE_MAX_W], const CaneShape *shape)
{
    const int cx = (int)shape->x;
    const int cy = (int)shape->y;
    static const int k_half_width[4] = { 3, 5, 6, 4 };      /* rows cy-1 .. cy+2 */
    for (int i = 0; i < 4; i++) {
        const int y = cy - 1 + i;                   /* the one mound shape has room for all four rows */
        for (int dx = -k_half_width[i]; dx < k_half_width[i]; dx++) {
            const int x = cx + dx;
            if (x >= 0 && x < shape->w) {
                grid[y][x] = (i == 3 || dx < -k_half_width[i] + 2) ? 'c' : 'w';
            }
        }
    }
}

/*
 * Arguments below CANE_VARIANTS are the shapes above. The planted cane comes
 * in CANE_TILT_VARIANTS leans, numbered from CANE_VARIANTS: the same cane with
 * its shaft turned about the foot, painted that way (not a turned picture), so
 * the stripes and edges stay clean.
 */
static CaneShape cane_shape(int arg)
{
    if (arg < CANE_VARIANTS) {
        return k_cane_shapes[arg];
    }
    const int first_slash = CANE_VARIANTS + CANE_TILT_VARIANTS;
    if (arg >= first_slash) {
        /* The blade of a swung sword: the swing's cane, turned about the hand. */
        CaneShape shape = k_cane_shapes[3];
        shape.w = shape.h = SLASH_SIZE;
        shape.x = shape.y = (float)(SLASH_SIZE / 2);
        shape.degrees = (float)(SLASH_FIRST_DEGREES +
                                (arg - first_slash) * SLASH_STEP_DEGREES);
        return shape;
    }
    CaneShape shape = k_cane_shapes[0];
    shape.degrees += (float)(arg - CANE_VARIANTS - CANE_TILT_VARIANTS / 2) *
                     (float)CANE_TILT_STEP_DEGREES;
    return shape;
}

SpriteId sprite_cane_stand(float tilt, bool flipped)
{
    const float lean = flipped ? -tilt : tilt;
    int step = (int)floorf(lean / (float)CANE_TILT_STEP_DEGREES + 0.5f);
    const int limit = CANE_TILT_VARIANTS / 2;
    step = step < -limit ? -limit : (step > limit ? limit : step);
    return (SpriteId)(SPRITE_CANE_STAND_0 + limit + step);
}

SpriteId sprite_cane_slash(float degrees)
{
    int step = (int)floorf((degrees - (float)SLASH_FIRST_DEGREES) /
                           (float)SLASH_STEP_DEGREES + 0.5f);
    step = step < 0 ? 0 : (step >= SLASH_VARIANTS ? SLASH_VARIANTS - 1 : step);
    return (SpriteId)(SPRITE_CANE_SLASH_0 + step);
}

static void paint_cane(SDL_Surface *s, int x, int y, int arg)
{
    const CaneShape shape_value = cane_shape(arg);
    const CaneShape *shape = &shape_value;
    Vec2 points[CANE_MAX_POINTS];
    float along[CANE_MAX_POINTS];
    const int n = cane_path(shape, points, along);
    char grid[CANE_MAX_H][CANE_MAX_W];
    memset(grid, '.', sizeof grid);

    for (int py = 0; py < shape->h; py++) {
        for (int px = 0; px < shape->w; px++) {
            const float cx = (float)px + 0.5f;
            const float cy = (float)py + 0.5f;
            float best = 1e9f;
            int at = 0;
            for (int i = 0; i < n; i++) {
                const float dx = cx - points[i].x;
                const float dy = cy - points[i].y;
                if (dx * dx + dy * dy < best) {
                    best = dx * dx + dy * dy;
                    at = i;
                }
            }
            const float distance = sqrtf(best);
            if (distance > shape->half + 1.0f) {
                continue;
            }
            if (distance > shape->half) {
                grid[py][px] = 'K';
                continue;
            }

            /* Which side of the path: the right-hand side faces the moon. */
            const Vec2 a = points[at > 0 ? at - 1 : 0];
            const Vec2 b = points[at < n - 1 ? at + 1 : n - 1];
            float dirx = b.x - a.x;
            float diry = b.y - a.y;
            const float len = sqrtf(dirx * dirx + diry * diry);
            dirx = len > 0.0f ? dirx / len : 0.0f;
            diry = len > 0.0f ? diry / len : 0.0f;
            const float side = dirx * (cy - points[at].y) -
                               diry * (cx - points[at].x);

            /* Stripes slant: the phase shifts across the width. */
            const int band = (int)floorf((along[at] + side * 0.9f) /
                                         shape->period);
            const bool red = (((band % 2) + 2) % 2) == 1;
            const bool dark = side < -0.5f * shape->half;
            grid[py][px] = red ? (dark ? 'r' : 'R') : (dark ? 'c' : 'W');
        }
    }
    if (shape->mound) {
        cane_mound(grid, shape);
    }

    for (int py = 0; py < shape->h; py++) {
        for (int px = 0; px < shape->w; px++) {
            uint32_t rgb;
            if (grid[py][px] != '.' && palette_lookup(grid[py][px], &rgb)) {
                paint_put(s, x + px, y + py, rgb, 255);
            }
        }
    }
}

void cane_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CANE_TILT_VARIANTS; i++) {
        sprite_define(defs, SPRITE_CANE_STAND_0 + i, k_cane_shapes[0].w,
                      k_cane_shapes[0].h, paint_cane, CANE_VARIANTS + i);
    }
    for (int i = 0; i < SLASH_VARIANTS; i++) {
        sprite_define(defs, SPRITE_CANE_SLASH_0 + i, SLASH_SIZE, SLASH_SIZE,
                      paint_cane, CANE_VARIANTS + CANE_TILT_VARIANTS + i);
    }
    for (int i = 1; i < CANE_VARIANTS; i++) {
        sprite_define(defs, SPRITE_CANE_CARRY + i - 1, k_cane_shapes[i].w,
                      k_cane_shapes[i].h, paint_cane, i);
    }
}
