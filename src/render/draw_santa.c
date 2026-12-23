/*
 * draw_santa.[ch] - See draw_santa.h. His parts are painted pixel by pixel (santa_art.h) and put together back to front: the far arm, the legs, the coat, the near arm, then his head.
 * The head goes on last so that no gesture can ever cross his face. He is three-quarters on, facing right: the side NEAR us is then on the left (behind the way he faces) and the far side on
 * the right. Head, coat, arms and legs must all agree on that (the user, 2026-12-23: "his head is towards the left, but his body and belly are towards the right").
 */
#include "render/draw_santa.h"

#include <math.h>
#include <stdbool.h>

#include "core/mathutil.h"
#include "render/santa_art.h"

#define OUTLINE 0x1c0c18
#define RADIUS 44
#define RISE 25.0f

#define SLEEVE 0xe22b30
#define SLEEVE_FAR 0xac1a2c

#define HEAD_UP (-2.0f)         /* the head's parts were painted this far low */
#define SIT_SINK 5.0f           /* how far down he is, sitting */
#define SHOULDER_X 9.5f
#define SHOULDER_Y (-21.0f)

#define P(x, y) toon_pt((x), (y))

typedef enum Legs { LEGS_STAND, LEGS_PASS, LEGS_REACH_NEAR, LEGS_REACH_FAR, LEGS_SIT, LEGS_NONE } Legs;

typedef struct Mood {
    float sink;             /* how far the upper body has come down */
    float nod;              /* px the head hangs below its place */
    float beard_swing;      /* px the beard has swung back */
    SantaPart eyes, brows, mouth;
    ToonPt near_hand, far_hand;
    SantaPart near_glove, far_glove;
    Legs legs;
    bool hands_in;          /* both hands on his front: the far one goes over the coat too */
} Mood;

static float ease(float t)
{
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static Mood mood_of(const SantaRig *s)
{
    const float c = s->clock;
    const bool blink = fmodf(c, 3.4f) > 3.25f;
    Mood m = { .eyes = blink ? SANTA_EYES_SHUT : SANTA_EYES_OPEN, .brows = SANTA_BROWS_CALM, .mouth = SANTA_MOUTH_SMILE,
               .near_hand = { -19.0f, -15.0f }, .far_hand = { 18.0f, -15.0f }, .near_glove = SANTA_GLOVE_OPEN, .far_glove = SANTA_GLOVE_OPEN, .legs = LEGS_STAND };
    switch (s->act) {
    case SANTA_ACT_WEARY:                   /* fast asleep where he sits, hands clasped under his beard */
        m.legs = LEGS_SIT;
        m.sink = SIT_SINK + (sinf(c * 1.6f) > 0.4f ? 1.0f : 0.0f);
        m.nod = 2.0f;
        m.eyes = SANTA_EYES_SHUT;
        m.brows = SANTA_BROWS_LOW;
        m.mouth = SANTA_MOUTH_SMALL;
        m.near_hand = P(-3.0f, -10.0f);
        m.far_hand = P(3.0f, -10.0f);
        m.near_glove = m.far_glove = SANTA_GLOVE_FIST;
        m.hands_in = true;
        break;
    case SANTA_ACT_WAKE: {
        const float up = ease(s->t / 0.25f);
        m.legs = LEGS_SIT;
        m.sink = SIT_SINK - 2.0f * up;
        m.nod = 2.0f - 3.0f * up;
        m.eyes = SANTA_EYES_WIDE;
        m.brows = SANTA_BROWS_RAISED;
        m.mouth = SANTA_MOUTH_OPEN;
        m.near_hand = P(-19.0f, -10.0f - 12.0f * up);
        m.far_hand = P(19.0f, -10.0f - 12.0f * up);
        m.near_glove = m.far_glove = SANTA_GLOVE_WAVE;
        break;
    }
    case SANTA_ACT_TALK: {
        const float wave = sinf(c * 4.2f), chat = sinf(c * 11.0f);
        m.mouth = chat > 0.45f ? SANTA_MOUTH_OPEN : chat < -0.45f ? SANTA_MOUTH_SMALL : SANTA_MOUTH_SMILE;
        m.near_hand = P(-19.0f - wave, -20.0f - 3.0f * wave);
        break;
    }
    case SANTA_ACT_WARN:
        m.brows = SANTA_BROWS_KNIT;
        m.mouth = sinf(c * 9.0f) > 0.0f ? SANTA_MOUTH_OPEN : SANTA_MOUTH_SMALL;
        m.near_hand = P(-19.0f, -30.0f + sinf(c * 8.0f));
        m.near_glove = SANTA_GLOVE_POINT;
        break;
    case SANTA_ACT_JOLLY: {                 /* ho ho ho: hands on his belly, and all of him bounces */
        const float ho = fabsf(sinf(c * 8.0f));
        m.eyes = SANTA_EYES_MERRY;
        m.brows = SANTA_BROWS_RAISED;
        m.mouth = ho > 0.4f ? SANTA_MOUTH_LAUGH : SANTA_MOUTH_OPEN;
        m.sink = -2.0f * ho;
        m.near_hand = P(-10.0f, -13.0f - ho);
        m.far_hand = P(10.0f, -13.0f - ho);
        m.near_glove = m.far_glove = SANTA_GLOVE_FIST;
        m.hands_in = true;
        break;
    }
    case SANTA_ACT_RUN: {
        const float stride = sinf(c * 13.0f);
        m.legs = stride > 0.4f ? LEGS_REACH_NEAR : stride < -0.4f ? LEGS_REACH_FAR : LEGS_PASS;
        m.sink = fabsf(cosf(c * 13.0f)) > 0.7f ? -1.0f : 0.0f;
        m.beard_swing = 1.0f + fabsf(stride);
        m.mouth = SANTA_MOUTH_OPEN;
        m.near_hand = P(-14.0f - 6.0f * stride, -15.0f - 3.0f * fabsf(stride));
        m.far_hand = P(14.0f - 6.0f * stride, -15.0f - 3.0f * fabsf(stride));
        m.near_glove = m.far_glove = SANTA_GLOVE_FIST;
        break;
    }
    case SANTA_ACT_WAVE:
        m.eyes = SANTA_EYES_MERRY;
        m.brows = SANTA_BROWS_RAISED;
        m.mouth = SANTA_MOUTH_OPEN;
        m.near_hand = P(-20.0f - 3.0f * sinf(c * 9.0f), -37.0f);
        m.near_glove = SANTA_GLOVE_WAVE;
        break;
    case SANTA_ACT_REINS: {
        const bool merry = fmodf(c, 4.0f) > 2.4f;
        const float jog = sinf(c * 5.0f);
        m.legs = LEGS_NONE;
        m.eyes = merry ? SANTA_EYES_MERRY : m.eyes;
        m.mouth = merry ? SANTA_MOUTH_LAUGH : SANTA_MOUTH_SMILE;
        m.beard_swing = 1.0f + sinf(c * 7.0f);
        m.near_hand = P(6.0f, -11.0f + jog);                /* bent across his front: the reins go on ahead */
        m.far_hand = P(22.0f, -18.0f + jog);
        m.near_glove = m.far_glove = SANTA_GLOVE_FIST;
        break;
    }
    case SANTA_ACT_STAND:
    case SANTA_ACT_COUNT:
    default:
        break;
    }
    return m;
}

static void part(SantaPart which, float x, float y, int group)
{
    toon_stamp(santa_art(which), P(x, y), false, group);
}

/* A sleeve from the shoulder to the hand, its fur cuff and its white glove. */
static void arm(const Mood *m, bool near)
{
    const float side = near ? -1.0f : 1.0f;                 /* the near shoulder is on the left of a figure facing right */
    const ToonPt hand = near ? m->near_hand : m->far_hand;
    const uint32_t cloth = near ? SLEEVE : SLEEVE_FAR;
    const ToonPt shoulder = P(SHOULDER_X * side, SHOULDER_Y + m->sink);
    const ToonPt elbow = P((shoulder.x + hand.x) / 2.0f + 1.5f * side, (shoulder.y + hand.y) / 2.0f + 2.0f);
    toon_limb(shoulder, elbow, 4.3f, 3.6f, cloth, TOON_FLAT, TOON_NEW);
    toon_limb(elbow, hand, 3.6f, 3.2f, cloth, TOON_FLAT, TOON_JOIN);
    part(SANTA_CUFF, elbow.x + (hand.x - elbow.x) * 0.62f, elbow.y + (hand.y - elbow.y) * 0.62f, TOON_NEW);
    toon_stamp(santa_art(near ? m->near_glove : m->far_glove), hand, hand.x < 0.0f, TOON_NEW);        /* its thumb toward his middle */
}

/* One leg standing: the trouser and the boot, `x` from his middle and `lift` off the floor. */
static void leg(SantaPart thigh, float x, float lift)
{
    part(thigh, x, -lift, TOON_NEW);
    part(SANTA_BOOT, x, -lift, TOON_NEW);
}

/* One leg out in front of him as he sits, its sole toward us. */
static void sitting_leg(SantaPart thigh, bool far_one)
{
    toon_stamp(santa_art(thigh), P(0.0f, 0.0f), far_one, TOON_NEW);
    toon_stamp(santa_art(SANTA_SIT_CUFF), P(0.0f, 0.0f), far_one, TOON_NEW);
    toon_stamp(santa_art(SANTA_SOLE), P(0.0f, 0.0f), far_one, TOON_NEW);
}

static void legs(Legs how)
{
    switch (how) {
    case LEGS_STAND:
        leg(SANTA_THIGH_FAR, 6.0f, 0.0f);
        leg(SANTA_THIGH, -5.0f, 0.0f);
        break;
    case LEGS_PASS:
        leg(SANTA_THIGH_FAR, 3.0f, 0.0f);
        leg(SANTA_THIGH, -2.0f, 0.0f);
        break;
    case LEGS_REACH_NEAR:
        leg(SANTA_THIGH_FAR, -8.0f, 3.0f);
        leg(SANTA_THIGH, 9.0f, 0.0f);
        break;
    case LEGS_REACH_FAR:
        leg(SANTA_THIGH_FAR, 9.0f, 0.0f);
        leg(SANTA_THIGH, -7.0f, 3.0f);
        break;
    case LEGS_SIT:
    case LEGS_NONE:
    default:
        break;
    }
}

/* His head, hat and all, `down` px from where it stands. It is no limb: everything on it keeps its ink (TOON_FEATURE), the spectacled look, the moustache
 * and the nose as they are. */
static void head(const Mood *m, float down, float bob)
{
    part(SANTA_HAIR, 0.0f, down, TOON_FEATURE);
    part(SANTA_FACE, 0.0f, down, TOON_FEATURE);
    part(m->brows, 0.0f, down, TOON_JOIN);
    part(m->eyes, 0.0f, down, TOON_JOIN);
    part(SANTA_EAR, 0.0f, down, TOON_FEATURE);
    part(SANTA_BEARD, -m->beard_swing, down, TOON_FEATURE);
    part(m->mouth, 0.0f, down, TOON_JOIN);
    part(SANTA_MOUSTACHE, 0.0f, down, TOON_FEATURE);
    part(SANTA_NOSE, 0.0f, down, TOON_FEATURE);
    part(SANTA_CAP, 0.0f, down, TOON_FEATURE);
    part(SANTA_BRIM, 0.0f, down, TOON_FEATURE);
    part(SANTA_POM, -m->beard_swing, down + bob, TOON_FEATURE);
}

void draw_santa(SDL_Renderer *renderer, const SantaRig *santa, int x, int y, ToonStance stance)
{
    const Mood m = mood_of(santa);
    const float breath = sinf(santa->clock * 2.6f) > 0.7f ? 1.0f : 0.0f;
    const float body = roundf(m.sink);
    toon_begin(RADIUS, RISE, stance);
    if (!m.hands_in) {
        arm(&m, false);
    }
    legs(m.legs);
    part(SANTA_COAT, 0.0f, body, TOON_NEW);
    part(SANTA_HEM, 0.0f, m.legs == LEGS_SIT ? body - 1.0f : body, TOON_FEATURE);                  /* clothing, no limb */
    if (m.legs == LEGS_SIT) {
        sitting_leg(SANTA_SIT_THIGH_FAR, false);
        sitting_leg(SANTA_SIT_THIGH, true);
    }
    if (m.hands_in) {
        arm(&m, false);
    }
    arm(&m, true);
    head(&m, body + roundf(m.nod) + breath + HEAD_UP, sinf(santa->clock * 3.1f) > 0.5f ? 1.0f : 0.0f);
    /* He stands on the floor with no line of ink under him. */
    const SDL_Rect above = { x - RADIUS - 2, y - 3 * RADIUS, 2 * RADIUS + 5, 3 * RADIUS };
    SDL_RenderSetClipRect(renderer, &above);
    toon_end_body(renderer, x, y, OUTLINE, 0);
    SDL_RenderSetClipRect(renderer, NULL);
}
