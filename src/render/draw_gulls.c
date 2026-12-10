/*
 * draw_gulls.[ch] - Glimmer Lake's evil seagulls (see draw_gulls.h).
 */
#include "render/draw_gulls.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"

#define GULL_OUTLINE  0x1f2740
#define GULL_WHITE    0xf8faff
#define GULL_SHADE    0xdbe2ef
#define GULL_MANTLE   0xa9b6cc
#define GULL_WING     0x93a1bb
#define GULL_WING_FAR 0x7a89a6
#define GULL_TIP      0x262a38
#define GULL_BEAK     0xffc83a
#define GULL_BEAK_LO  0xe6a82a
#define GULL_SPOT     0xe03a30
#define GULL_EYE      0xff2a1f
#define GULL_BROW     0x2a1620
#define GULL_FOOT     0xff8f3a

#define NO_COLOUR     (-1)
#define DEG           0.017453293f
#define GULL_REACH    28          /* px round the gull's centre the painter covers: a wing straight up is 22 px above it, 2 px of outline more, and a tilt swings it sideways (the user, 2026-12-10: "the top of the seagulls is cut off") */
#define GULL_SCALE    1.0f        /* the picture is painted at this many times its drawing units: 1, the size it always had (the user, 2026-12-10: "the seagull is way too big, the same size as before") */

typedef struct Pt {
    float x, y;
} Pt;

typedef struct Look {
    GullPose pose;
    float cs, sn;       /* the lean */
    int dir;            /* +1 faces right */
    bool frozen;
} Look;

static float dist_to_segment(Pt p, Pt a, Pt b)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len2 = dx * dx + dy * dy;
    const float u = len2 > 0.0f ? clampf(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
    return hypotf(p.x - (a.x + dx * u), p.y - (a.y + dy * u));
}

static float ellipse(Pt p, float cx, float cy, float rx, float ry)
{
    const float dx = (p.x - cx) / rx;
    const float dy = (p.y - cy) / ry;
    return sqrtf(dx * dx + dy * dy) - 1.0f;      /* < 0 inside (in units of the radius) */
}

/*
 * A wing: long and slender, an arm from the `shoulder` to the `wrist` and a hand from there to the `tip` that sweeps back, so it has the
 * crook of a gull's wing. Gives how far outside it p is, in px (<= 0: inside), and where along it (0 root .. 1 tip).
 */
static float wing(Pt p, Pt shoulder, Pt wrist, Pt tip, float *along)
{
    const float arm_len = hypotf(wrist.x - shoulder.x, wrist.y - shoulder.y);
    const float hand_len = hypotf(tip.x - wrist.x, tip.y - wrist.y);
    const float share = arm_len / (arm_len + hand_len);
    const float da = dist_to_segment(p, shoulder, wrist) - 2.1f;
    const float dh = dist_to_segment(p, wrist, tip);
    const float u = clampf(((p.x - wrist.x) * (tip.x - wrist.x) + (p.y - wrist.y) * (tip.y - wrist.y)) / (hand_len * hand_len + 0.001f), 0.0f, 1.0f);
    const float dhand = dh - (1.9f * (1.0f - u) + 0.45f);
    if (da <= dhand) {
        *along = share * clampf(dist_to_segment(p, shoulder, wrist) / (arm_len + 0.001f), 0.0f, 1.0f);
        return da;
    }
    *along = share + (1.0f - share) * u;
    return dhand;
}

typedef struct Part {
    float d;            /* how far outside the part (<= 0 inside) */
    int colour;
} Part;

/* The colour of the picture at p (its own frame, facing right), or NO_COLOUR; `outline` asks for the dark rim round the picture instead. */
static int colour_at(const Look *look, Pt p, bool outline)
{
    const GullPose *pose = &look->pose;
    const float limit = outline ? 0.95f : 0.0f;
    const bool folded = pose->wing <= -0.99f;
    /* s: +1 the wing straight up .. -1 straight down, always swept a little back (the stoop folds it along the body). */
    const float s = clampf(1.0f - (pose->wing + 0.45f) / 0.725f, -1.0f, 1.0f);
    const float back = -2.0f - 2.5f * (1.0f - fabsf(s));
    const Pt near_shoulder = { 0.5f, -1.5f };
    const Pt far_shoulder = { -0.8f, -2.2f };
    const Pt near_wrist = folded ? (Pt){ -4.0f, -0.5f } : (Pt){ near_shoulder.x + back * 0.4f, near_shoulder.y - 9.0f * s };
    const Pt near_tip = folded ? (Pt){ -12.0f, 1.0f } : (Pt){ near_wrist.x + back * 1.3f - 1.0f, near_wrist.y - 11.0f * s };
    const Pt far_wrist = folded ? (Pt){ -3.5f, -1.0f } : (Pt){ far_shoulder.x + back * 0.4f - 0.5f, far_shoulder.y - 8.5f * s };
    const Pt far_tip = folded ? (Pt){ -11.0f, 0.2f } : (Pt){ far_wrist.x + back * 1.3f - 1.5f, far_wrist.y - 10.5f * s };
    const float jab = pose->jab * 2.6f;

    int colour = NO_COLOUR;
    float best = limit + 1.0f;
    /* Front to back: the first part with the pixel inside it gives the colour; for the outline, the nearest rim. */
#define TRY(distance, rgb)                                  \
    do {                                                     \
        const float d_ = (distance);                         \
        if (d_ <= limit && (!outline ? colour == NO_COLOUR : d_ < best)) { \
            best = d_;                                       \
            colour = (rgb);                                  \
        }                                                    \
    } while (0)

    float along;
    /* The near wing. */
    float d = wing(p, near_shoulder, near_wrist, near_tip, &along);
    TRY(d, along > 0.84f ? GULL_TIP : (along > 0.76f ? GULL_WHITE : (along > 0.42f ? GULL_WING : GULL_MANTLE)));      /* black tip with its white mirror */
    /* The head: eye, brow, beak. */
    const Pt head = { 6.2f + jab, -1.3f };
    TRY(hypotf(p.x - (7.2f + jab), p.y + 1.7f) - 0.85f, GULL_EYE);
    TRY(dist_to_segment(p, (Pt){ 5.4f + jab, -3.9f }, (Pt){ 8.8f + jab, -2.4f }) - 0.6f, GULL_BROW);                 /* a deep scowl */
    TRY(ellipse(p, head.x, head.y, 2.7f, 2.6f) * 2.6f, GULL_WHITE);
    TRY(dist_to_segment(p, (Pt){ 4.2f + jab, 0.6f }, (Pt){ 2.0f, 1.6f }) - 1.9f, GULL_WHITE);                         /* the neck */
    const float open = pose->beak * 3.0f;
    TRY(hypotf(p.x - (12.0f + jab), p.y - (0.2f + open * 0.2f)) - 0.55f, GULL_BEAK_LO);                               /* the hooked tip */
    TRY(dist_to_segment(p, (Pt){ 8.2f + jab, -0.7f }, (Pt){ 11.6f + jab, -0.5f + open * 0.25f }) - 1.05f, GULL_BEAK);
    TRY(dist_to_segment(p, (Pt){ 8.2f + jab, 0.2f }, (Pt){ 11.0f + jab, 0.4f + open }) - 0.7f,
        p.x > 9.6f + jab ? GULL_SPOT : GULL_BEAK_LO);
    /* The body: white, a grey mantle on the back, a shaded belly. */
    TRY(ellipse(p, 0.0f, 0.0f, 6.8f, 3.5f) * 3.5f, p.y < -0.9f && p.x < 4.0f ? GULL_MANTLE : (p.y > 1.3f ? GULL_SHADE : GULL_WHITE));
    /* The tail. */
    TRY(dist_to_segment(p, (Pt){ -5.5f, 0.3f }, (Pt){ -9.6f, 0.6f }) - 1.3f, p.x < -8.0f ? GULL_TIP : GULL_WHITE);
    /* Legs and feet: tucked in flight, out for the stoop. */
    const float reach = pose->tilt > 40.0f ? 3.0f : 0.0f;
    TRY(dist_to_segment(p, (Pt){ 0.5f, 2.6f }, (Pt){ 1.5f + reach, 4.4f }) - 0.5f, GULL_FOOT);
    /* The far wing, behind everything, darker. */
    d = wing(p, far_shoulder, far_wrist, far_tip, &along);
    TRY(d, along > 0.8f ? GULL_TIP : GULL_WING_FAR);
#undef TRY

    if (outline) {
        return colour == NO_COLOUR ? NO_COLOUR : GULL_OUTLINE;
    }
    return colour;
}

static Pt to_picture(const Look *look, float sx, float sy)
{
    const float qx = sx * (float)look->dir;
    return (Pt){ qx * look->cs + sy * look->sn, -qx * look->sn + sy * look->cs };
}

static void paint_gull(SDL_Renderer *renderer, const Look *look, int cx, int cy)
{
    const int reach = (int)((float)GULL_REACH * GULL_SCALE);
    for (int sy = -reach; sy <= reach; sy++) {
        for (int sx = -reach; sx <= reach; sx++) {
            const Pt p = to_picture(look, ((float)sx + 0.5f) / GULL_SCALE, ((float)sy + 0.5f) / GULL_SCALE);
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

void draw_gulls(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_GULLS; i++) {
        const Gull *gull = &game->gulls.items[i];
        const int sx = origin_x + to_pixel(gull->pos.x);
        if (!gull->active || sx < -GULL_REACH - 4 || sx > view_w + GULL_REACH + 4) {
            continue;
        }
        Look look;
        look.pose = gull_pose(gull);
        look.dir = gull->facing;
        const float tilt = look.pose.tilt * DEG;
        look.cs = cosf(tilt);
        look.sn = sinf(tilt);
        look.frozen = gull->frozen > 0.0f;
        const int sy = to_pixel(gull->pos.y);
        const SDL_Rect box = { sx - 14, sy - 24, 28, 34 };
        if (look.frozen) {
            frost_begin(box.x, box.y, look.pose.frozen, gull->clock);
        }
        paint_gull(renderer, &look, sx, sy);
        frost_end();
        if (look.frozen) {
            draw_frozen(renderer, box, look.pose.frozen, (uint32_t)i, gull->clock);
        }
    }
}
