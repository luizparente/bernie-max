/*
 * draw_witch.[ch] - The witch on her broom (see draw_witch.h).
 */
#include "render/draw_witch.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define WITCH_OUTLINE 0x150a22

enum {
    W_HAT_STAR, W_HAT, W_FACE, W_TORSO, W_SKIRT, W_NEAR_LEG, W_NEAR_ARM, W_BROOM, W_BRISTLES, W_FAR_ARM, W_FAR_LEG, W_HAIR, W_CAPE
};

typedef struct Pt {
    float x, y;
} Pt;

typedef struct Pose {
    float open;     /* the mouth: 0 shut .. 1 wide */
    float heave;    /* the shoulders' heave, px (picture) */
    float tilt;     /* radians the head is thrown back */
    float wave;     /* the clock of everything that streams */
    Pt light;       /* the way to the light in the picture (the light is fixed on the screen, so it turns as she loops) */
    Pt light_q;     /* the same in the head's frame */
} Pose;

/* One shape tested at a point: how far outside it is (<= 0 inside), where on its form the point lies for the light (-1 facing it .. +1 turned away), and how far along it. */
typedef struct Hit {
    float d, u, t;
} Hit;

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

static Pt turn(Pt v, float angle)
{
    const float c = cosf(angle);
    const float s = sinf(angle);
    return (Pt){ v.x * c - v.y * s, v.x * s + v.y * c };
}

/* The form's shading from the point's offset across the shape (a unit disc's worth), seen against the light: a round part is lit on its lit side and shaded on the other. */
static float shade_of(float ox, float oy, Pt light)
{
    const float len = hypotf(ox, oy);
    const float k = len > 1.0f ? 1.0f / len : 1.0f;
    return -(ox * k * light.x + oy * k * light.y);
}

static Hit h_disc(Pt p, float cx, float cy, float r, Pt light)
{
    return (Hit){ hypotf(p.x - cx, p.y - cy) - r, shade_of((p.x - cx) / r, (p.y - cy) / r, light), 0.0f };
}

static Hit h_ellipse(Pt p, float cx, float cy, float rx, float ry, Pt light)
{
    const float dx = (p.x - cx) / rx;
    const float dy = (p.y - cy) / ry;
    return (Hit){ (sqrtf(dx * dx + dy * dy) - 1.0f) * fminf(rx, ry), shade_of(dx, dy, light), 0.0f };
}

/* A tapering stroke: half-width `w0` at a to `w1` at b. */
static Hit h_stroke(Pt p, Pt a, Pt b, float w0, float w1, Pt light)
{
    float t;
    const float dist = seg(p, a, b, &t);
    const float w = w0 + (w1 - w0) * t;
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len2 = dx * dx + dy * dy;
    const float k = len2 > 0.0f ? t : 0.0f;
    const Pt c = { a.x + dx * k, a.y + dy * k };
    const float r = fmaxf(w, 0.4f);
    return (Hit){ dist - w, shade_of((p.x - c.x) / r, (p.y - c.y) / r, light), t };
}

static Hit hit_of(float d, float u, float t)
{
    return (Hit){ d, u, t };
}

/* A saw-tooth 0..1 and a zig-zag 0..1: ragged hems, the teeth. */
static float zig(float x)
{
    return 1.0f - fabsf(2.0f * (x - floorf(x)) - 1.0f);
}

static bool near_line(Pt p, Pt a, Pt b, float width)
{
    return seg(p, a, b, NULL) < width;
}

#define HEAD_SCALE 1.2f         /* her head and hat are drawn this much bigger than the sketch: the face has to read at her smallest */

/* The head's own frame: the neck at the origin, thrown back by `tilt`. */
static Pt head_frame(Pt p, Pt neck, float tilt)
{
    const Pt v = turn((Pt){ p.x - neck.x, p.y - neck.y }, -tilt);
    return (Pt){ v.x / HEAD_SCALE, v.y / HEAD_SCALE };
}

#define SKIN 0x7fc24a
#define SKIN_DEEP 0x2e6a24
#define ROBE 0x6f34b0
#define CLOAK 0x34205e
#define LINING 0x8a1a34
#define GOLD 0xffd23f
#define LEATHER 0x3a200c
#define WOOD 0x9a6a36
#define STRAW 0xd8a847

static int colour_at(const Pose *pose, Pt p, int *depth_out, int *group_out)
{
    int colour = SHAPE_NO_COLOUR;
    int order = 0;
    int depth = 0;
    int group = 0;
    /* A part: its group, the shape tested at p (named h_ inside the colour), and the colour of the pixel when p is inside it. */
#define TRYH(grp, hit, rgb)                                      \
    do {                                                         \
        const int here_ = order++;                               \
        if (colour == SHAPE_NO_COLOUR) {                         \
            const Hit h_ = (hit);                                \
            if (h_.d <= 0.0f) {                                  \
                colour = (int)(rgb);                             \
                depth = here_;                                   \
                group = (grp);                                   \
            }                                                    \
        }                                                        \
    } while (0)
#define LIT(base) tone((base), 0.9f * h_.u)

    const Pt L = pose->light;
    const Pt hip = { -2.0f, -1.0f };
    const Pt shoulder = { 3.0f + 0.3f * pose->heave, -11.5f + pose->heave };
    const Pt neck = { shoulder.x + 1.6f, shoulder.y - 2.6f };
    const Pt q = head_frame(p, neck, pose->tilt);        /* the picture's point in the head's frame */
    const Pt Lq = pose->light_q;

    /* ---- The hat (head frame; it is thrown back with the head): its stars and buckle, the cone with its band, the bent tip, the curled ragged brim. */
    TRYH(W_HAT_STAR, h_disc(q, -2.6f, -15.4f, 1.15f, Lq), LIT(0xffe45a));
    TRYH(W_HAT_STAR, h_disc(q, -0.6f, -12.6f, 0.65f, Lq), 0xfff0a0);
    TRYH(W_HAT_STAR, h_disc(q, 1.2f, -10.5f, 0.45f, Lq), 0x5a3208);                                         /* the buckle's hole... */
    TRYH(W_HAT_STAR, h_disc(q, 1.2f, -10.5f, 1.25f, Lq), LIT(GOLD));                                        /* ...in its gold */
    const Hit cone = h_stroke(q, (Pt){ 0.4f, -9.2f }, (Pt){ -5.0f, -19.8f }, 4.8f, 1.0f, Lq);
    const float cone_d = fmaxf(cone.d, q.y + 8.4f);
    TRYH(W_HAT, hit_of(cone_d, cone.u, cone.t), cone.t < 0.2f ? tone(0xb02a3a, 0.9f * cone.u) : tone(0x3a2866, 0.9f * cone.u + (cone.t > 0.55f ? 0.15f : 0.0f)));
    TRYH(W_HAT, h_stroke(q, (Pt){ -5.0f, -19.8f }, (Pt){ -12.0f, -21.6f + 1.6f * sinf(pose->wave * 2.0f) }, 1.0f, 0.3f, Lq), LIT(0x2a1a4a));   /* the bent tip, flopping */
    const Hit brim = h_ellipse(q, 0.8f, -8.9f + 0.03f * (q.x - 0.8f) * (q.x - 0.8f), 9.4f, 2.2f, Lq);        /* curling up at both ends */
    TRYH(W_HAT, hit_of(brim.d + (q.y > -8.9f ? 0.55f * zig(q.x * 0.5f) : 0.0f), brim.u, 0.0f), tone(0x3a2866, brim.u + (q.y > -8.2f ? 0.7f : -0.25f)));
    /* ---- The face. Eye first: a glint, a slit, the glowing eye, its halo and the dark socket it burns in. */
    TRYH(W_FACE, h_disc(q, 4.45f, -5.95f, 0.5f, Lq), 0xffffff);
    TRYH(W_FACE, h_ellipse(q, 5.35f, -5.3f, 0.45f, 1.25f, Lq), 0x2a0e14);
    TRYH(W_FACE, h_disc(q, 5.0f, -5.4f, 1.7f, Lq), h_.u > 0.3f ? 0xe0e83a : 0xfff25a);
    TRYH(W_FACE, h_disc(q, 5.0f, -5.4f, 2.3f, Lq), 0xb8ee5a);
    const Hit head = h_ellipse(q, 2.6f, -4.2f, 4.7f, 4.9f, Lq);
    TRYH(W_FACE, hit_of(fmaxf(h_disc(q, 4.8f, -5.4f, 3.1f, Lq).d, head.d), 0.0f, 0.0f), 0x3f7f2a);
    /* The heavy brow, the long hooked nose with its wart, the grin with its teeth and tongue, the up-curled chin, the pointed ear, the hollow cheek. */
    TRYH(W_FACE, h_stroke(q, (Pt){ 1.2f, -8.6f }, (Pt){ 7.6f, -6.2f }, 1.3f, 0.8f, Lq), tone(SKIN_DEEP, 0.9f * h_.u));
    const float ry = 0.5f + 2.3f * pose->open;
    const float top = -1.5f - 0.6f * ry;
    const float bottom = -1.5f + 1.4f * ry;
    const Hit mouth = h_ellipse(q, 5.0f, -1.5f + 0.4f * ry, 2.6f, ry, Lq);
    const float fang = zig(q.x * 0.85f);
    const bool gap = (int)floorf(q.x * 0.85f) == 4;
    const bool upper = q.y < top + 0.5f + 1.3f * fang && !gap;
    const bool lower = (fabsf(q.x - 4.2f) < 0.6f || fabsf(q.x - 6.4f) < 0.5f) && q.y > bottom - 1.7f;
    TRYH(W_FACE, mouth, (upper || lower) ? (q.y > top + 1.0f && !lower ? 0xd8caa0 : 0xf4eccc) : (q.y > bottom - 1.1f ? 0xe0405a : 0x3a0612));
    TRYH(W_FACE, hit_of(mouth.d - 0.7f, 0.0f, 0.0f), 0x1e4018);                                              /* the lips' dark line */
    TRYH(W_FACE, h_disc(q, 9.0f, -3.9f, 0.7f, Lq), 0x4a7a26);                                              /* the wart... */
    TRYH(W_FACE, h_stroke(q, (Pt){ 10.8f, -2.6f }, (Pt){ 10.0f, -0.2f }, 1.0f, 0.45f, Lq), LIT(0x8fd252));  /* ...on the hook's tip, which curls down */
    TRYH(W_FACE, h_stroke(q, (Pt){ 6.0f, -4.6f }, (Pt){ 11.0f, -2.4f }, 2.0f, 0.9f, Lq), LIT(0x8fd252));   /* the hooked nose */
    TRYH(W_FACE, h_stroke(q, (Pt){ 3.6f, 0.8f + ry * 0.8f }, (Pt){ 7.4f, -0.8f + ry * 1.2f }, 1.8f, 0.45f, Lq), LIT(0x6cae3a));   /* the long chin, up-curled */
    TRYH(W_FACE, h_stroke(q, (Pt){ -0.8f, -4.6f }, (Pt){ -5.2f, -7.6f }, 1.7f, 0.3f, Lq), LIT(SKIN));       /* the pointed ear */
    TRYH(W_FACE, hit_of(fmaxf(h_disc(q, 2.2f, -1.0f, 1.9f, Lq).d, head.d), 0.0f, 0.0f), 0x5e9a36);          /* the gaunt hollow of the cheek */
    TRYH(W_FACE, head, tone(SKIN, 0.9f * head.u + (q.y < -6.6f ? 0.5f : 0.0f)));                              /* the brim's shadow on the brow */
    /* ---- The body: the robe with its folds, belt and gold buckle, the neck, the ragged skirt, the striped stocking and the pointed boot. */
    TRYH(W_TORSO, h_disc(p, 4.5f, -6.6f, 0.5f, L), 0x5a3208);
    TRYH(W_TORSO, h_disc(p, 4.5f, -6.6f, 1.5f, L), LIT(GOLD));
    const Pt belt_a = { 0.0f, -7.2f };
    const Pt belt_b = { 1.6f, -6.0f };
    TRYH(W_TORSO, h_stroke(p, hip, shoulder, 4.1f, 3.5f, L),
         near_line(p, belt_a, belt_b, 1.0f) || (h_.t > 0.5f && h_.t < 0.6f) ? LIT(LEATHER)
         : (near_line(p, (Pt){ -1.5f, -9.0f }, (Pt){ -3.8f, -1.6f }, 0.5f) || near_line(p, (Pt){ 2.6f, -9.4f }, (Pt){ 0.4f, -2.4f }, 0.45f)) ? rgb_dim(LIT(ROBE))
         : LIT(ROBE));
    TRYH(W_TORSO, h_stroke(p, (Pt){ shoulder.x + 0.3f, shoulder.y - 0.2f }, (Pt){ neck.x, neck.y - 0.6f }, 1.8f, 1.5f, L), LIT(0x6aa83c));
    const float hem = (p.y > 2.2f ? 1.5f * (zig(p.x * 0.4f + 0.2f * pose->wave * 4.0f) - 0.5f) : 0.0f);
    const Hit skirt = h_ellipse(p, -7.5f, 1.4f + 0.3f * pose->heave, 9.5f, 4.4f, L);
    const bool fold = (int)floorf((p.x + 30.0f) * 0.55f) % 3 == 0 && p.y > 0.0f;
    TRYH(W_SKIRT, hit_of(skirt.d + hem, skirt.u, 0.0f), (p.y > 3.2f || fold) ? rgb_dim(LIT(ROBE)) : LIT(ROBE));
    const Hit leg = h_stroke(p, (Pt){ 0.5f, 1.5f }, (Pt){ 5.0f, 8.6f }, 1.7f, 1.4f, L);
    TRYH(W_NEAR_LEG, leg, tone(((int)floorf(leg.t * 5.0f) & 1) != 0 ? 0xf2f2f2 : 0xe0405a, 0.9f * leg.u));          /* striped stockings */
    TRYH(W_NEAR_LEG, h_disc(p, 7.0f, 8.8f, 0.55f, L), 0xffd23f);                                                  /* the boot's buckle */
    TRYH(W_NEAR_LEG, h_stroke(p, (Pt){ 4.6f, 8.4f }, (Pt){ 9.2f, 9.6f }, 2.1f, 1.7f, L), LIT(0x2c1a48));          /* the boot... */
    TRYH(W_NEAR_LEG, h_stroke(p, (Pt){ 9.0f, 9.4f }, (Pt){ 12.2f, 7.2f }, 1.5f, 0.4f, L), LIT(0x2c1a48));         /* ...with its curled toe */
    /* ---- The near arm: a bell sleeve with its trim, and the green claw round the broom. */
    for (int k = 0; k < 3; k++) {
        const float fx = 12.1f + 1.45f * (float)k;
        const Hit finger = h_stroke(p, (Pt){ fx, -1.3f }, (Pt){ fx + 0.4f, 1.9f }, 0.75f, 0.55f, L);
        TRYH(W_NEAR_ARM, finger, finger.t > 0.8f ? 0x3a1030 : LIT(0x9bdc63));
    }
    TRYH(W_NEAR_ARM, h_disc(p, 13.0f, -0.6f, 1.8f, L), LIT(0x9bdc63));
    TRYH(W_NEAR_ARM, h_disc(p, 10.6f, -3.6f, 2.7f, L), ((p.x - 10.6f) * 0.62f + (p.y + 3.6f) * 0.78f > 0.0f && h_.d > -0.9f) ? 0xb02a3a : LIT(0x5a2a9a));   /* the cuff, trimmed in red at the hand */
    TRYH(W_NEAR_ARM, h_stroke(p, shoulder, (Pt){ 10.0f, -4.4f }, 2.5f, 2.2f, L), LIT(ROBE));
    /* ---- The broom: the handle with its knot and bands, the twine, then the straw. */
    TRYH(W_BROOM, h_disc(p, 28.0f, -1.0f, 1.9f, L), LIT(0x8a5a2c));
    const Hit handle = h_stroke(p, (Pt){ -20.0f, 3.0f }, (Pt){ 28.0f, -1.0f }, 1.5f, 1.3f, L);
    TRYH(W_BROOM, handle, (fabsf(handle.t - 0.33f) < 0.025f || fabsf(handle.t - 0.72f) < 0.025f || fabsf(handle.t - 0.55f) < 0.012f) ? 0x4a2c14 : LIT(WOOD));
    TRYH(W_BRISTLES, h_stroke(p, (Pt){ -22.2f, 0.9f }, (Pt){ -21.4f, 6.0f }, 0.9f, 0.9f, L), LIT(0xc03a2a));    /* the twine, twice round */
    TRYH(W_BRISTLES, h_stroke(p, (Pt){ -24.4f, 0.8f }, (Pt){ -23.8f, 6.2f }, 0.8f, 0.8f, L), LIT(0xa02a20));
    for (int k = 0; k < 7; k++) {
        const float spread = (float)(k - 3);
        const float flick = 1.1f * sinf(pose->wave * 6.0f + (float)k * 1.7f);
        const Pt tip = { -44.0f - 0.7f * fabsf(spread) + (float)(k & 1) * 1.8f, 3.4f + spread * 2.4f + flick };
        const Hit hit = h_stroke(p, (Pt){ -22.0f, 3.4f }, tip, 1.0f, 1.5f, L);
        TRYH(W_BRISTLES, hit, hit.t > 0.82f ? tone(0xa97a2a, 0.9f * hit.u) : tone(k % 3 == 0 ? rgb_dim(STRAW) : (k & 1) != 0 ? 0xe3b958 : STRAW, 0.9f * hit.u));
    }
    /* ---- Far side: the far claw gripping ahead, the far leg, the streaming hair, then the cape. */
    TRYH(W_FAR_ARM, h_disc(p, 19.0f, -1.2f, 1.6f, L), LIT(0x7fc24a));
    TRYH(W_FAR_ARM, h_stroke(p, (Pt){ 4.0f, -10.0f }, (Pt){ 18.0f, -1.6f }, 2.3f, 1.4f, L), LIT(0x4d2084));
    const Hit far_leg = h_stroke(p, (Pt){ 0.0f, 1.0f }, (Pt){ 2.2f, 8.0f }, 1.6f, 1.3f, L);
    TRYH(W_FAR_LEG, far_leg, tone(((int)floorf(far_leg.t * 5.0f) & 1) != 0 ? 0xc8c8d8 : 0xa8283a, 0.9f * far_leg.u));
    TRYH(W_FAR_LEG, h_stroke(p, (Pt){ 1.8f, 7.8f }, (Pt){ 6.2f, 9.2f }, 1.9f, 1.5f, L), LIT(0x1c1030));
    for (int k = 0; k < 7; k++) {
        const float swing = 2.4f * sinf(pose->wave * 9.0f + (float)k * 1.3f);
        const Pt root = { neck.x, neck.y };
        const Pt base = turn((Pt){ -1.6f * HEAD_SCALE, (-6.6f + 1.2f * (float)k) * HEAD_SCALE }, pose->tilt);
        const Pt a = { root.x + base.x, root.y + base.y };
        const Pt tip = { neck.x - 15.0f - 1.7f * (float)k, neck.y - 9.0f + 3.8f * (float)k + swing };
        const Pt mid = { (a.x + tip.x) * 0.5f, (a.y + tip.y) * 0.5f - 2.0f + 1.5f * sinf(pose->wave * 7.0f + (float)k) };
        const Hit h1 = h_stroke(p, a, mid, 1.7f, 1.3f, L);
        const Hit h2 = h_stroke(p, mid, tip, 1.3f, 0.3f, L);
        const bool second = h2.d < h1.d;
        const Hit hit = second ? h2 : h1;
        const float t = second ? 0.5f + 0.5f * h2.t : 0.5f * h1.t;
        TRYH(W_HAIR, hit, tone(k == 2 ? (t > 0.7f ? 0xffe080 : 0xffb040) : (t > 0.75f ? 0xffa83a : (t > 0.35f ? 0xff6a1f : 0xb8300e)), 0.9f * hit.u));
    }
    const Pt collar_root = { shoulder.x - 0.5f, shoulder.y - 1.2f };
    TRYH(W_CAPE, h_stroke(p, collar_root, (Pt){ shoulder.x - 5.0f, shoulder.y - 6.8f }, 2.6f, 0.3f, L), LIT(CLOAK));   /* the high pointed collar */
    for (int k = 0; k < 4; k++) {
        const float flutter = 1.9f * sinf(pose->wave * 7.0f + (float)k * 2.1f);
        const Pt tip = { -23.0f - 2.8f * (float)k, -13.0f + 5.0f * (float)k + flutter };
        const Hit hit = h_stroke(p, (Pt){ shoulder.x - 1.0f, shoulder.y + 1.0f }, tip, 5.2f, 0.5f, L);
        TRYH(W_CAPE, hit, (hit.d > -0.6f && hit.t > 0.4f && hit.u > 0.2f) ? LINING : tone(CLOAK, 0.9f * hit.u + 0.5f * hit.t));
    }
#undef LIT
#undef TRYH
    *depth_out = depth;
    *group_out = group;
    return colour;
}

int witch_paint_radius(float scale)
{
    return (int)ceilf((float)WITCH_REACH * scale) + 2;
}

void draw_witch(SDL_Renderer *renderer, const Witch *witch)
{
    if (!witch_flying(witch)) {
        return;
    }
    Pose pose;
    pose.open = 0.12f + 0.88f * clampf(witch->laugh * (0.62f + 0.38f * witch->ha), 0.0f, 1.0f);
    pose.heave = 1.6f * witch->ha;
    pose.tilt = 0.1f + 0.34f * witch->laugh + 0.14f * witch->ha;
    pose.wave = witch->time;
    const float c = cosf(witch->heading);
    const float s = sinf(witch->heading);
    /* The light comes from the upper left of the screen, whichever way she is turned: that is the picture's own light after the inverse of witch_point. */
    const Pt sun = { -0.42f, -0.91f };
    pose.light = (Pt){ sun.x * c + sun.y * s, sun.x * s - sun.y * c };
    pose.light_q = turn(pose.light, -pose.tilt);
    const int radius = witch_paint_radius(witch->scale);
    shape_begin(radius);
    for (int sy = -radius; sy <= radius; sy++) {
        for (int sx = -radius; sx <= radius; sx++) {
            /* The inverse of witch_point: the screen offset, unscaled, turned back. */
            const float a = ((float)sx + 0.5f) / witch->scale;
            const float b = ((float)sy + 0.5f) / witch->scale;
            const Pt p = { a * c + b * s, a * s - b * c };
            int depth;
            int group;
            const int colour = colour_at(&pose, p, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(sx, sy, colour, depth, group);
            }
        }
    }
    shape_end(renderer, to_pixel(witch->pos.x), to_pixel(witch->pos.y), WITCH_OUTLINE, 56);
}
