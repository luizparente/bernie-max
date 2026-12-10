/*
 * draw_sealions.[ch] - Glimmer Lake's evil sealions (see draw_sealions.h).
 */
#include "render/draw_sealions.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/thin_ice.h"

#define OUTLINE     0x141019
#define FUR_SHEEN   0xa08a7e       /* the wet gleam along the back */
#define FUR_LIT     0x7d675c
#define FUR_MID     0x5b4741
#define FUR_DARK    0x41312f
#define FUR_DEEP    0x2c2226
#define BELLY       0xa88f7c
#define BELLY_LIT   0xc7ae98
#define FLIPPER     0x3a2c2c
#define FLIPPER_LIT 0x6d564f
#define FLIPPER_FAR 0x2a2024
#define EAR         0x2a1c1e
#define EYE_RING    0x120a0e
#define EYE_RED     0xff3a2a
#define EYE_HOT     0xffd9a0
#define EYE_GLINT   0xffffff
#define BROW        0x1e1216
#define MOUTH       0x7a1f2a
#define TONGUE      0xd2566a
#define TOOTH       0xfff6e4
#define WHISKER     0xf4ecde
#define SCAR        0xcfa088
#define NOSE        0x120c10
#define NOSE_GLOSS  0x6a5a60

#define SEALION_REACH_UP    70       /* px the picture may reach above its feet, left/right of its middle and below them when tilted */
#define SEALION_REACH_SIDE  60
#define SEALION_REACH_DOWN  26
#define NO_COLOUR   (-1)
#define DEG         0.017453293f
#define PIVOT_Y     (-12.0f)       /* the body's middle, which it turns about in the air */

typedef struct Pt {
    float x, y;
} Pt;

typedef struct Look {
    SealionPose pose;
    float cs, sn;
    int dir;
    bool asleep;
    /* The skeleton, in the picture's own frame (feet on y = 0, facing right): */
    Pt chest;           /* where the torso ends and the neck begins */
    Pt neck;            /* the head's middle */
    Pt shoulder;
    Pt hand;            /* the near front flipper's paddle */
    Pt far_hand;
    float bob;
} Look;

static float seg_dist(Pt p, Pt a, Pt b, float *t_out)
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

/* A capsule of radius r0 at a to r1 at b: how far outside it p is (<= 0: inside), where along it, and which side of the axis (-1 top .. +1 bottom, in radii). */
static float capsule(Pt p, Pt a, Pt b, float r0, float r1, float *t_out, float *side)
{
    float t;
    const float d = seg_dist(p, a, b, &t);
    const float r = r0 + (r1 - r0) * t;
    if (t_out != NULL) {
        *t_out = t;
    }
    if (side != NULL) {
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float len = hypotf(dx, dy);
        *side = len > 0.0f ? ((p.x - a.x) * dy - (p.y - a.y) * dx) / (len * r) * -1.0f : 0.0f;   /* up on screen is negative: top = -1 */
    }
    return d - r;
}

static float ellipse_d(Pt p, float cx, float cy, float rx, float ry)
{
    const float dx = (p.x - cx) / rx;
    const float dy = (p.y - cy) / ry;
    return (sqrtf(dx * dx + dy * dy) - 1.0f) * fminf(rx, ry);
}

static uint32_t fur(Pt p, float side, int tone)
{
    /* A sleek wet coat: a gleam along the back, then the body's tone, darker under it; a few 2 x 2 clumps a shade off. */
    const uint32_t n = hash2((int)floorf(p.x / 2.0f), (int)floorf(p.y / 2.0f), 0x5ea1u);
    int level = side < -0.72f ? 0 : (side < -0.3f ? 1 : (side < 0.3f ? 2 : 3));
    level += tone;
    if (n % 9u == 0) {
        level += 1;
    } else if (n % 13u == 0) {
        level -= 1;
    }
    static const uint32_t k_fur[5] = { FUR_SHEEN, FUR_LIT, FUR_MID, FUR_DARK, FUR_DEEP };
    return k_fur[level < 0 ? 0 : (level > 4 ? 4 : level)];
}

/* A broad paddle of a flipper: a leaf from `root` out to `tip`, `width` across at its widest, lit on its upper edge. */
static float paddle(Pt p, Pt root, Pt tip, float width, float *side)
{
    float t;
    const float d = seg_dist(p, root, tip, &t);
    const float r = width * (t < 0.55f ? 0.45f + t * 1.0f : 1.0f - (t - 0.55f) * 1.5f);
    if (side != NULL) {
        *side = (p.y - (root.y + (tip.y - root.y) * t)) / (r > 0.3f ? r : 0.3f);
    }
    return d - r;
}

/*
 * The colour of the picture at p, or NO_COLOUR. Parts are tried front to back and the first that has p inside gives the colour; the outline
 * (`outline` true) is the nearest rim within a pixel of any part.
 *
 * A sea lion (2026-12-10, the user hated the first: "horrible, WAY better"): a long sleek torso, tapering to the hind flippers, a slender
 * neck held up in an arc, a small head with a long dog-like muzzle, a bump on the brow, a small curled ear flap, big eyes, long whiskers, and
 * broad paddle flippers. Dark wet brown-grey with a gleam along the back; the red eyes and the fangs make it evil.
 */
static int colour_at(const Look *look, Pt p, bool outline)
{
    const SealionPose *pose = &look->pose;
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

    const Pt head = { look->neck.x + pose->shake * 1.5f, look->neck.y };
    float t;
    float side;
    float d;

    /* The near front flipper: the arm from the shoulder and a broad paddle laid on the ground. */
    d = capsule(p, (Pt){ look->shoulder.x, look->shoulder.y - 1.0f }, look->hand, 3.8f, 2.2f, &t, &side);
    TRY(d, side < 0.2f ? FLIPPER_LIT : FLIPPER);
    d = paddle(p, look->hand, (Pt){ look->hand.x + 8.0f, look->hand.y + 0.2f }, 2.3f, &side);
    TRY(d, side < -0.2f ? FLIPPER_LIT : FLIPPER);

    /* The face, front to back: eye, brow, nose, whiskers, fangs, jaw, muzzle, head, brow bump, ear. */
    const float jaw = pose->jaw;
    const Pt eye = { head.x + 3.6f, head.y - 1.3f };
    if (look->asleep) {
        TRY(seg_dist(p, (Pt){ eye.x - 1.3f, eye.y }, (Pt){ eye.x + 1.6f, eye.y + 0.3f }, NULL) - 0.55f, EYE_RING);   /* shut */
    } else {
        TRY(hypotf(p.x - (eye.x + 0.4f), p.y - (eye.y - 0.5f)) - 0.45f, EYE_GLINT);
        TRY(hypotf(p.x - eye.x, p.y - eye.y) - 1.05f, jaw > 0.5f ? EYE_HOT : EYE_RED);
        TRY(hypotf(p.x - eye.x, p.y - eye.y) - 1.95f, EYE_RING);
    }
    TRY(seg_dist(p, (Pt){ eye.x - 2.4f, eye.y - 3.2f }, (Pt){ eye.x + 2.6f, eye.y - 1.5f }, NULL) - 0.7f, BROW);       /* a scowl */
    TRY(hypotf(p.x - (head.x + 11.2f), p.y - (head.y + 1.2f)) - 1.55f, NOSE);
    TRY(hypotf(p.x - (head.x + 10.7f), p.y - (head.y + 0.5f)) - 0.55f, NOSE_GLOSS);
    for (int w = 0; w < 3; w++) {                                    /* long whiskers fanning forward and down */
        const float fan = (float)w - 1.0f;
        TRY(seg_dist(p, (Pt){ head.x + 8.2f, head.y + 2.4f }, (Pt){ head.x + 16.0f, head.y + 2.4f + fan * 2.6f + 0.8f }, NULL) - 0.28f, WHISKER);
    }
    TRY(seg_dist(p, (Pt){ eye.x + 1.2f, eye.y - 0.4f }, (Pt){ eye.x + 3.8f, eye.y + 2.0f }, NULL) - 0.3f, SCAR);        /* an old scar */
    if (jaw > 0.25f) {                                               /* fangs and the open mouth */
        TRY(seg_dist(p, (Pt){ head.x + 9.6f, head.y + 2.4f }, (Pt){ head.x + 9.6f, head.y + 4.2f + jaw }, NULL) - 0.55f, TOOTH);
        TRY(seg_dist(p, (Pt){ head.x + 6.6f, head.y + 2.6f }, (Pt){ head.x + 6.6f, head.y + 4.0f + jaw }, NULL) - 0.5f, TOOTH);
        const Pt hinge = { head.x + 3.4f, head.y + 2.6f };
        const Pt lower_tip = { head.x + 10.0f, head.y + 3.6f + 5.0f * jaw };
        TRY(capsule(p, (Pt){ hinge.x, hinge.y - 1.0f }, (Pt){ lower_tip.x - 1.0f, lower_tip.y - 1.4f }, 1.8f, 1.3f, NULL, NULL),
            p.y > (hinge.y + lower_tip.y) / 2.0f + 0.5f ? TONGUE : MOUTH);
        TRY(capsule(p, hinge, lower_tip, 1.9f, 1.3f, &t, &side), side < 0.0f ? FUR_LIT : FUR_DARK);                     /* the lower jaw */
    } else {
        TRY(capsule(p, (Pt){ head.x + 3.4f, head.y + 2.6f }, (Pt){ head.x + 10.0f, head.y + 3.2f }, 1.8f, 1.3f, &t, &side), BELLY);
    }
    TRY(capsule(p, (Pt){ head.x + 3.0f, head.y + 0.2f }, (Pt){ head.x + 10.6f, head.y + 1.4f }, 3.3f, 1.9f, &t, &side), fur(p, side * 0.9f, 0));   /* the long muzzle */
    TRY(ellipse_d(p, head.x + 0.8f, head.y - 0.6f, 4.9f, 4.4f), fur(p, (p.y - (head.y - 0.6f)) / 4.4f, 0));                       /* the skull */
    TRY(hypotf(p.x - (head.x + 0.2f), p.y - (head.y - 4.2f)) - 2.2f, FUR_SHEEN);                                                  /* the domed brow */
    TRY(capsule(p, (Pt){ head.x - 2.0f, head.y - 2.2f }, (Pt){ head.x - 3.4f, head.y - 4.0f }, 1.1f, 0.5f, NULL, NULL), EAR);     /* a little curled ear flap */

    /* The neck: slender, held up in an arc from the chest. */
    const Pt mid = { (look->chest.x + head.x) * 0.5f + 1.2f, (look->chest.y + head.y) * 0.5f + 1.0f };
    d = capsule(p, look->chest, mid, 6.4f, 4.6f, &t, &side);
    TRY(d, fur(p, side, 0));
    d = capsule(p, mid, (Pt){ head.x - 0.4f, head.y + 2.2f }, 4.6f, 3.4f, &t, &side);
    TRY(d, fur(p, side, 0));
    /* The torso: a long sleek spindle from the rump to the chest, swelling with a breath. */
    const float swell = 0.7f * pose->breathe;
    const Pt rear = { -15.0f, -6.0f + look->bob * 0.4f };
    const Pt belly = { -1.0f, -8.0f + look->bob * 0.2f };
    d = capsule(p, rear, belly, 3.2f, 7.4f + swell, &t, &side);
    TRY(d, side > 0.55f && t > 0.3f ? BELLY : fur(p, side, 0));
    d = capsule(p, belly, look->chest, 7.4f + swell, 8.2f + swell, &t, &side);
    TRY(d, side > 0.5f ? (side > 0.8f ? BELLY_LIT : BELLY) : fur(p, side, 0));
    /* The far front flipper, behind the body, in shade. */
    d = capsule(p, (Pt){ look->shoulder.x - 4.0f, look->shoulder.y }, look->far_hand, 2.8f, 1.9f, &t, &side);
    TRY(d, FLIPPER_FAR);
    d = paddle(p, look->far_hand, (Pt){ look->far_hand.x + 7.0f, look->far_hand.y + 0.2f }, 2.0f, NULL);
    TRY(d, FLIPPER_FAR);
    /* The hind flippers: two flat fans trailing behind from the rump. */
    d = paddle(p, (Pt){ -15.0f, -5.4f }, (Pt){ -25.5f, -3.6f - pose->waddle * 0.8f }, 3.0f, &side);
    TRY(d, side < 0.0f ? FLIPPER_LIT : FLIPPER);
    d = paddle(p, (Pt){ -15.0f, -3.8f }, (Pt){ -24.0f, -0.9f }, 2.5f, NULL);
    TRY(d, FLIPPER);
#undef TRY
    return outline ? (colour == NO_COLOUR ? NO_COLOUR : OUTLINE) : colour;
}

static Pt to_picture(const Look *look, float sx, float sy)
{
    const float qx = sx * (float)look->dir;
    const float qy = sy - PIVOT_Y;
    return (Pt){ qx * look->cs + qy * look->sn, -qx * look->sn + qy * look->cs + PIVOT_Y };
}

static Look make_look(const Sealion *sealion)
{
    Look look;
    look.pose = sealion_pose(sealion);
    look.dir = sealion->facing;
    const float tilt = look.pose.tilt * DEG;
    look.cs = cosf(tilt);
    look.sn = sinf(tilt);
    const SealionPose *pose = &look.pose;
    look.asleep = sealion->phase == SEALION_ASLEEP;
    look.bob = fabsf(pose->waddle) * 1.4f * (pose->rise > 0.3f ? 1.0f : 0.0f);
    look.chest = (Pt){ 8.0f - 2.0f * pose->rise, -8.0f - 13.0f * pose->rise - look.bob };      /* heaved up on stiff front flippers */
    look.neck = (Pt){ look.chest.x + 4.0f + 5.0f * pose->head_lift, look.chest.y - 4.0f - 15.0f * pose->head_lift - 5.0f * pose->rise };
    look.shoulder = (Pt){ look.chest.x - 1.0f, look.chest.y + 4.0f };
    const float planted = look.chest.y + 11.0f;
    look.hand = (Pt){ look.shoulder.x + 5.5f + 5.0f * pose->waddle, -2.2f };
    (void)planted;
    look.far_hand = (Pt){ look.shoulder.x - 8.0f - 4.0f * pose->waddle, -1.2f };
    if (sealion->phase == SEALION_BREACH) {            /* flung out of the water: the flippers thrown wide */
        look.hand = (Pt){ look.shoulder.x + 7.0f, look.shoulder.y + 4.0f };
        look.far_hand = (Pt){ look.shoulder.x - 10.0f, look.shoulder.y + 5.0f };
    }
    return look;
}

static void paint_sealion(SDL_Renderer *renderer, const Look *look, int cx, int cy)
{
    /* The whole reach of the picture, turned any way it can be (breaching, it is thrown up and tumbles about its middle): a box any smaller cuts it off. */
    for (int sy = -SEALION_REACH_UP; sy <= SEALION_REACH_DOWN; sy++) {
        for (int sx = -SEALION_REACH_SIDE; sx <= SEALION_REACH_SIDE; sx++) {
            const Pt p = to_picture(look, (float)sx + 0.5f, (float)sy + 0.5f);
            int colour = colour_at(look, p, false);
            if (colour == NO_COLOUR) {
                colour = colour_at(look, p, true);
            }
            if (colour != NO_COLOUR) {
                fill_square(renderer, (uint32_t)colour, cx + sx, cy + sy, 1);
            }
        }
    }
}

/*
 * Under thin ice a sealion is nothing you can see until it is about to break through: the ice over its patch swells into a lumpy blister that
 * rises through SEALION_WARN_TIME, with cracks fanning across it, bubbles seeping up, and the dark shape of a big body sliding about
 * under it, faster as the moment nears; at the end the ice trembles.
 */
static void draw_warning(SDL_Renderer *renderer, const Sealion *sealion, int origin_x, float time)
{
    const float u = clampf(sealion->time / SEALION_WARN_TIME, 0.0f, 1.0f);
    const int cx = origin_x + (int)sealion->home.x;
    const int ice_y = (int)sealion->home.y;                              /* the top of the ice */
    const int half = sealion->patch_cols * TILE_SIZE / 2;
    const int tremble = u > 0.8f ? (int)((time * 40.0f)) % 2 : 0;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    /* The dark body under the ice, sliding to and fro across the patch. */
    const float slide = sinf(time * (4.0f + 8.0f * u));
    const int bx = cx + (int)(slide * (float)(half - 20));
    for (int dy = -5; dy <= 5; dy++) {
        for (int dx = -22; dx <= 22; dx++) {
            const float e = (float)(dx * dx) / (22.0f * 22.0f) + (float)(dy * dy) / (5.5f * 5.5f);
            if (e <= 1.0f && bayer4(bx + dx, ice_y + 8 + dy) < (int)(17.0f - 6.0f * e)) {
                SDL_SetRenderDrawColor(renderer, 0x0b, 0x2a, 0x55, 225);
                const SDL_Rect dot = { bx + dx, ice_y + 8 + dy, 1, 1 };
                SDL_RenderFillRect(renderer, &dot);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    /* The blister: pale ice heaving up as high as 10 px, lit on top, with dark cracks across it. */
    for (int dx = -half + 3; dx < half - 3; dx++) {
        const float edge = 1.0f - fabsf((float)dx) / (float)(half - 3);
        const int lift = (int)(u * 10.0f * edge * edge * (0.75f + 0.25f * sinf((float)dx * 0.7f))) + tremble * (u > 0.8f ? 1 : 0) * (dx & 1);
        for (int k = 0; k < lift; k++) {
            fill_square(renderer, k == lift - 1 ? 0xf2fcff : (k >= lift - 3 ? 0xbfeaff : 0x6fb6e6), cx + dx, ice_y - 1 - k, 1);
        }
        if (lift > 0) {
            fill_square(renderer, 0x2c6cb0, cx + dx, ice_y - 1 - lift, 1);           /* its edge, dark against the pale snow behind */
        }
        if ((dx + 40) % 7 == 0 && u > 0.1f) {                            /* a crack through it */
            fill_square(renderer, 0x1c3f75, cx + dx, ice_y - lift, 1);
            fill_square(renderer, 0xe8fbff, cx + dx + 1, ice_y - lift + 1, 1);
        }
    }
    /* Bubbles seeping up round it. */
    for (int i = 0; i < 6; i++) {
        const uint32_t h = hash2(i, (int)(time * 5.0f), 0xb0b1u);
        const int bx2 = cx - half + 6 + (int)(h % (uint32_t)(2 * half - 12));
        fill_square(renderer, 0xdff6ff, bx2, ice_y - 1 - (int)(h >> 8 & 3u) - (int)(u * 4.0f), 1);
    }
}

void draw_sealions(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *sealion = &game->sealions.items[i];
        if (!sealion->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(sealion->body.pos.x + sealion->body.size.x / 2.0f);
        if (sx < -50 || sx > view_w + 50) {
            if (sealion->phase != SEALION_WARNING) {
                continue;
            }
        }
        if (sealion->phase == SEALION_WARNING) {
            draw_warning(renderer, sealion, origin_x, time);
            continue;
        }
        if (sealion->phase == SEALION_LURKING) {
            continue;
        }
        const Look look = make_look(sealion);
        const int feet = to_pixel(sealion->body.pos.y + sealion->body.size.y);
        const SDL_Rect box = { sx - 28, feet - 44, 58, 46 };
        if (sealion->frozen > 0.0f) {
            frost_begin(box.x, box.y, look.pose.frozen, sealion->clock);
        }
        paint_sealion(renderer, &look, sx - 3 * look.dir, feet);
        frost_end();
        if (sealion->frozen > 0.0f) {
            draw_frozen(renderer, box, look.pose.frozen, (uint32_t)i, sealion->clock);
        }
    }
}
