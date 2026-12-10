/*
 * sprite_biplane.[ch] - The red biplane, painted from shapes (see sprite_biplane.h).
 */
#include "render/sprite_biplane.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"
#include "render/sprites.h"

#define OUTLINE      0x1b1018
#define RED_LIT      0xff6650
#define RED          0xe0352b
#define RED_SHADE    0xb02424
#define RED_DEEP     0x7e1a24
#define CREAM        0xfff2d2
#define CREAM_SHADE  0xe3c99c
#define STEEL        0xcdd5e2
#define STEEL_SHADE  0x8793a8
#define IRON         0x3a3340
#define IRON_LIT     0x7d7488
#define TYRE         0x211e28
#define TYRE_LIT     0x4a4656
#define HUB          0xb4bccb
#define LEATHER      0x7a4a30
#define LEATHER_LIT  0xa8693f
#define SKIN         0xffe0cc
#define LENS         0xdff6ff
#define GLASS        0x9fd8f2
#define GLASS_LIT    0xeafaff
#define COCKPIT      0x2a1a1c
#define SCARF_RED    0xe0352b
#define SCARF_WHITE  0xf4f4ff
#define NO_COLOUR    (-1)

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

/* The colour of the skin of the airframe at `side`: a lit top, the body, a shaded belly. */
static uint32_t red_at(float side)
{
    return side < -0.55f ? RED_LIT : (side < 0.35f ? RED : (side < 0.75f ? RED_SHADE : RED_DEEP));
}

/*
 * The colour of the picture at p (x to the right, y down; the plane faces right), or NO_COLOUR. Parts are tried front to back and the first
 * that has p inside gives the colour; for the outline (`outline` true) the nearest rim within a pixel of any part. Thin wires are never outlined.
 */
static int colour_at(Pt p, bool outline)
{
    const float limit = outline ? 0.95f : 0.0f;
    int colour = NO_COLOUR;
    float best = limit + 1.0f;
#define TRY(distance, rgb)                                  \
    do {                                                     \
        const float d_ = (distance);                         \
        if (d_ <= limit && (!outline ? colour == NO_COLOUR : d_ < best)) { \
            best = d_;                                       \
            colour = (int)(rgb);                             \
        }                                                    \
    } while (0)
    float t;
    float side;
    float d;

    /* The spinner and the front of the cowling. */
    d = ellipse(p, 74.6f, 26.0f, 3.8f, 3.3f);
    TRY(d, p.y > 27.2f ? STEEL_SHADE : (hypotf(p.x - 75.5f, p.y - 24.4f) < 1.1f ? GLASS_LIT : STEEL));
    /* The wheel: a fat tyre with a bright hub, in front of its struts. */
    d = disc(p, 55.0f, 39.5f, 5.4f);
    TRY(d, disc(p, 55.0f, 39.5f, 2.0f) <= 0.0f ? (p.y < 39.0f ? GLASS_LIT : HUB) : (disc(p, 55.0f, 39.5f, 3.4f) <= 0.0f ? STEEL_SHADE : (p.y < 37.0f && p.x < 56.0f ? TYRE_LIT : TYRE)));
    /* The undercarriage: two struts to the axle. */
    TRY(seg(p, (Pt){ 49.5f, 33.0f }, (Pt){ 54.5f, 39.0f }, NULL) - 1.0f, IRON_LIT);
    TRY(seg(p, (Pt){ 60.0f, 32.5f }, (Pt){ 55.5f, 39.0f }, NULL) - 1.0f, IRON);

    /* The near wings, in front of everything behind them: the upper one forward and higher, the lower one under the fuselage. Each has a pale
     * band near its tips and a stripe along it. */
    d = capsule(p, (Pt){ 23.0f, 11.6f }, (Pt){ 77.0f, 7.4f }, 2.7f, 2.7f, &t, &side);
    TRY(d, (t > 0.07f && t < 0.15f) || (t > 0.85f && t < 0.93f) ? CREAM : (side > 0.55f ? RED_SHADE : (side < -0.5f ? RED_LIT : RED)));
    d = capsule(p, (Pt){ 27.0f, 36.2f }, (Pt){ 69.0f, 33.2f }, 2.4f, 2.4f, &t, &side);
    TRY(d, (t > 0.08f && t < 0.17f) || (t > 0.83f && t < 0.92f) ? CREAM_SHADE : (side > 0.5f ? RED_DEEP : (side < -0.5f ? RED : RED_SHADE)));
    /* The N-struts between the wings, and the cabane over the cockpits. */
    TRY(seg(p, (Pt){ 27.0f, 12.6f }, (Pt){ 25.0f, 35.0f }, NULL) - 0.8f, IRON_LIT);
    TRY(seg(p, (Pt){ 69.0f, 9.6f }, (Pt){ 66.0f, 32.0f }, NULL) - 0.8f, IRON_LIT);
    TRY(seg(p, (Pt){ 45.0f, 18.5f }, (Pt){ 41.5f, 13.0f }, NULL) - 0.7f, IRON);
    TRY(seg(p, (Pt){ 55.0f, 18.0f }, (Pt){ 59.0f, 12.0f }, NULL) - 0.7f, IRON);
    if (!outline) {
        TRY(seg(p, (Pt){ 69.0f, 10.0f }, (Pt){ 27.0f, 35.0f }, NULL) - 0.4f, IRON);
    }                     /* one flying wire across the bay, a pixel thin */

    /* Windscreens, and the coamings round the two cockpits. */
    TRY(seg(p, (Pt){ 53.0f, 18.6f }, (Pt){ 55.6f, 15.4f }, NULL) - 0.8f, GLASS);
    TRY(seg(p, (Pt){ 39.8f, 19.4f }, (Pt){ 42.0f, 16.6f }, NULL) - 0.8f, GLASS);
    TRY(seg(p, (Pt){ 44.0f, 18.7f }, (Pt){ 52.0f, 18.5f }, NULL) - 1.1f, LEATHER);
    TRY(seg(p, (Pt){ 29.5f, 19.8f }, (Pt){ 38.5f, 19.6f }, NULL) - 1.1f, LEATHER);

    /* The pilot in the rear cockpit: a leather helmet, goggles, a red-and-white scarf blowing back. */
    TRY(disc(p, 35.9f, 15.6f, 0.9f), p.x < 36.2f ? GLASS_LIT : LENS);                                  /* the lens */
    TRY(seg(p, (Pt){ 32.4f, 14.8f }, (Pt){ 38.0f, 15.2f }, NULL) - 0.55f, IRON);                         /* the goggle strap */
    TRY(disc(p, 37.0f, 17.2f, 2.5f), SKIN);                                                             /* the face */
    TRY(disc(p, 34.0f, 15.0f, 3.5f), p.y < 13.6f ? LEATHER_LIT : LEATHER);                               /* the helmet */
    d = seg(p, (Pt){ 33.0f, 19.0f }, (Pt){ 22.0f, 17.0f + 0.0f }, &t) - 1.15f;
    TRY(d, ((int)floorf(p.x / 2.0f) & 1) ? SCARF_WHITE : SCARF_RED);                                    /* the scarf */
    TRY(ellipse(p, 34.0f, 19.8f, 4.6f, 1.6f), COCKPIT);

    /* The empty front cockpit. */
    TRY(ellipse(p, 48.0f, 18.7f, 4.4f, 1.5f), COCKPIT);

    /* The cowling: a round radial engine in a red drum with a steel lip and cooling slots. */
    d = rounded_box(p, 61.0f, 16.6f, 72.0f, 35.4f, 3.0f);
    side = clampf((p.y - 26.0f) / 9.4f, -1.0f, 1.0f);
    TRY(d, p.x > 70.0f ? (side < 0.0f ? STEEL : STEEL_SHADE) : (((p.x > 64.0f && p.x < 65.5f) || (p.x > 67.0f && p.x < 68.2f)) && fabsf(side) < 0.6f ? RED_DEEP : red_at(side)));
    /* The fuselage: a barrel tapering to the tail, red with a cream stripe along its side. */
    d = capsule(p, (Pt){ 62.0f, 26.0f }, (Pt){ 9.0f, 24.5f }, 8.6f, 2.6f, &t, &side);
    TRY(d, (side > -0.15f && side < 0.38f) ? (side < 0.0f ? CREAM : CREAM_SHADE) : red_at(side));
    /* The tail: a tall fin and rudder, a slim tailplane with a strut, and the tail wheel on its skid. */
    d = capsule(p, (Pt){ 12.0f, 22.0f }, (Pt){ 6.0f, 8.6f }, 3.0f, 1.7f, &t, &side);
    TRY(d, t > 0.45f && side > -0.2f && t < 0.9f ? CREAM : red_at(side));
    TRY(capsule(p, (Pt){ 5.5f, 25.0f }, (Pt){ 21.0f, 23.6f }, 1.5f, 1.5f, NULL, &side), red_at(side));
    TRY(seg(p, (Pt){ 17.0f, 24.2f }, (Pt){ 13.0f, 27.0f }, NULL) - 0.55f, IRON);
    TRY(disc(p, 5.0f, 31.0f, 1.6f), TYRE);
    TRY(seg(p, (Pt){ 9.0f, 26.0f }, (Pt){ 5.6f, 30.4f }, NULL) - 0.6f, IRON_LIT);
#undef TRY
    return outline ? (colour == NO_COLOUR ? NO_COLOUR : OUTLINE) : colour;
}

static void paint_biplane(SDL_Surface *s, int ox, int oy, int arg)
{
    (void)arg;
    for (int y = 0; y < BIPLANE_H; y++) {
        for (int x = 0; x < BIPLANE_W; x++) {
            const Pt p = { (float)x + 0.5f, (float)y + 0.5f };
            int colour = colour_at(p, false);
            if (colour == NO_COLOUR) {
                colour = colour_at(p, true);
            }
            if (colour != NO_COLOUR) {
                paint_put(s, ox + x, oy + y, (uint32_t)colour, 255);
            }
        }
    }
}

void biplane_sprites_define(SpriteDef *defs)
{
    sprite_define(defs, SPRITE_BIPLANE, BIPLANE_W, BIPLANE_H, paint_biplane, 0);
}
