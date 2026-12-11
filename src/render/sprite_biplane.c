/*
 * sprite_biplane.[ch] - The red biplane, painted from shapes (see sprite_biplane.h).
 */
#include "render/sprite_biplane.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"
#include "render/sprites.h"
#include "world/plane.h"

#define OUTLINE      0x1b1018
#define RED_LIT      0xff6a54
#define RED          0xe0352b
#define RED_SHADE    0xb02424
#define RED_DEEP     0x7e1a24
#define GOLD_LIT     0xffd75e
#define GOLD         0xf6a02a
#define GOLD_SHADE   0xc86a1c
#define GOLD_DEEP    0x8f4a18
#define CREAM        0xfff2d2
#define STEEL        0xcdd5e2
#define STEEL_SHADE  0x8793a8
#define IRON         0x3a3340
#define IRON_LIT     0x7d7488
#define TYRE         0x211e28
#define TYRE_LIT     0x4a4656
#define HUB          0xb4bccb
#define LEATHER      0x7a4a30
#define LEATHER_LIT  0xa8693f
#define GLASS        0x9fd8f2
#define GLASS_LIT    0xeafaff
#define NO_COLOUR    (-1)

/* The level picture's own pixels: a box of DESIGN_W x DESIGN_H whose middle is MID_X, MID_Y. */
#define MID_X 50.0f
#define MID_Y 36.0f

/* Parts of the airframe that are drawn as one piece with each other: no outline between them, only round the whole. */
enum { G_BODY, G_WING, G_STRUT, G_COWL, G_WHEEL, G_TAIL, G_GLASS, G_RIM, G_SPINNER, G_GEAR };

typedef struct Pt {
    float x, y;
} Pt;

static float seg(Pt p, Pt a, Pt b, float *t_out)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len2 = dx * dx + dy * dy;
    const float t = len2 > 0.0f ? clampf(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
    if (t_out != NULL) {
        *t_out = t;
    }
    return hypotf(p.x - (a.x + dx * t), p.y - (a.y + dy * t));
}

/* A tapering capsule a (radius r0) to b (radius r1): how far outside p is (<= 0 inside), where along, and the side (-1 its top edge .. +1 its lower edge). */
static float capsule(Pt p, Pt a, Pt b, float r0, float r1, float *t_out, float *side)
{
    float t;
    const float d = seg(p, a, b, &t);
    const float r = r0 + (r1 - r0) * t;
    if (t_out != NULL) {
        *t_out = t;
    }
    if (side != NULL) {
        const Pt on = { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
        *side = clampf((p.y - on.y) / r, -1.0f, 1.0f);
    }
    return d - r;
}

static float disc(Pt p, float cx, float cy, float r)
{
    return hypotf(p.x - cx, p.y - cy) - r;
}

static float ellipse(Pt p, float cx, float cy, float rx, float ry)
{
    const float dx = (p.x - cx) / rx;
    const float dy = (p.y - cy) / ry;
    return (sqrtf(dx * dx + dy * dy) - 1.0f) * fminf(rx, ry);
}

/* How far outside the rounded rectangle (x0, y0)-(x1, y1) with corner radius `rad` p is (<= 0 inside). */
static float rounded_box(Pt p, float x0, float y0, float x1, float y1, float rad)
{
    const float qx = fabsf(p.x - (x0 + x1) * 0.5f) - ((x1 - x0) * 0.5f - rad);
    const float qy = fabsf(p.y - (y0 + y1) * 0.5f) - ((y1 - y0) * 0.5f - rad);
    return hypotf(fmaxf(qx, 0.0f), fmaxf(qy, 0.0f)) + fminf(fmaxf(qx, qy), 0.0f) - rad;
}

/* A wing's plank: lit along its top, shaded along its underside, a paler band at each end. */
static uint32_t gold_at(float side, float t)
{
    if ((t > 0.05f && t < 0.11f) || (t > 0.89f && t < 0.95f)) {
        return side > 0.2f ? GOLD : GOLD_LIT;
    }
    return side < -0.45f ? GOLD_LIT : (side < 0.3f ? GOLD : (side < 0.7f ? GOLD_SHADE : GOLD_DEEP));
}

/* A wing plank at p: the gold of gold_at with a darker rib every 8 px, a line where the aileron is hinged, and red caps on both tips. */
static uint32_t wing_at(Pt p, float x0, float x1, float side, float aileron_x)
{
    const float t = clampf((p.x - x0) / (x1 - x0), 0.0f, 1.0f);
    if (p.x < x0 + 5.0f || p.x > x1 - 5.0f) {                                        /* the red tip caps */
        return side < -0.35f ? RED_LIT : (side < 0.45f ? RED : RED_SHADE);
    }
    const uint32_t gold = gold_at(side, t);
    const bool rib = fmodf(p.x - x0 + 3.0f, 8.0f) < 1.0f;
    const bool hinge = p.x > aileron_x && p.x < aileron_x + 1.0f;
    if (rib || hinge) {
        return gold == GOLD_LIT ? GOLD : (gold == GOLD ? GOLD_SHADE : GOLD_DEEP);
    }
    return gold;
}

/*
 * The colour of the level picture at p (x to the right, y down; the plane faces right), or NO_COLOUR. Parts are tried front to back and the
 * first that has p inside gives the colour, its `depth` (0 the front) and its `group`.
 */
static int colour_at(Pt p, int *depth, int *group)
{
    int order = 0;
    int colour = NO_COLOUR;
#define TRY(grp, distance, rgb)                                  \
    do {                                                         \
        const int here_ = order++;                               \
        if (colour == NO_COLOUR && (distance) <= 0.0f) {         \
            colour = (int)(rgb);                                 \
            *depth = here_;                                      \
            *group = (grp);                                      \
        }                                                        \
    } while (0)
    float t;
    float side;
    float d;

    /* The glass in front of the cockpit and the leather rim round it: in front of him, behind nothing. */
    TRY(G_GLASS, seg(p, (Pt){ 64.0f, 26.5f }, (Pt){ 66.8f, 19.8f }, NULL) - 1.4f, (p.y < 23.0f && p.x < 65.6f) ? GLASS_LIT : GLASS);
    TRY(G_RIM, seg(p, (Pt){ 45.5f, 26.3f }, (Pt){ 62.5f, 26.3f }, NULL) - 1.7f, p.y < 25.4f ? LEATHER_LIT : LEATHER);
    /* The spinner. */
    d = ellipse(p, 90.0f, 37.0f, 4.4f, 5.6f);
    TRY(G_SPINNER, d, hypotf(p.x - 89.0f, p.y - 34.2f) < 1.5f ? CREAM : (p.x > 91.0f ? RED_DEEP : (p.y < 35.5f ? RED_LIT : RED)));
    /* The wheel: a fat tyre with a bright hub, in front of its legs. */
    d = disc(p, 54.0f, 56.0f, 5.5f);
    TRY(G_WHEEL, d, disc(p, 54.0f, 56.0f, 2.0f) <= 0.0f ? (p.y < 55.5f ? GLASS_LIT : HUB)
                                                           : (disc(p, 54.0f, 56.0f, 3.5f) <= 0.0f ? STEEL_SHADE : (p.y < 53.5f && p.x < 55.0f ? TYRE_LIT : TYRE)));
    /* The undercarriage: a leg from the cowling to the axle and a long brace back to the belly, in the body's red. */
    TRY(G_GEAR, seg(p, (Pt){ 60.0f, 47.0f }, (Pt){ 54.0f, 55.0f }, NULL) - 1.2f, p.x < 57.5f ? RED : RED_SHADE);
    TRY(G_GEAR, seg(p, (Pt){ 54.0f, 56.0f }, (Pt){ 33.0f, 44.5f }, NULL) - 0.9f, RED_SHADE);

    /* The lower wing, in front of the body, and the struts between the wings, slanting back at the bottom. */
    d = rounded_box(p, 28.0f, 44.0f, 82.0f, 49.6f, 2.6f);
    side = clampf((p.y - 46.8f) / 2.8f, -1.0f, 1.0f);
    TRY(G_WING, d, wing_at(p, 28.0f, 82.0f, side, 64.0f));
    TRY(G_STRUT, seg(p, (Pt){ 71.0f, 10.0f }, (Pt){ 67.5f, 44.5f }, NULL) - 1.15f, p.x < 69.0f ? RED : RED_SHADE);
    TRY(G_STRUT, seg(p, (Pt){ 44.0f, 10.0f }, (Pt){ 40.5f, 44.5f }, NULL) - 1.15f, p.x < 42.2f ? RED : RED_SHADE);
    /* The upper wing, a little forward of the lower, over the cockpit. */
    d = rounded_box(p, 24.0f, 3.6f, 90.0f, 10.2f, 2.9f);
    side = clampf((p.y - 6.9f) / 3.3f, -1.0f, 1.0f);
    TRY(G_WING, d, wing_at(p, 24.0f, 90.0f, side, 74.0f));

    /* The cowling: a round gold drum with a red band at its back and two cream studs. */
    d = rounded_box(p, 69.0f, 25.0f, 87.0f, 49.0f, 6.0f);
    side = clampf((p.y - 37.0f) / 12.0f, -1.0f, 1.0f);
    TRY(G_COWL, d, (p.x < 73.5f) ? (side < -0.4f ? RED_LIT : (side < 0.45f ? RED : RED_SHADE))
                                 : (disc(p, 79.5f, 31.0f, 0.95f) <= 0.0f || disc(p, 79.5f, 43.0f, 0.95f) <= 0.0f) ? CREAM
                                 : (p.x > 76.0f && p.x < 83.0f && (fabsf(p.y - 35.0f) < 0.5f || fabsf(p.y - 37.4f) < 0.5f || fabsf(p.y - 39.8f) < 0.5f)) ? GOLD_DEEP
                                 : gold_at(side, 0.5f));

    /* The tail: a tall fin with a striped rudder, in front of the body; and the tail-plane across it. */
    TRY(G_WING, rounded_box(p, 2.0f, 33.6f, 28.0f, 37.4f, 1.7f), wing_at(p, 2.0f, 28.0f, clampf((p.y - 35.5f) / 1.9f, -1.0f, 1.0f), 17.0f));
    d = capsule(p, (Pt){ 16.0f, 32.0f }, (Pt){ 6.0f, 9.0f }, 3.6f, 1.9f, &t, &side);
    TRY(G_TAIL, d, (p.x < 12.5f - 0.35f * (p.y - 9.0f) * 0.0f && t > 0.28f) ? ((((int)floorf((p.y - 9.0f) / 3.0f)) & 1) ? GOLD : RED_SHADE)
                                                                             : (side > 0.35f ? RED_SHADE : (side < -0.3f ? RED_LIT : RED)));
    TRY(G_TAIL, disc(p, 10.0f, 19.5f, 0.9f), CREAM);
    /* The tail skid and its small wheel. */
    TRY(G_GEAR, disc(p, 4.2f, 41.0f, 1.7f), TYRE);
    TRY(G_GEAR, seg(p, (Pt){ 10.0f, 36.0f }, (Pt){ 5.0f, 40.0f }, NULL) - 0.8f, IRON_LIT);

    /* The body: a barrel tapering to the tail, its belly rising behind the wheel, red with light streaks slanting along it. */
    {
        /* The headrest: a rounded turtle-deck behind the cockpit, one piece with the body. */
        const float hump = seg(p, (Pt){ 36.5f, 26.4f }, (Pt){ 44.5f, 26.0f }, NULL) - 3.0f;
        TRY(G_BODY, hump, p.y < 24.6f ? RED_LIT : (p.y < 26.6f ? RED : RED_SHADE));
    }
    d = capsule(p, (Pt){ 68.0f, 37.0f }, (Pt){ 8.0f, 31.0f }, 12.0f, 5.0f, &t, &side);
    {
        const float v = p.y - 0.22f * p.x;
        const bool streak = (v > 17.2f && v < 19.4f && p.x < 66.0f) || (v > 22.6f && v < 24.0f && p.x < 60.0f);
        /* A cream roundel with a red heart on the rear body, and a thin cream band where the cowl meets the body. */
        const float roundel = hypotf(p.x - 31.0f, p.y - 33.6f);
        const bool band = p.x > 66.5f && p.x < 68.0f;
        uint32_t body = streak ? RED_LIT : (side < -0.55f ? RED_LIT : (side < 0.3f ? RED : (side < 0.8f ? RED_SHADE : RED_DEEP)));
        if (roundel < 1.1f) {
            body = CREAM;
        } else if (roundel < 2.7f) {
            body = RED_SHADE;
        } else if (roundel < 4.1f) {
            body = CREAM;
        } else if (band) {
            body = CREAM;
        }
        TRY(G_BODY, d, body);
    }
#undef TRY
    return colour;
}

int biplane_colour(float dx, float dy, int *depth, int *group)
{
    *depth = 99;
    *group = -1;
    return colour_at((Pt){ MID_X + dx, MID_Y + dy }, depth, group);
}

/* The level picture's point for a pixel of frame `step`'s cell, turned back by the frame's tilt (nose up turns the picture counter-clockwise). */
static Pt design_point(int step, int px, int py)
{
    const float angle = plane_pitch_degrees(step) * 3.14159265f / 180.0f;
    const float c = cosf(angle);
    const float s = sinf(angle);
    const float x = (float)px + 0.5f - (float)BIPLANE_MIDDLE_X;
    const float y = (float)py + 0.5f - (float)BIPLANE_MIDDLE_Y;
    return (Pt){ MID_X + x * c - y * s, MID_Y + x * s + y * c };
}

/* Paints frame `arg` (the tilt step from -PLANE_PITCH_STEPS, made a non-negative index) into the cell at (ox, oy). */
static void paint_biplane(SDL_Surface *s, int ox, int oy, int arg)
{
    const int step = arg - PLANE_PITCH_STEPS;
    static int colour[BIPLANE_H][BIPLANE_W];
    static signed char depth[BIPLANE_H][BIPLANE_W];
    static signed char group[BIPLANE_H][BIPLANE_W];

    for (int y = 0; y < BIPLANE_H; y++) {
        for (int x = 0; x < BIPLANE_W; x++) {
            int d = 99;
            int g = -1;
            colour[y][x] = colour_at(design_point(step, x, y), &d, &g);
            depth[y][x] = (signed char)d;
            group[y][x] = (signed char)g;
        }
    }
    static const int k_dx[4] = { 1, -1, 0, 0 };
    static const int k_dy[4] = { 0, 0, 1, -1 };
    for (int y = 0; y < BIPLANE_H; y++) {
        for (int x = 0; x < BIPLANE_W; x++) {
            bool ink = false;
            for (int k = 0; k < 4; k++) {
                const int nx = x + k_dx[k];
                const int ny = y + k_dy[k];
                if (nx < 0 || ny < 0 || nx >= BIPLANE_W || ny >= BIPLANE_H || colour[ny][nx] == NO_COLOUR) {
                    continue;
                }
                /* Round the whole plane, and wherever a part in front passes over a different part behind it. */
                if (colour[y][x] == NO_COLOUR || (group[ny][nx] != group[y][x] && depth[ny][nx] < depth[y][x])) {
                    ink = true;
                }
            }
            if (colour[y][x] != NO_COLOUR && !ink) {
                paint_put(s, ox + x, oy + y, (uint32_t)colour[y][x], 255);
            } else if (ink) {
                paint_put(s, ox + x, oy + y, OUTLINE, 255);
            }
        }
    }
}

void biplane_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < BIPLANE_FRAMES; i++) {
        sprite_define(defs, SPRITE_BIPLANE_0 + i, BIPLANE_W, BIPLANE_H, paint_biplane, i);
    }
}

SpriteId sprite_biplane(int step)
{
    return (SpriteId)(SPRITE_BIPLANE_0 + clampi(step, -PLANE_PITCH_STEPS, PLANE_PITCH_STEPS) + PLANE_PITCH_STEPS);
}
