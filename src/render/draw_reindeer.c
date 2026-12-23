/*
 * draw_reindeer.[ch] - See draw_reindeer.h. The legs are jointed limbs keyed through a stride of eight poses; everything else is hand-pixelled (reindeer_art.h) and rides on the body,
 * which rises, falls and pitches with the stride.
 */
#include "render/draw_reindeer.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/draw_util.h"
#include "render/reindeer_art.h"

#define OUTLINE 0x2a1218
#define RIM 60
#define RADIUS 48
#define RISE 24.0f
#define TURN 6.2831853f

#define KEYS 8

/* One pose of a leg from where it hangs: the knee, then the hoof. */
typedef struct LegPose {
    float knee_x, knee_y, foot_x, foot_y;
} LegPose;

/* A fore leg's stride: reaching far ahead, striking, under it, pushing back, lifting off, tucked, folded high, unfurling. */
static const LegPose k_fore[KEYS] = {
    { 6, 5, 13, 9 }, { 3, 7, 7, 14 }, { 0, 8, -1, 15 }, { -3, 8, -8, 13 }, { -1, 9, -8, 11 }, { 3, 9, -2, 13 }, { 7, 7, 4, 13 }, { 8, 5, 12, 9 },
};
/* A hind leg's: gathered under the belly, planted, driving, flung out behind, trailing high, and swinging in again. */
static const LegPose k_hind[KEYS] = {
    { 4, 7, 5, 14 }, { 1, 8, 0, 15 }, { -3, 8, -8, 13 }, { -7, 5, -15, 9 }, { -7, 4, -15, 7 }, { -3, 8, -10, 12 }, { 2, 9, -3, 14 }, { 5, 8, 3, 13 },
};
static const LegPose k_stand_fore = { 0.5f, 8, 0, 16 }, k_stand_hind = { -2, 8, 0, 16 };

typedef struct Deer {
    float bob, cos_pitch, sin_pitch;
    bool far;
} Deer;

static float spline(float a, float b, float c, float d, float t)
{
    return 0.5f * (2.0f * b + (c - a) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t * t + (3.0f * b - a - 3.0f * c + d) * t * t * t);
}

/* The leg `p` strides into its round, smoothly between the keys. */
static LegPose stride_pose(const LegPose *keys, float p)
{
    const float f = (p - floorf(p)) * (float)KEYS;
    const int i = (int)f % KEYS;
    const float t = f - floorf(f);
    const LegPose *a = &keys[(i + KEYS - 1) % KEYS], *b = &keys[i], *c = &keys[(i + 1) % KEYS], *d = &keys[(i + 2) % KEYS];
    return (LegPose){ spline(a->knee_x, b->knee_x, c->knee_x, d->knee_x, t), spline(a->knee_y, b->knee_y, c->knee_y, d->knee_y, t),
                      spline(a->foot_x, b->foot_x, c->foot_x, d->foot_x, t), spline(a->foot_y, b->foot_y, c->foot_y, d->foot_y, t) };
}

/* A point of its body, after the body's pitch about its middle and its bob. */
static ToonPt at(const Deer *deer, float x, float y)
{
    const float dy = y + 19.0f;
    return toon_pt(x * deer->cos_pitch - dy * deer->sin_pitch, -19.0f + x * deer->sin_pitch + dy * deer->cos_pitch + deer->bob);
}

static void part(const Deer *deer, ReindeerPart which, float x, float y, int group)
{
    toon_stamp(reindeer_art(which, deer->far), at(deer, x, y), false, group);
}

static uint32_t shade_of(const Deer *deer, uint32_t near, uint32_t far)
{
    return deer->far ? far : near;
}

static void leg(const Deer *deer, float hip_x, float hip_y, LegPose pose, bool hind, bool behind)
{
    const uint32_t coat = behind || deer->far ? shade_of(deer, 0x80482a, 0x5c3628) : 0xb4703a;
    const ToonPt hip = at(deer, hip_x, hip_y);
    const ToonPt knee = toon_pt(hip.x + pose.knee_x, hip.y + pose.knee_y), foot = toon_pt(hip.x + pose.foot_x, hip.y + pose.foot_y);
    toon_limb(hip, knee, hind ? 3.4f : 2.8f, 1.8f, coat, TOON_ROUND, TOON_NEW);
    toon_limb(knee, foot, 1.8f, 1.3f, coat, TOON_ROUND, TOON_JOIN);
    if (!behind) {
        toon_gap_tip(hip, knee, hind ? 3.4f : 2.8f);           /* the near legs open into the body at the hip; the far ones pass behind it */
    }
    toon_stamp(reindeer_art(REINDEER_HOOF, deer->far), foot, false, TOON_NEW);
}

void draw_reindeer(SDL_Renderer *renderer, const ReindeerRig *rig, int x, int y)
{
    if (rig == NULL) {
        return;
    }
    const bool stand = rig->standing;
    const float p = rig->phase - floorf(rig->phase), t = rig->time;
    const float breath = stand ? 0.5f + 0.5f * sinf(t * 2.2f) : 0.0f;
    const float dip = stand ? maxf(sinf(t * 0.9f) - 0.75f, 0.0f) * 16.0f : 0.0f;          /* now and then the head goes down to the snow */
    const float pawing = stand && fmodf(t, 4.7f) < 0.9f ? fabsf(sinf(fmodf(t, 4.7f) / 0.9f * TURN)) : 0.0f;
    const float pitch = stand ? 0.0f : -0.12f * sinf(TURN * p + 0.6f);
    const Deer deer = { stand ? -breath * 0.6f : -2.6f * cosf(TURN * p), cosf(pitch), sinf(pitch), rig->far };
    const float nod = stand ? dip + breath * 0.4f : 1.6f * sinf(TURN * p + 2.0f);
    const float ahead = stand ? dip * 0.4f : 0.0f;
    const uint32_t coat = shade_of(&deer, 0xb4703a, 0x7c4a34), cream = shade_of(&deer, 0xfdecd0, 0xb09ca0), red = shade_of(&deer, 0xe42c38, 0x9c2438);

    toon_begin(RADIUS, RISE, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
    leg(&deer, -6.0f, -18.0f, stand ? k_stand_hind : stride_pose(k_hind, p + 0.55f), true, true);
    leg(&deer, 11.0f, -18.0f, stand ? k_stand_fore : stride_pose(k_fore, p + 0.12f), false, true);
    part(&deer, REINDEER_ANTLER_FAR, 14.0f + ahead, -30.0f + nod, TOON_NEW);
    part(&deer, REINDEER_TAIL, -13.0f, -21.0f - (stand ? maxf(sinf(t * 6.0f) - 0.9f, 0.0f) * 20.0f : sinf(TURN * p)), TOON_NEW);
    toon_limb(at(&deer, -8.0f, -19.0f), at(&deer, 7.0f, -19.0f), 7.2f + breath * 0.3f, 8.2f + breath * 0.4f, coat, TOON_ROUND, TOON_NEW);
    toon_limb(at(&deer, -7.0f, -14.5f), at(&deer, 5.0f, -13.5f), 2.6f, 3.0f, cream, TOON_ROUND, TOON_JOIN);
    toon_limb(at(&deer, 8.0f, -20.0f), at(&deer, 14.0f + ahead, -31.0f + nod), 6.0f, 3.8f, coat, TOON_ROUND, TOON_JOIN);
    part(&deer, REINDEER_BIB, 15.0f, -18.0f, TOON_NEW);
    leg(&deer, -9.0f, -17.0f, stand ? k_stand_hind : stride_pose(k_hind, p + 0.45f), true, false);
    LegPose fore = stand ? k_stand_fore : stride_pose(k_fore, p);
    fore.foot_x += pawing * 4.0f;
    fore.foot_y -= pawing * 5.0f;
    fore.knee_x += pawing * 3.0f;
    leg(&deer, 8.0f, -17.0f, fore, false, false);
    toon_limb(at(&deer, 9.5f, -27.0f), at(&deer, 15.0f, -20.0f), 1.4f, 1.4f, red, TOON_ROUND, TOON_NEW);             /* the collar, its bells... */
    toon_limb(at(&deer, -1.0f, -26.0f), at(&deer, -2.0f, -12.5f), 1.3f, 1.3f, red, TOON_ROUND, TOON_NEW);            /* ...and the girth */
    for (int i = 0; i < 3; i++) {
        part(&deer, REINDEER_BELL, 10.5f + (float)i * 2.2f, -25.0f + (float)i * 2.9f + (stand ? 0.0f : sinf(TURN * 2.0f * p + (float)i) * 0.8f), TOON_NEW);
    }
    part(&deer, REINDEER_BELL, -1.5f, -11.5f, TOON_NEW);
    const float hx = 14.0f + ahead, hy = -31.0f + nod;
    const bool blink = fmodf(t, 3.3f) < 0.13f, flick = fmodf(t, 2.6f) < 0.22f;
    const bool stretched = !stand && (p < 0.2f || p > 0.85f);
    part(&deer, REINDEER_HEAD, hx, hy, TOON_NEW);
    part(&deer, blink ? REINDEER_EYE_BLINK : (stretched ? REINDEER_EYE_MERRY : REINDEER_EYE_OPEN), hx, hy, TOON_JOIN);
    part(&deer, stretched || (stand && flick) ? REINDEER_EAR_BACK : REINDEER_EAR_UP, hx, hy, TOON_NEW);
    part(&deer, REINDEER_ANTLER, hx, hy + 1.0f, TOON_NEW);
    toon_end(renderer, x, y, OUTLINE, RIM);
    if (stand) {
        return;
    }
    for (int i = 0; i < 9; i++) {                        /* stardust off its hooves */
        const float u = fmodf(rig->phase * 0.62f + (float)i * 0.113f, 1.0f);
        const int sx = x - 8 - (int)(u * 30.0f), sy = y - 4 + (int)lroundf(sinf(u * 11.0f + (float)i) * 3.0f + u * 6.0f);
        fill_square(renderer, u < 0.35f ? 0xfff4b0 : (u < 0.7f ? 0xffd870 : 0x8cc8ff), sx, sy, u < 0.2f ? 2 : 1);
        if (u < 0.12f) {
            fill_square(renderer, 0xffffff, sx - 1, sy, 1);
            fill_square(renderer, 0xffffff, sx + 2, sy, 1);
        }
    }
}
