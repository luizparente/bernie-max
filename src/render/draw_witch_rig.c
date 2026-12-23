/*
 * draw_witch_rig.[ch] - See draw_witch_rig.h. Painted back to front: cape, hair, far limbs, broom, skirt, body, near leg, head, hat, near arm.
 */
#include "render/draw_witch_rig.h"

#include <math.h>

#include "core/mathutil.h"

#define OUTLINE 0x150a24
#define RIM 70
#define RADIUS 76
#define RISE 18.0f
#define REACH 62.0f     /* from her seat to the farthest of her, flying: bigger than life, or turned over in a loop, she is boxed round her seat, so that any turn of it fits */
#define UPRIGHT 0.5f    /* radians: tilted no more than this, the box over her seat holds her */

#define SKIN 0x93d150
#define SKIN_DEEP 0x4c8a32
#define DRESS 0x7b34b4
#define DRESS_DEEP 0x4a1f7e
#define CAPE 0x33206c
#define LINING 0x9fe04c
#define HAIR 0xe6defc
#define HAIR_DEEP 0xac9ae0
#define HAT 0x3a2270
#define BAND 0xf2782c
#define GOLD 0xffd34a
#define SOCK_DARK 0x241a3a
#define SOCK_LIGHT 0xb478f0
#define BOOT 0x2a1a44
#define WOOD 0x8c5a2c
#define STRAW 0xe4b450
#define STRAW_DEEP 0xae7c2a
#define TIE 0xd8343e
#define LIP 0x66205c
#define MOUTH 0x3c0826
#define TONGUE 0xee5a78
#define TOOTH 0xfbf6e2
#define EYE 0xfff070
#define INK 0x180a20
#define ORB 0x8cff5c

/* Everything about a moment's pose that the parts share. */
typedef struct Mood {
    float bob;              /* the whole of her rises and falls */
    float lean;             /* the top of her goes ahead (+) or back (-), px at the head */
    float head_turn;        /* radians, - thrown back */
    float mouth;            /* 0 shut .. 1 as wide as it goes */
    float lid;              /* how far the eye is shut, 0 .. 1 */
    float brow;             /* + angry (down at the nose), - raised */
    float hat_lift;         /* px the hat has left her head */
    float stream;           /* how hard the wind takes her hair and cape, 0 .. 1 */
    float wand_angle;       /* from the far shoulder to the hand */
    float wand_reach;
    float wand_tilt;        /* the way the wand itself points */
    float orb;              /* the orb's size, px (0: the wand is away) */
    bool gritted;
    bool crossed;           /* the eyes, knocked silly */
    bool laughing;          /* the eye shut in a merry arc */
    bool tongue_out;
} Mood;

static float ease(float t)
{
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static Mood mood_of(const WitchRig *w)
{
    const float c = w->clock;
    Mood m = { .bob = 1.6f * sinf(c * 3.2f), .lid = 0.34f, .brow = 0.25f, .mouth = 0.18f, .stream = 0.45f, .wand_angle = 0.35f, .wand_reach = 15.0f, .orb = 0.0f };
    switch (w->act) {
    case WITCH_ACT_CACKLE: {
        const float in = ease(w->t / 0.18f), ha = w->beat ? w->ha : fabsf(sinf(c * 13.0f));
        m.head_turn = -0.34f * in - 0.08f * ha * in;
        m.lean = -3.0f * in;
        m.bob += -2.0f * ha * in;
        m.mouth = 0.18f + (0.62f + 0.2f * ha) * in;
        m.lid = 1.0f;
        m.laughing = true;
        m.brow = -0.45f;
        break;
    }
    case WITCH_ACT_CAST: {
        const float up = ease(w->t / 0.35f);
        m.lean = -2.5f * up;
        m.head_turn = -0.06f * up;
        m.wand_angle = 0.25f - 0.25f * up;
        m.wand_reach = 20.0f + 10.0f * up;
        m.wand_tilt = -0.2f - 1.05f * up;
        m.orb = 1.5f + 3.6f * ease(w->t / 0.8f) + 0.6f * sinf(c * 24.0f);
        m.brow = 0.6f;
        m.mouth = 0.34f;
        m.lid = 0.22f;
        break;
    }
    case WITCH_ACT_HURL: {
        const float go = ease(w->t / 0.12f);
        m.lean = -2.5f + 7.0f * go;
        m.wand_angle = -0.12f + 0.3f * go;
        m.wand_reach = 30.0f;
        m.wand_tilt = -1.25f + 1.5f * go;
        m.orb = w->t < 0.1f ? 4.0f : 1.4f;
        m.brow = 0.8f;
        m.mouth = 0.75f;
        m.lid = 0.12f;
        break;
    }
    case WITCH_ACT_SWOOP: {
        const float in = ease(w->t / 0.2f);
        m.lean = 7.0f * in;
        m.head_turn = 0.12f * in;
        m.stream = 1.0f;
        m.gritted = true;
        m.mouth = 0.5f;
        m.brow = 0.9f;
        m.lid = 0.28f;
        break;
    }
    case WITCH_ACT_HURT: {
        const float jolt = ease(w->t / 0.1f);
        m.lean = -6.0f * jolt + 1.5f * sinf(c * 40.0f) * maxf(1.0f - w->t * 2.0f, 0.0f);
        m.head_turn = -0.28f * jolt;
        m.hat_lift = 9.0f * sinf(clampf(w->t / 0.5f, 0.0f, 1.0f) * 3.14159f);
        m.crossed = true;
        m.mouth = 0.6f;
        m.brow = -0.7f;
        break;
    }
    case WITCH_ACT_GLARE: {
        const float shake = sinf(c * 30.0f) * 0.9f;
        m.lean = 3.0f + shake * 0.5f;
        m.head_turn = 0.1f;
        m.gritted = true;
        m.mouth = 0.55f;
        m.brow = 1.0f;
        m.lid = 0.3f;
        m.wand_angle = 0.02f * shake;
        m.wand_reach = 29.0f;
        m.wand_tilt = -1.05f + 0.1f * shake;
        m.orb = 2.2f;
        break;
    }
    case WITCH_ACT_FLEE:
        m.lean = -4.0f;
        m.head_turn = -0.1f;
        m.stream = 1.0f;
        m.tongue_out = true;
        m.mouth = 0.55f;
        m.lid = 1.0f;
        m.laughing = true;
        m.brow = -0.3f;
        break;
    case WITCH_ACT_FALLEN: {
        const float sigh = sinf(c * 2.4f);
        m.bob = 0.0f;
        m.head_turn = 0.16f + 0.03f * sigh;
        m.lid = 0.62f;
        m.brow = -0.75f;
        m.mouth = 0.22f + 0.1f * sigh;
        m.stream = 0.0f;
        break;
    }
    case WITCH_ACT_FLY:
    case WITCH_ACT_COUNT:
    default:
        break;
    }
    return m;
}

#define P(x, y) toon_pt((x), (y))

/* A point of the upper body: it leans and bobs more the higher it is. */
static ToonPt up(const Mood *m, float x, float y)
{
    return P(x + m->lean * clampf(-y / 30.0f, 0.0f, 1.4f), y + m->bob);
}

/* A point of the head: turned about the neck, then carried with the body. */
static ToonPt face(const Mood *m, float x, float y)
{
    const float nx = 7.0f, ny = -17.0f;
    const float c = cosf(m->head_turn), s = sinf(m->head_turn);
    const float dx = x - nx, dy = y - ny;
    return up(m, nx + dx * c - dy * s, ny + dx * s + dy * c);
}

/* The hat rides the head and can leave it. */
static ToonPt hat(const Mood *m, float x, float y)
{
    const ToonPt p = face(m, x + 1.0f, y - 2.4f - m->hat_lift);
    return P(p.x - m->hat_lift * 0.35f, p.y);
}

static void cape(const Mood *m, float clock)
{
    const float a = 2.6f * sinf(clock * 7.0f), b = 2.8f * sinf(clock * 7.0f - 1.3f), c = 3.2f * sinf(clock * 7.0f - 2.6f);
    const float s = m->stream, droop = (1.0f - s) * 9.0f;
    const ToonPt back[] = {
        up(m, 7.0f, -18.0f), P(-7.0f, -22.0f + a + m->bob), P(-20.0f - 4.0f * s, -19.0f + droop * 0.5f + b), P(-33.0f - 8.0f * s, -20.0f + droop + c), P(-44.0f - 9.0f * s, -13.0f + droop + c),
        P(-33.0f - 6.0f * s, -11.0f + droop + b), P(-38.0f - 7.0f * s, -1.0f + droop + c), P(-26.0f - 4.0f * s, -5.0f + droop * 0.5f + b), P(-28.0f - 3.0f * s, 4.0f + droop * 0.4f + b),
        P(-16.0f, -2.0f + a), P(-12.0f, 3.0f + a + m->bob), up(m, -2.0f, -7.0f),
    };
    toon_poly(back, 12, CAPE, TOON_ROUND, TOON_NEW);
    const ToonPt lining[] = {
        P(-10.0f, -8.0f + a + m->bob), P(-24.0f - 4.0f * s, -12.0f + droop * 0.6f + b), P(-36.0f - 7.0f * s, -13.0f + droop + c), P(-30.0f - 6.0f * s, -9.0f + droop + b),
        P(-33.0f - 6.0f * s, -3.0f + droop + c), P(-24.0f - 3.0f * s, -6.0f + droop * 0.5f + b), P(-23.0f - 2.0f * s, 0.0f + droop * 0.4f + b), P(-15.0f, -4.0f + a),
    };
    toon_poly(lining, 8, LINING, TOON_ROUND, TOON_NEW);
}

static void hair_back(const Mood *m, float clock)
{
    static const float k_root[6][2] = { { 6.0f, -31.0f }, { 4.0f, -28.0f }, { 3.5f, -24.0f }, { 5.0f, -21.0f }, { 7.0f, -18.5f }, { 8.0f, -32.0f } };
    static const float k_tip[6][2] = { { -18.0f, -39.0f }, { -23.0f, -31.0f }, { -21.0f, -22.0f }, { -18.0f, -14.0f }, { -9.0f, -9.0f }, { -9.0f, -43.0f } };
    for (int i = 0; i < 6; i++) {
        const float wave = 3.4f * sinf(clock * 6.5f + (float)i * 1.7f), curl = 4.0f * cosf(clock * 5.0f + (float)i);
        const float hang = (1.0f - m->stream) * 7.0f, far = 1.0f + 0.3f * m->stream;
        const ToonPt root = face(m, k_root[i][0], k_root[i][1]);
        const ToonPt tip = P(root.x + (k_tip[i][0] - k_root[i][0]) * far, root.y + (k_tip[i][1] - k_root[i][1]) + wave + hang);
        const ToonPt c1 = P(root.x - 9.0f, root.y - 5.0f + wave * 0.3f), c2 = P(tip.x + 7.0f, tip.y + 6.0f + curl);
        toon_curve(root, c1, c2, tip, 3.6f, 0.7f, (i & 1) != 0 ? HAIR_DEEP : HAIR, TOON_ROUND, i == 0 ? TOON_NEW : TOON_JOIN);
    }
}

static void stocking(ToonPt knee, ToonPt ankle, float w, uint32_t light, uint32_t dark)
{
    toon_limb(knee, ankle, w, w * 0.82f, dark, TOON_ROUND, TOON_NEW);
    for (int i = 0; i < 3; i++) {
        const float a = 0.12f + 0.3f * (float)i, b = a + 0.15f;
        toon_limb(toon_mix(knee, ankle, a), toon_mix(knee, ankle, b), w * (1.0f - 0.16f * a), w * (1.0f - 0.16f * b), light, TOON_ROUND, TOON_JOIN);
    }
}

static void boot(ToonPt ankle, float flap, uint32_t colour)
{
    const ToonPt toe = P(ankle.x + 6.0f, ankle.y + 1.5f);
    toon_limb(P(ankle.x, ankle.y - 1.5f), P(ankle.x + 0.5f, ankle.y + 1.0f), 2.6f, 2.7f, colour, TOON_ROUND, TOON_NEW);
    toon_limb(P(ankle.x + 0.5f, ankle.y + 1.0f), toe, 2.6f, 2.0f, colour, TOON_ROUND, TOON_JOIN);
    toon_curve(toe, P(toe.x + 3.0f, toe.y + 0.5f), P(toe.x + 4.5f, toe.y - 3.0f + flap), P(toe.x + 1.5f, toe.y - 3.5f + flap), 1.9f, 0.6f, colour, TOON_ROUND, TOON_JOIN);
    toon_limb(P(ankle.x - 1.0f, ankle.y + 0.5f), P(ankle.x + 2.0f, ankle.y - 0.5f), 0.9f, 0.9f, GOLD, TOON_ROUND, TOON_NEW);
}

static void claw(ToonPt at, float angle, uint32_t colour)
{
    toon_ball(at, 2.3f, colour, TOON_NEW);
    for (int i = -1; i <= 1; i++) {
        const ToonPt knuckle = toon_from(at, angle + 0.55f * (float)i, 3.2f);
        toon_curve(at, knuckle, toon_from(knuckle, angle + 0.55f * (float)i + 0.9f, 1.2f), toon_from(knuckle, angle + 0.55f * (float)i + 1.3f, 1.9f), 1.0f, 0.55f, colour, TOON_ROUND, TOON_JOIN);
    }
}

/* The wand arm: raised in the near hand, in front of her, so what she is about to do is never hidden. */
static ToonPt wand_tip(const Mood *m)
{
    const ToonPt hand = toon_from(up(m, 5.0f, -13.0f), m->wand_angle, m->wand_reach);
    return toon_from(hand, m->wand_tilt, 14.0f);
}

static void wand_arm(const Mood *m, float clock)
{
    const ToonPt shoulder = up(m, 5.0f, -13.0f);
    const ToonPt hand = toon_from(shoulder, m->wand_angle, m->wand_reach);
    const ToonPt elbow = toon_from(toon_mix(shoulder, hand, 0.45f), m->wand_angle + 1.57f, 4.5f);
    toon_limb(shoulder, elbow, 3.2f, 2.6f, DRESS, TOON_ROUND, TOON_NEW);
    toon_limb(elbow, toon_mix(elbow, hand, 0.74f), 2.4f, 4.0f, DRESS, TOON_ROUND, TOON_JOIN);
    toon_gap_tip(shoulder, elbow, 3.2f);
    toon_limb(toon_mix(elbow, hand, 0.68f), toon_mix(elbow, hand, 0.8f), 4.0f, 3.5f, LINING, TOON_ROUND, TOON_NEW);
    const ToonPt tip = wand_tip(m);
    toon_curve(hand, toon_from(toon_mix(hand, tip, 0.35f), m->wand_tilt + 1.57f, 1.6f), toon_from(toon_mix(hand, tip, 0.7f), m->wand_tilt - 1.57f, 1.6f), tip, 1.3f, 0.8f, WOOD, TOON_ROUND, TOON_NEW);
    claw(hand, m->wand_angle, SKIN);
    if (m->orb > 0.0f) {
        toon_ball(tip, m->orb, ORB, TOON_NEW);
        toon_ellipse(tip, m->orb * 0.55f, m->orb * 0.55f, 0.0f, 0xe8ffd0, TOON_FLAT, TOON_JOIN);
        for (int i = 0; i < 4; i++) {                       /* motes wheeling round it */
            const float a = clock * 7.0f + (float)i * 1.5708f;
            toon_dot(toon_from(tip, a, m->orb + 3.0f), (i & 1) != 0 ? 0xffffff : ORB, TOON_NEW);
        }
    }
}

/* `fan` is how far the straw spreads (1 in the air). */
static void broom(const Mood *m, float clock, float at_y, float fan)
{
    const ToonPt neck = P(-22.0f, 6.0f + at_y);
    for (int i = 0; i < 11; i++) {
        const float spread = (float)(i - 5);
        const float flick = 1.3f * sinf(clock * 11.0f + (float)i * 2.3f) * m->stream;
        const ToonPt tip = P(-42.0f - (float)((i * 7) % 5), 6.5f + at_y + spread * 2.1f * fan + flick);
        toon_curve(neck, P(-27.0f, 6.0f + at_y + spread * 0.5f * fan), P(-33.0f, 6.0f + at_y + spread * 1.7f * fan), tip, 1.5f, 0.6f, (i % 3) == 0 ? STRAW_DEEP : STRAW, TOON_ROUND, i == 0 ? TOON_NEW : TOON_JOIN);
    }
    toon_curve(neck, P(-6.0f, 4.0f + at_y), P(14.0f, 2.5f + at_y), P(29.0f, -1.0f + at_y), 1.7f, 1.4f, WOOD, TOON_ROUND, TOON_NEW);
    toon_curve(P(29.0f, -1.0f + at_y), P(35.0f, -2.5f + at_y), P(36.5f, -8.0f + at_y), P(31.5f, -8.0f + at_y), 1.4f, 0.8f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_limb(P(-23.0f, 2.8f + at_y), P(-22.6f, 9.4f + at_y), 1.2f, 1.2f, TIE, TOON_ROUND, TOON_NEW);
    toon_limb(P(-26.5f, 2.2f + at_y), P(-26.2f, 10.2f + at_y), 0.9f, 0.9f, TIE, TOON_ROUND, TOON_NEW);
}

static void skirt(const Mood *m, float clock)
{
    const float a = 2.0f * sinf(clock * 7.5f - 0.6f), b = 2.0f * sinf(clock * 7.5f - 2.0f), s = m->stream;
    const ToonPt cloth[] = {
        up(m, -4.0f, -6.0f), up(m, 6.0f, -6.0f), P(10.0f, 1.0f + m->bob), P(6.0f, 6.0f + m->bob), P(1.0f, 3.0f + m->bob), P(-1.0f, 9.0f + a * 0.5f), P(-6.0f, 4.0f + a * 0.5f),
        P(-12.0f - 3.0f * s, 10.0f - 5.0f * s + a), P(-14.0f - 3.0f * s, 3.0f - 2.0f * s + a), P(-23.0f - 6.0f * s, 6.0f - 7.0f * s + b), P(-18.0f - 2.0f * s, -1.0f - 2.0f * s + a), P(-10.0f, -4.0f + m->bob),
    };
    toon_poly(cloth, 12, DRESS, TOON_ROUND, TOON_NEW);
    toon_limb(P(-4.0f, -2.0f + m->bob), P(-12.0f - 2.0f * s, 5.0f - 4.0f * s + a), 0.8f, 0.5f, DRESS_DEEP, TOON_FLAT, TOON_JOIN);      /* two folds */
    toon_limb(P(2.0f, -1.0f + m->bob), P(-1.0f, 6.0f + a * 0.5f), 0.8f, 0.5f, DRESS_DEEP, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(-9.0f, -0.5f + m->bob), 2.4f, 2.2f, 0.4f, BAND, TOON_ROUND, TOON_NEW);                       /* a stitched patch */
    toon_dot(P(-10.0f, -1.5f + m->bob), INK, TOON_JOIN);
    toon_dot(P(-8.0f, 0.5f + m->bob), INK, TOON_JOIN);
}

static void body(const Mood *m)
{
    toon_limb(up(m, 0.0f, -4.0f), up(m, 6.0f, -14.0f), 6.0f, 5.0f, DRESS, TOON_ROUND, TOON_NEW);
    toon_limb(up(m, -4.0f, -4.5f), up(m, 5.5f, -7.5f), 1.6f, 1.6f, INK, TOON_ROUND, TOON_NEW);                /* the belt */
    toon_ball(up(m, 3.0f, -6.8f), 2.4f, GOLD, TOON_NEW);                                                        /* a crescent buckle */
    toon_ellipse(up(m, 4.0f, -7.6f), 1.5f, 1.5f, 0.0f, INK, TOON_FLAT, TOON_JOIN);
    const ToonPt collar[] = { up(m, 1.0f, -15.0f), up(m, -4.0f, -26.0f), up(m, 3.0f, -20.0f), up(m, 8.0f, -18.0f) };
    toon_poly(collar, 4, LINING, TOON_ROUND, TOON_NEW);
    toon_limb(up(m, 6.0f, -15.0f), face(m, 9.0f, -19.0f), 2.6f, 2.4f, SKIN_DEEP, TOON_ROUND, TOON_NEW);       /* the neck */
}

static void eye(const Mood *m, ToonPt at, float rx, float ry)
{
    if (m->crossed) {
        toon_ellipse(at, rx + 0.4f, ry + 0.4f, 0.0f, TOOTH, TOON_FLAT, TOON_NEW);
        toon_limb(P(at.x - rx * 0.8f, at.y - ry * 0.8f), P(at.x + rx * 0.8f, at.y + ry * 0.8f), 0.6f, 0.6f, INK, TOON_FLAT, TOON_JOIN);
        toon_limb(P(at.x + rx * 0.8f, at.y - ry * 0.8f), P(at.x - rx * 0.8f, at.y + ry * 0.8f), 0.6f, 0.6f, INK, TOON_FLAT, TOON_JOIN);
        return;
    }
    if (m->laughing) {                                      /* squeezed shut into a happy arch */
        toon_curve(P(at.x - rx - 0.6f, at.y + 1.2f), P(at.x - rx * 0.4f, at.y - ry), P(at.x + rx * 0.4f, at.y - ry), P(at.x + rx + 0.6f, at.y + 1.2f), 0.9f, 0.9f, INK, TOON_FLAT, TOON_NEW);
        return;
    }
    toon_ellipse(at, rx + 0.7f, ry + 0.7f, 0.0f, LIP, TOON_FLAT, TOON_NEW);                                   /* the painted rim of the eye */
    toon_ellipse(at, rx, ry, 0.0f, EYE, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(at.x + rx * 0.3f, at.y + 0.2f), maxf(rx * 0.3f, 0.7f), ry * 0.6f, 0.0f, INK, TOON_FLAT, TOON_JOIN);
    toon_dot(P(at.x + rx * 0.05f, at.y - ry * 0.35f), 0xffffff, TOON_JOIN);
    if (m->lid > 0.0f) {                                    /* the heavy lid, cut on a slant by her mood */
        const float top = at.y - ry - 1.2f, edge = at.y - ry + 2.0f * ry * m->lid;
        const float tilt = m->brow * 1.4f;
        const ToonPt lid[] = { P(at.x - rx - 1.0f, top), P(at.x + rx + 1.0f, top), P(at.x + rx + 1.0f, edge + tilt), P(at.x - rx - 1.0f, edge - tilt) };
        toon_poly(lid, 4, 0x8a58c0, TOON_FLAT, TOON_JOIN);
        toon_limb(P(at.x - rx - 0.6f, edge - tilt), P(at.x + rx + 0.6f, edge + tilt), 0.55f, 0.55f, INK, TOON_FLAT, TOON_JOIN);
    }
}

static void head(const Mood *m)
{
    toon_curve(face(m, 5.0f, -25.0f), face(m, 1.0f, -25.0f), face(m, -2.0f, -28.0f), face(m, -5.0f, -33.0f), 3.0f, 0.6f, SKIN, TOON_ROUND, TOON_NEW);    /* a pointed ear */
    toon_ellipse(face(m, 13.0f, -25.0f), 10.2f, 10.6f, m->head_turn, SKIN, TOON_ROUND, TOON_NEW);
    toon_curve(face(m, 14.0f, -17.0f), face(m, 17.0f, -13.0f + 3.0f * m->mouth), face(m, 21.0f, -12.0f + 4.0f * m->mouth), face(m, 25.0f, -15.0f + 4.0f * m->mouth), 3.8f, 0.8f, SKIN, TOON_ROUND,
               TOON_JOIN);                                                                                                                              /* a long chin that curls up */
    toon_ellipse(face(m, 11.0f, -21.0f), 2.4f, 1.6f, 0.0f, 0xd584c0, TOON_FLAT, TOON_JOIN);                    /* rouge */

    /* The mouth: a wide crooked grin that opens downward. */
    const float open = m->mouth * 6.5f;
    if (m->gritted) {
        const ToonPt grit[] = { face(m, 11.0f, -21.0f), face(m, 17.0f, -18.5f), face(m, 24.0f, -19.5f), face(m, 22.0f, -14.0f), face(m, 15.0f, -14.5f) };
        toon_poly(grit, 5, LIP, TOON_FLAT, TOON_NEW);
        const ToonPt teeth[] = { face(m, 13.0f, -19.2f), face(m, 17.0f, -17.4f), face(m, 22.6f, -18.2f), face(m, 21.4f, -15.4f), face(m, 15.6f, -15.8f) };
        toon_poly(teeth, 5, TOOTH, TOON_FLAT, TOON_JOIN);
        toon_limb(face(m, 14.0f, -17.3f), face(m, 22.2f, -16.8f), 0.45f, 0.45f, INK, TOON_FLAT, TOON_JOIN);
        toon_limb(face(m, 16.6f, -17.0f), face(m, 16.4f, -16.0f), 0.45f, 0.45f, INK, TOON_FLAT, TOON_JOIN);
        toon_limb(face(m, 20.0f, -17.2f), face(m, 19.8f, -15.8f), 0.45f, 0.45f, INK, TOON_FLAT, TOON_JOIN);
    } else {
        const ToonPt mouth[] = { face(m, 10.0f, -21.0f), face(m, 14.0f, -18.6f), face(m, 19.0f, -18.0f), face(m, 25.0f, -20.0f), face(m, 23.0f, -17.4f + open * 0.7f), face(m, 19.0f, -16.6f + open),
                                 face(m, 14.0f, -17.0f + open * 0.8f) };
        toon_poly(mouth, 7, MOUTH, TOON_FLAT, TOON_NEW);
        if (m->mouth > 0.3f) {
            toon_ellipse(face(m, 18.0f, -17.6f + open * 0.82f), 3.2f, 1.4f, m->head_turn, TONGUE, TOON_FLAT, TOON_JOIN);
        }
        const ToonPt fang[] = { face(m, 15.0f, -19.0f), face(m, 18.2f, -18.4f), face(m, 16.4f, -15.4f) };     /* her one great tooth */
        toon_poly(fang, 3, TOOTH, TOON_FLAT, TOON_JOIN);
        toon_limb(face(m, 21.4f, -19.0f), face(m, 22.2f, -17.4f), 0.8f, 0.6f, TOOTH, TOON_FLAT, TOON_JOIN);
        if (m->tongue_out) {
            toon_curve(face(m, 17.0f, -16.0f), face(m, 19.0f, -12.0f), face(m, 24.0f, -11.0f), face(m, 25.0f, -14.0f), 2.4f, 1.8f, TONGUE, TOON_ROUND, TOON_NEW);
        }
    }

    eye(m, face(m, 13.5f, -27.5f), 3.2f, 3.7f);
    eye(m, face(m, 21.5f, -28.5f), 1.7f, 2.7f);
    /* Brows: thin, arched, and all her temper is in them. */
    toon_curve(face(m, 8.5f, -32.5f - m->brow * 1.0f), face(m, 11.0f, -34.5f - m->brow * 0.6f), face(m, 15.0f, -33.5f + m->brow * 1.8f), face(m, 17.6f, -31.6f + m->brow * 2.2f), 0.6f, 1.2f, INK,
               TOON_FLAT, TOON_NEW);
    toon_limb(face(m, 20.0f, -31.6f + m->brow * 2.0f), face(m, 23.8f, -32.8f - m->brow * 0.8f), 1.0f, 0.6f, INK, TOON_FLAT, TOON_JOIN);
    /* The nose: long, hooked, with its wart. */
    toon_curve(face(m, 19.0f, -25.0f), face(m, 25.0f, -26.5f), face(m, 32.0f, -23.0f), face(m, 30.0f, -18.5f), 2.6f, 1.1f, SKIN, TOON_ROUND, TOON_NEW);
    toon_ball(face(m, 26.6f, -25.0f), 1.3f, SKIN_DEEP, TOON_NEW);
    /* A lock down the side of the face. */
    toon_curve(face(m, 7.0f, -33.0f), face(m, 0.0f, -28.0f), face(m, 7.0f, -20.0f), face(m, 0.0f, -14.0f), 3.0f, 0.7f, HAIR, TOON_ROUND, TOON_NEW);
}

static void crown(const Mood *m, float clock)
{
    const float sway = 2.0f * sinf(clock * 4.0f) + (m->stream - 0.45f) * -5.0f;
    toon_ellipse(hat(m, 10.0f, -33.0f), 15.0f, 3.4f, -0.13f + m->head_turn, HAT, TOON_ROUND, TOON_NEW);
    const ToonPt cone[] = { hat(m, 1.0f, -33.5f), hat(m, 20.0f, -35.5f), hat(m, 15.0f, -43.0f), hat(m, 13.5f, -50.0f), hat(m, 8.0f, -55.0f), hat(m, 2.0f, -53.0f), hat(m, 6.0f, -49.0f),
                            hat(m, 4.0f, -41.0f) };
    toon_poly(cone, 8, HAT, TOON_ROUND, TOON_JOIN);
    toon_curve(hat(m, 7.0f, -53.0f), hat(m, 0.0f, -58.0f), hat(m, -8.0f, -55.0f + sway * 0.5f), hat(m, -8.0f, -47.0f + sway), 2.6f, 0.7f, HAT, TOON_ROUND, TOON_JOIN);  /* the tip flops behind */
    toon_limb(hat(m, 2.6f, -36.0f), hat(m, 18.4f, -37.8f), 2.1f, 2.1f, BAND, TOON_ROUND, TOON_NEW);
    const ToonPt buckle[] = { hat(m, 9.5f, -40.0f), hat(m, 14.5f, -40.6f), hat(m, 15.0f, -35.0f), hat(m, 10.0f, -34.4f) };
    toon_poly(buckle, 4, GOLD, TOON_ROUND, TOON_NEW);
    const ToonPt hole[] = { hat(m, 11.2f, -38.4f), hat(m, 13.0f, -38.6f), hat(m, 13.2f, -36.4f), hat(m, 11.4f, -36.2f) };
    toon_poly(hole, 4, BAND, TOON_FLAT, TOON_NEW);
    toon_dot(hat(m, 9.0f, -46.0f), GOLD, TOON_NEW);                                     /* a little star stitched on */
    toon_dot(hat(m, 8.0f, -46.0f), GOLD, TOON_JOIN);
    toon_dot(hat(m, 10.0f, -46.0f), GOLD, TOON_JOIN);
    toon_dot(hat(m, 9.0f, -47.0f), GOLD, TOON_JOIN);
    toon_dot(hat(m, 9.0f, -45.0f), GOLD, TOON_JOIN);
}

static void broom_arm(const Mood *m, bool far)
{
    const uint32_t cloth = far ? DRESS_DEEP : DRESS;
    const ToonPt shoulder = up(m, far ? 6.0f : 3.0f, -13.0f), elbow = up(m, far ? 13.0f : 8.0f, -5.0f), hand = P(far ? 23.0f : 18.0f, (far ? -0.5f : 0.5f) + m->bob);
    toon_limb(shoulder, elbow, 3.4f, 2.6f, cloth, TOON_ROUND, TOON_NEW);
    toon_limb(elbow, toon_mix(elbow, hand, 0.72f), 2.4f, 4.0f, cloth, TOON_ROUND, TOON_JOIN);
    if (!far) {
        toon_gap_tip(shoulder, elbow, 3.4f);                     /* (the far one joins her behind the body) */
    }
    toon_limb(toon_mix(elbow, hand, 0.68f), toon_mix(elbow, hand, 0.8f), 4.1f, 3.6f, far ? CAPE : LINING, TOON_ROUND, TOON_NEW);        /* the cuff */
    claw(hand, 0.7f, far ? SKIN_DEEP : SKIN);
}

/* Sprawled on the floor: sitting slumped, legs out, propped on one arm, the hat slipped over one brow, the broom lying in front. */
static void fallen(const Mood *mood, float clock)
{
    Mood m = *mood;
    const ToonPt puddle[] = { P(-34.0f, 0.0f), P(-24.0f, -5.0f), P(-12.0f, -10.0f), P(8.0f, -9.0f), P(18.0f, -3.0f), P(24.0f, 0.0f) };
    toon_poly(puddle, 6, CAPE, TOON_ROUND, TOON_NEW);                                                  /* her cape pooled round her */
    const ToonPt edge[] = { P(-30.0f, 0.0f), P(-22.0f, -4.0f), P(-14.0f, -3.0f), P(-8.0f, 0.0f) };
    toon_poly(edge, 4, LINING, TOON_ROUND, TOON_NEW);
    broom(&m, clock, -13.0f, 0.35f);
    m.bob = -8.0f;              /* sat up: the upper half rides high over the lap */
    m.lean = -2.0f;
    hair_back(&m, clock);
    stocking(P(14.0f, -7.0f), P(28.0f, -4.0f), 2.2f, SOCK_DARK, SOCK_DARK);
    boot(P(29.0f, -5.0f), 0.0f, BOOT);
    const ToonPt lap[] = { P(-10.0f, -12.0f), P(4.0f, -13.0f), P(15.0f, -8.0f), P(13.0f, -2.0f), P(8.0f, 0.0f), P(5.0f, -3.0f), P(0.0f, 0.0f), P(-8.0f, -3.0f), P(-14.0f, 0.0f) };
    toon_poly(lap, 9, DRESS, TOON_ROUND, TOON_NEW);
    toon_limb(P(-1.0f, -5.0f), up(&m, 4.0f, -13.0f), 6.5f, 5.0f, DRESS, TOON_ROUND, TOON_NEW);
    toon_limb(P(-5.0f, -7.0f), P(7.0f, -9.0f), 1.6f, 1.6f, INK, TOON_ROUND, TOON_NEW);                      /* the belt */
    toon_limb(up(&m, 4.0f, -15.0f), face(&m, 9.0f, -19.0f), 2.6f, 2.4f, SKIN_DEEP, TOON_ROUND, TOON_NEW);
    head(&m);
    Mood askew = m;
    askew.head_turn += 0.34f;                                                                            /* the hat has slid */
    askew.stream = 0.0f;
    crown(&askew, clock * 0.4f);
    toon_limb(P(3.0f, -5.0f), P(14.0f, -4.0f), 4.0f, 3.0f, DRESS, TOON_ROUND, TOON_NEW);
    toon_gap_tip(P(3.0f, -5.0f), P(14.0f, -4.0f), 4.0f);
    stocking(P(14.0f, -4.0f), P(29.0f, -2.0f), 2.6f, SOCK_LIGHT, SOCK_DARK);
    boot(P(30.0f, -3.0f), 1.0f, BOOT);
    toon_limb(up(&m, 0.0f, -13.0f), P(-11.0f, -10.0f), 3.2f, 2.4f, DRESS, TOON_ROUND, TOON_NEW);             /* the arm that props her up */
    toon_limb(P(-11.0f, -10.0f), P(-14.0f, -2.0f), 2.4f, 2.6f, DRESS, TOON_ROUND, TOON_JOIN);
    toon_gap_tip(up(&m, 0.0f, -13.0f), P(-11.0f, -10.0f), 3.2f);
    claw(P(-15.0f, -2.0f), 2.9f, SKIN);
}

/* A swoop tips her into the dive and draws her out long. */
static ToonStance dived(const WitchRig *witch, ToonStance stance)
{
    if (witch->act == WITCH_ACT_SWOOP) {
        const float in = ease(witch->t / 0.2f);
        stance.turn += 0.3f * in;
        stance.stretch *= 1.0f - 0.1f * in;
    }
    return stance;
}

void draw_witch_rig(SDL_Renderer *renderer, const WitchRig *witch, int x, int y, ToonStance stance)
{
    const Mood m = mood_of(witch);
    if (stance.scale > 1.0f || fabsf(stance.turn) > UPRIGHT) {
        toon_begin((int)ceilf(REACH * stance.scale), 0.0f, dived(witch, stance));
    } else {
        toon_begin(RADIUS, RISE, dived(witch, stance));
    }
    if (witch->act == WITCH_ACT_FALLEN) {
        fallen(&m, witch->clock);
    } else {
        cape(&m, witch->clock);
        hair_back(&m, witch->clock);
        const ToonPt far_knee = P(9.0f, 1.0f + m.bob), far_ankle = P(9.0f - 2.0f * m.stream, 11.0f + m.bob - 3.0f * m.stream);
        toon_limb(P(1.0f, -1.0f + m.bob), far_knee, 3.0f, 2.3f, DRESS_DEEP, TOON_ROUND, TOON_NEW);
        stocking(far_knee, far_ankle, 2.0f, SOCK_DARK, SOCK_DARK);
        boot(P(far_ankle.x, far_ankle.y + 1.0f), 0.4f * sinf(witch->clock * 5.0f), SOCK_DARK);
        const bool wields = witch->act == WITCH_ACT_CAST || witch->act == WITCH_ACT_HURL || witch->act == WITCH_ACT_GLARE;
        if (wields) {
            broom_arm(&m, true);                        /* the far hand holds on while the near one works the wand */
        }
        broom(&m, witch->clock, m.bob, 1.0f);
        skirt(&m, witch->clock);
        body(&m);
        const ToonPt knee = P(13.0f, 2.0f + m.bob), ankle = P(15.0f - 3.0f * m.stream, 13.0f + m.bob - 4.0f * m.stream + 0.8f * sinf(witch->clock * 4.0f));
        toon_limb(P(3.0f, -1.0f + m.bob), knee, 3.6f, 2.8f, DRESS, TOON_ROUND, TOON_NEW);
        toon_gap_tip(P(3.0f, -1.0f + m.bob), knee, 3.6f);
        stocking(knee, ankle, 2.5f, SOCK_LIGHT, SOCK_DARK);
        boot(P(ankle.x, ankle.y + 1.0f), 0.8f * sinf(witch->clock * 5.0f + 1.0f), BOOT);
        head(&m);
        crown(&m, witch->clock);
        if (wields) {
            wand_arm(&m, witch->clock);
        } else {
            broom_arm(&m, false);
        }
    }
    toon_end(renderer, x, y, OUTLINE, RIM);
}
