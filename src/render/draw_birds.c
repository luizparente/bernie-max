/*
 * draw_birds.[ch] - Aurora Ridge's evil birds (see draw_birds.h).
 */
#include "render/draw_birds.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define BIRD_OUTLINE 0x1b1018
#define BIRD_EYE     0xff2a1f
#define BIRD_EYE_HOT 0xfff0a0
#define BIRD_SOCKET  0x2a0e14
#define BIRD_BROW    0x1b1018
#define BIRD_TALON   0xffc83a
#define DEG          0.017453293f

typedef struct Plumage {
    uint32_t body, belly, head, wing, wing_far, tip, beak, crest;
} Plumage;

/* The eight plumages: raven, crimson, emerald, violet, amber (an eagle's white head), cobalt, bone (a red beak) and ember. */
static const Plumage k_plumage[BIRD_PALETTES] = {
    { 0x353a5e, 0x6a73a2, 0x353a5e, 0x5a4aa8, 0x3a3078, 0x1c1646, 0xd8d0b8, 0x8a6ae0 },
    { 0xe8503f, 0xf5a07c, 0xe8503f, 0x8c1f30, 0x621428, 0x2a0e1a, 0xffc83a, 0xff9a3a },
    { 0x3fb36a, 0xf2e27a, 0x3fb36a, 0x1c7a52, 0x145a40, 0x0b2b24, 0xff9a3a, 0xf2e27a },
    { 0x9658d8, 0xd7a3f0, 0x9658d8, 0x5a2fa8, 0x40227c, 0x1c1038, 0xffd23f, 0xff6ad5 },
    { 0xb77a3a, 0xe6c486, 0xf6efdc, 0x7a4a1e, 0x573414, 0x24160c, 0xffcf3a, 0xf6efdc },
    { 0x3f7be8, 0xeaf3ff, 0x3f7be8, 0x1f4cb0, 0x163a86, 0x0c1a3e, 0xffa83a, 0x9ad8ff },
    { 0xefe6cf, 0xfffaf0, 0xefe6cf, 0xa59a82, 0x7a705a, 0x2a2418, 0xc03a2a, 0xc03a2a },
    { 0xf08a30, 0xffcf7a, 0xf08a30, 0x35283f, 0x231a2c, 0xff5a2a, 0x2a2030, 0xff5a2a },
};

/* The groups of parts: no outline between a part and the others of its group. */
enum { G_NEAR_WING, G_FAR_WING, G_BODY, G_HEAD, G_BEAK, G_EYE, G_LEG, G_TAIL };

typedef struct Pt {
    float x, y;
} Pt;

static const Pt k_wing_root = { 1.4f, -1.9f };     /* where the near wing joins the body */

typedef struct Look {
    BirdPose pose;
    const Plumage *plumage;
    float morph;        /* 0 a sparrow .. 1 an eagle */
    float cs, sn;       /* the lean */
    int dir;            /* +1 faces right */
} Look;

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

/* A tapering stroke a (half-width w0) to b (w1): how far outside p is. */
static float stroke_to(Pt p, Pt a, Pt b, float w0, float w1)
{
    float t;
    const float d = seg(p, a, b, &t);
    return d - (w0 + (w1 - w0) * t);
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

/*
 * A wing as a fan of seven long feathers: they start along the wing's root (a short line down the body) and point `out`, each swept further back than the one
 * before it (the leading feather straight out, the last far back), the leading ones longest, every other one a little shorter so that the wing's edge is
 * notched like fingers. `fan` scales the sweep (the strike folds the wing nearly flat along the body, the warning flares it). Gives how far outside p is (<= 0
 * inside), how far out along its feather (0 root .. 1 tip) and which feather.
 */
static float wing(Pt p, Pt root, Pt out, float length, float fan, float *along, int *feather, bool *shaft, bool *lit)
{
    float best = 1000.0f;
    *shaft = false;
    *lit = false;
    for (int k = 0; k < 7; k++) {
        const float u = (float)k / 6.0f;
        const Pt base = { root.x - 0.9f * (float)k, root.y + 0.25f * (float)k };
        const float sweep = (4.0f + 9.0f * (float)k) * fan * DEG;
        const float dx = out.x * cosf(sweep) - sinf(sweep);
        const float dy = out.y * cosf(sweep);
        const float dl = hypotf(dx, dy) + 0.0001f;
        const float len = length * (15.5f - 4.5f * u) * ((k & 1) != 0 ? 0.86f : 1.0f);
        const Pt end = { base.x + dx / dl * len, base.y + dy / dl * len };
        float t;
        const float axis = seg(p, base, end, &t);
        const float d = axis - (2.0f - 1.3f * t);
        if (d < best) {
            best = d;
            *along = t;
            *feather = k;
            *shaft = axis < 0.42f && t > 0.12f;            /* the quill down the middle of the feather, a lighter line */
            /* Each feather is round: the side of it that faces up is lit, the other in shade. */
            const float ex = end.x - base.x;
            const float ey = end.y - base.y;
            const float el = hypotf(ex, ey) + 0.0001f;
            float nx = ey / el;
            float ny = -ex / el;
            if (ny > 0.0f) {
                nx = -nx;
                ny = -ny;
            }
            *lit = (p.x - base.x) * nx + (p.y - base.y) * ny > 0.0f;
        }
    }
    return best;
}

/* A wing feather's colour: the coverts at its root (a lighter, scalloped band), the vanes lit on their upper side and shaded on the lower with their quills, the dark band near the tip and its pale edge. */
static uint32_t wing_colour(uint32_t base, uint32_t tip, float along, int feather, bool shaft, bool lit)
{
    if (along < 0.3f) {
        return lit ? rgb_mix(base, 0xfff0c0, 110) : ((feather & 1) != 0 ? rgb_lift(base) : base);
    }
    if (along > 0.93f) {
        return rgb_lift(tip);
    }
    if (along > 0.8f) {
        return lit ? tip : rgb_dim(tip);
    }
    if (shaft) {
        return rgb_mix(base, 0xfff0c0, 90);
    }
    return lit ? rgb_lift(base) : ((feather & 1) != 0 ? rgb_dim(base) : base);
}

/* The colour of the picture at p (its own frame, facing right) and the part's depth and group; SHAPE_NO_COLOUR outside. */
static int colour_at(const Look *look, Pt p, int *depth_out, int *group_out)
{
    const BirdPose *pose = &look->pose;
    const Plumage *pl = look->plumage;
    const float m = look->morph;
    const float wl = 0.84f + 0.34f * m;                          /* the wings' length: an eagle's are long */
    const float head_r = 3.7f - 0.6f * m;                      /* a small bird has the bigger head */
    const float body_rx = 6.6f + 1.2f * m;

    /* The wings: `up` +1 straight up .. -1 straight down, swept back more as it levels; flared up and wide for the warning; folded flat along the body for the strike. */
    const float flapped = clampf(pose->flap * (1.0f - pose->spread) + 0.92f * pose->spread, -1.0f, 1.0f);
    const float up = fabsf(flapped) < 0.3f ? (flapped < 0.0f ? -0.3f : 0.3f) : flapped;           /* (a wing is never seen exactly edge-on: it always has a little lift or droop) */
    const float swept = -0.28f - 0.6f * (1.0f - fabsf(up));
    const float norm = hypotf(swept, up) + 0.0001f;
    const Pt out = pose->fold > 0.5f ? (Pt){ -1.0f, -0.08f } : (Pt){ swept / norm, -up / norm };
    const float fan = pose->fold > 0.5f ? 0.3f : (1.0f + 0.3f * pose->spread);
    const Pt near_root = k_wing_root;
    const Pt far_root = { 0.2f, -2.6f };

    int colour = SHAPE_NO_COLOUR;
    int order = 0;
    int depth = 0;
    int group = 0;
#define TRY(grp, distance, rgb)                                  \
    do {                                                         \
        const int here_ = order++;                               \
        if (colour == SHAPE_NO_COLOUR && (distance) <= 0.0f) {   \
            colour = (int)(rgb);                                 \
            depth = here_;                                       \
            group = (grp);                                       \
        }                                                        \
    } while (0)

    float along;
    int feather;
    bool shaft;
    bool lit;
    /* The near wing, in front of everything. */
    float d = wing(p, near_root, out, wl, fan, &along, &feather, &shaft, &lit);
    TRY(G_NEAR_WING, d, wing_colour(pl->wing, pl->tip, along, feather, shaft, lit));
    /* The eye, its socket and the scowl. */
    const Pt head = { 6.2f + 0.5f * m, -2.5f };
    const bool hot = pose->glare > 0.5f;
    TRY(G_EYE, disc(p, head.x + 1.0f, head.y - 1.0f, 0.4f), 0xffffff);                                    /* a glint in it */
    TRY(G_EYE, disc(p, head.x + 1.3f, head.y - 0.6f, hot ? 1.15f : 0.95f), hot ? BIRD_EYE_HOT : BIRD_EYE);
    TRY(G_EYE, disc(p, head.x + 1.3f, head.y - 0.6f, hot ? 1.9f : 1.6f), hot ? BIRD_EYE : BIRD_SOCKET);
    TRY(G_EYE, seg(p, (Pt){ head.x - 1.3f, head.y - 3.4f }, (Pt){ head.x + 3.6f, head.y - 1.0f - 0.6f * pose->glare }, NULL) - 0.7f, BIRD_BROW);      /* the brow slants down at the beak: a scowl */
    /* The beak, a raptor's: a deep upper mandible that curves over into a hook, the lower one dropping as it opens. */
    const float open = pose->beak * 3.4f;
    const float blen = 5.0f + 1.6f * m;
    const Pt root = { head.x + head_r - 1.0f, head.y + 0.5f };
    const Pt knee = { root.x + blen * 0.72f, root.y + 0.2f };
    const Pt hook = { root.x + blen, root.y + 3.0f + 0.8f * m };
    float tb;
    TRY(G_BEAK, disc(p, root.x + 1.5f, root.y - 0.6f, 0.45f), BIRD_SOCKET);                              /* the nostril */
    TRY(G_BEAK, seg(p, knee, hook, &tb) - (1.35f - 1.05f * tb), tb > 0.6f ? rgb_dim(pl->beak) : pl->beak);   /* the hook, down to a darker point */
    TRY(G_BEAK, seg(p, (Pt){ root.x + 0.6f, root.y + 1.0f }, (Pt){ knee.x, knee.y + 1.0f }, NULL) - 0.3f, BIRD_SOCKET);   /* the line of the mouth */
    TRY(G_BEAK, seg(p, root, knee, NULL) - (2.0f + 0.3f * m), p.y < root.y - 0.8f ? rgb_lift(pl->beak) : pl->beak);   /* the upper mandible, deep at the root, lit along its ridge */
    TRY(G_BEAK, seg(p, (Pt){ root.x, root.y + 1.6f }, (Pt){ root.x + blen - 1.4f, root.y + 1.9f + open }, NULL) - 0.9f, rgb_dim(pl->beak));
    /* The head, and the spiked crest swept back off it. */
    TRY(G_HEAD, disc(p, head.x, head.y, head_r), p.y > head.y + 1.5f ? tone(pl->belly, (p.y - head.y - 1.5f) / 2.2f - 0.2f) : tone(p.x < head.x - 1.6f ? rgb_dim(pl->head) : pl->head, (p.y - head.y) / head_r));   /* lit crown, pale throat in its own shade, a shaded nape */
    TRY(G_HEAD, seg(p, (Pt){ head.x - 1.6f, head.y - 2.6f }, (Pt){ head.x - 7.5f - 2.0f * m, head.y - 6.0f - 1.5f * m }, NULL) - 0.95f, pl->crest);
    TRY(G_HEAD, seg(p, (Pt){ head.x - 0.4f, head.y - 3.0f }, (Pt){ head.x - 4.6f - 1.4f * m, head.y - 7.6f - 1.6f * m }, NULL) - 0.8f, pl->crest);
    /* A ruff of spiked feathers round the neck. */
    for (int k = 0; k < 3; k++) {
        const Pt from = { head.x - 2.4f + 0.9f * (float)k, head.y + 2.2f };
        TRY(G_BODY, stroke_to(p, from, (Pt){ from.x - 3.2f, from.y + 2.6f + 0.9f * (float)k }, 1.1f, 0.2f), (k & 1) != 0 ? rgb_lift(pl->body) : pl->belly);
    }
    /* The neck, then the body: a deep breast, a lighter belly. */
    TRY(G_BODY, seg(p, (Pt){ head.x - 1.6f, head.y + 1.8f }, (Pt){ 2.2f, 0.2f }, NULL) - 2.7f, p.y > 0.4f ? tone(pl->belly, (p.y - 0.4f) / 3.0f) : tone(pl->body, (p.y + 4.0f) / 5.0f - 1.0f));
    const bool scallop = p.x > -1.0f && ((int)floorf((p.x + p.y) * 0.8f) & 1) != 0;          /* the breast's rows of feathers */
    TRY(G_BODY, ellipse(p, 0.0f, 0.0f, body_rx, 3.4f), p.y > 1.0f + 0.15f * p.x ? tone(scallop ? rgb_dim(pl->belly) : pl->belly, (p.y - 1.0f) / 2.4f) : tone(scallop ? rgb_dim(pl->body) : pl->body, p.y / 3.4f - 0.1f));
    TRY(G_BODY, ellipse(p, 1.8f, 3.1f, 2.5f, 1.6f), rgb_dim(pl->body));                       /* the feathered thigh */
    /* The tail: a fan of three feathers, dark at the tips. */
    for (int k = -2; k <= 2; k++) {
        float t;
        const float dt = seg(p, (Pt){ -body_rx + 1.0f, 0.2f }, (Pt){ -body_rx - 7.0f - 1.4f * m + 0.8f * (float)(k * k), 0.8f + 1.6f * (float)k }, &t) - (1.3f - 0.6f * t);
        TRY(G_TAIL, dt, t > 0.9f ? rgb_lift(pl->tip) : (t > 0.72f ? pl->tip : tone((((int)floorf(t * 6.0f) & 1) != 0 ? rgb_dim(pl->wing) : pl->wing), (p.y - (0.8f + 1.6f * (float)k)) / 1.3f)));       /* barred, dark-banded, pale-edged */
    }
    /* The legs: tucked in flight; out and open for the strike, the talons spread. */
    const float reach = 4.2f * pose->fold + (pose->glare > 0.5f ? 1.0f : 0.0f);
    if (reach > 0.0f || pose->fold > 0.0f) {
        TRY(G_LEG, seg(p, (Pt){ 1.4f, 3.0f }, (Pt){ 4.0f + reach, 5.6f + 0.5f * reach }, NULL) - 0.65f, BIRD_TALON);
        TRY(G_LEG, seg(p, (Pt){ 4.0f + reach, 5.6f + 0.5f * reach }, (Pt){ 6.6f + reach, 7.4f + 0.5f * reach }, NULL) - 0.45f, BIRD_TALON);
        TRY(G_LEG, seg(p, (Pt){ 4.0f + reach, 5.6f + 0.5f * reach }, (Pt){ 6.8f + reach, 5.2f + 0.5f * reach }, NULL) - 0.45f, BIRD_TALON);
        TRY(G_LEG, seg(p, (Pt){ 4.0f + reach, 5.6f + 0.5f * reach }, (Pt){ 5.4f + reach, 8.4f + 0.5f * reach }, NULL) - 0.4f, BIRD_TALON);
    } else {
        TRY(G_LEG, seg(p, (Pt){ 1.0f, 3.2f }, (Pt){ 2.2f, 5.2f }, NULL) - 0.5f, BIRD_TALON);               /* the feet drawn up, toes curled */
        TRY(G_LEG, seg(p, (Pt){ 2.2f, 5.2f }, (Pt){ 4.4f, 5.6f }, NULL) - 0.4f, BIRD_TALON);
        TRY(G_LEG, seg(p, (Pt){ 2.2f, 5.2f }, (Pt){ 3.4f, 6.8f }, NULL) - 0.4f, BIRD_TALON);
    }
    /* The far wing, behind everything, darker. */
    d = wing(p, far_root, out, wl * 0.96f, fan, &along, &feather, &shaft, &lit);
    TRY(G_FAR_WING, d, wing_colour(pl->wing_far, pl->tip, along, feather, shaft, lit));
#undef TRY
    *depth_out = depth;
    *group_out = group;
    return colour;
}

int bird_paint_radius(float size)
{
    return (int)ceilf((float)BIRD_REACH * size) + 2;
}

/* The picture's point for a screen offset: scaled back to the picture, turned by the lean, mirrored for a bird facing left. */
static Pt to_picture(const Look *look, float sx, float sy)
{
    const float qx = sx * (float)look->dir;
    return (Pt){ qx * look->cs + sy * look->sn, -qx * look->sn + sy * look->cs };
}

void draw_bird_at(SDL_Renderer *renderer, const Bird *bird, int cx, int cy)
{
    Look look;
    look.pose = bird_pose(bird);
    look.plumage = &k_plumage[bird->palette];
    look.morph = clampf((bird->size - BIRD_SIZE_MIN) / (BIRD_SIZE_MAX - BIRD_SIZE_MIN), 0.0f, 1.0f);
    look.dir = bird->facing;
    const float tilt = look.pose.tilt * DEG;
    look.cs = cosf(tilt);
    look.sn = sinf(tilt);
    const int radius = bird_paint_radius(bird->size);
    shape_begin(radius);
    for (int sy = -radius; sy <= radius; sy++) {
        for (int sx = -radius; sx <= radius; sx++) {
            int depth;
            int group;
            const Pt p = to_picture(&look, ((float)sx + 0.5f) / bird->size, ((float)sy + 0.5f) / bird->size);
            const int colour = colour_at(&look, p, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(sx, sy, colour, depth, group);
                if (group == G_NEAR_WING && disc(p, k_wing_root.x, k_wing_root.y, 3.0f) <= 0.0f) {
                    shape_joint(sx, sy, group);
                }
            }
        }
    }
    shape_end(renderer, cx, cy, BIRD_OUTLINE, 70);
}

void draw_birds(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_BIRDS; i++) {
        const Bird *bird = &game->birds.items[i];
        const int sx = origin_x + to_pixel(bird->pos.x);
        const int reach = bird_paint_radius(bird->size);
        if (!bird->active || !bird->entered || sx < -reach || sx > view_w + reach) {
            continue;
        }
        draw_bird_at(renderer, bird, sx, to_pixel(bird->pos.y));
    }
}
