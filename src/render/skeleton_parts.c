/*
 * skeleton_parts.[ch] - The bones the three skeleton kinds are built from (see skeleton_parts.h).
 */
#include "render/skeleton_parts.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define LIGHT_X 0.6f                /* the one light: from the upper right */
#define LIGHT_UP 0.8f
#define NECK_UP 27.4f
#define SHOULDER_UP SKELETON_SHOULDER_UP
#define RIBS_BOTTOM 18.4f
#define RIBS_TOP 26.4f
#define PELVIS_UP 14.8f
#define HIP_X 2.6f
#define GROUP_NEAR_ARM 26
#define GROUP_NEAR_LEG 23

float skeleton_sway(const Skeleton *k, float up)
{
    const float u = clampf((up - 13.0f) / 19.0f, 0.0f, 1.4f);
    return k->lean * u * u;
}

bool skeleton_joint_at(const Skeleton *k, float x, float up, int group)
{
    const float bx = x - skeleton_sway(k, up);
    return (group == GROUP_NEAR_ARM && part_in_ellipse(bx, up, -5.0f, SHOULDER_UP, 2.8f, 2.8f)) || (group == GROUP_NEAR_LEG && part_in_ellipse(x, up, -HIP_X, PELVIS_UP, 2.6f, 2.6f));
}

void skeleton_skull(const Skeleton *k, float *x, float *up)
{
    *x = skeleton_sway(k, SKELETON_SKULL_UP) + 0.6f;
    *up = SKELETON_SKULL_UP;
}

/* Is (x, up) within `r` of the segment a-b? Gives the offset from the nearest point, in units of `r`: where on the bone's round the pixel is. */
static bool stroke(float x, float up, float ax, float ay, float bx, float by, float r, float *ox, float *oy)
{
    const float vx = bx - ax;
    const float vy = by - ay;
    const float length2 = vx * vx + vy * vy;
    const float t = length2 > 0.0f ? clampf(((x - ax) * vx + (up - ay) * vy) / length2, 0.0f, 1.0f) : 0.0f;
    const float dx = x - (ax + vx * t);
    const float dy = up - (ay + vy * t);
    *ox = dx / r;
    *oy = dy / r;
    return dx * dx + dy * dy <= r * r;
}

/* The bone colour at a place on a round bone: `ox`, `oy` is the offset from its middle line (-1 .. 1): lit on the upper right, cold in the shade on the lower left, a deep edge. */
static int round_tone(float ox, float oy)
{
    const float s = ox * LIGHT_X + oy * LIGHT_UP;
    if (s > 0.5f) {
        return BONE_LIT;
    }
    if (s > -0.1f) {
        return BONE;
    }
    return s > -0.62f ? BONE_SHADE : BONE_DARK;
}

/* The same for a bone in the shade (the far side of the body). */
static int far_tone(float ox, float oy)
{
    return round_tone(ox, oy) == BONE_LIT ? BONE_SHADE : (round_tone(ox, oy) == BONE ? BONE_DARK : BONE_DEEP);
}

/* Weathering: a pit here and there in the bone, fixed to the place (never moving as it walks). */
static int weathered(int colour, float x, float up)
{
    const uint32_t h = hash2((int)floorf(x * 1.0f + 64.0f), (int)floorf(up * 1.0f + 64.0f), 0x5ce1e70u);
    if (colour == BONE && h % 13u == 0u) {
        return BONE_SHADE;
    }
    if (colour == BONE_LIT && h % 17u == 0u) {
        return BONE;
    }
    return colour;
}

static int socket_colour(const Skeleton *k, float edge)
{
    if (k->glow != 0 && k->glow_amount > 0.0f) {
        const float core = clampf(1.0f - edge, 0.0f, 1.0f);                            /* hottest in the middle of the socket */
        return (int)rgb_mix(SOCKET, k->glow, (int)(k->glow_amount * (0.5f + 0.5f * core) * 255.0f));
    }
    return (int)SOCKET;
}

/*
 * The skull, drawn by hand in pixels (a shape built from ellipses would not read at this size): facing +x, 12 px wide, the cranium 10 rows, a heavy brow slanting down over a deep socket,
 * a cheekbone, the hollow of the nose, a row of upper teeth, then a jaw of three rows that hangs lower the wider the mouth. Legend: L lit, B bone, S shade, D deep shade, K the dark of the
 * socket, E its glow, N the nose, T a tooth, t the gap between teeth, C a crack.
 */
#define SKULL_COLS 12
#define SKULL_UPPER 10
#define SKULL_JAW 3
#define SKULL_MAX_DROP 3
static const char *const k_skull_upper[SKULL_UPPER] = {
    "....LLLLL...",
    "..LLLLLLLBB.",
    ".LLBBBBBBBBB",
    "LLBBBCBBBBBB",
    "LBBBBBBLLLLL",
    "LBBBBBSKKKDD",
    "SBBBBBSKEKKD",
    "SSBBBBBSKKLN",
    ".SSBBBBBBBBN",
    "..SSBBBTtTtT",
};
static const char *const k_skull_jaw[SKULL_JAW] = {
    "....SBBTtTtT",
    "....SDBBBBBB",
    ".....SSBBBBS",
};
static const char *const k_skull_ramus = "....SDB.....";            /* the hinge and the side of the jaw, down the drop */

static int skull_colour(const Skeleton *k, char c, float edge)
{
    switch (c) {
    case 'L': return BONE_LIT;
    case 'B': return BONE;
    case 'S': return BONE_SHADE;
    case 'D': return BONE_DARK;
    case 'C': return BONE_DEEP;
    case 'N': return SOCKET;
    case 'T': return BONE_LIT;
    case 't': return BONE_DEEP;
    case 'E': return socket_colour(k, 0.0f);
    default: return socket_colour(k, edge + 0.4f);                                    /* 'K': the dark socket, faintly lit round the glow */
    }
}

/* The skull in profile, facing +x, with its jaw. */
static int skull_at(const Skeleton *k, float x, float up, int *depth, int *group, int depth0)
{
    float sx;
    float sy;
    skeleton_skull(k, &sx, &sy);
    *depth = depth0;
    *group = 20;
    const float top = floorf(sy + SKULL_TOP_ABOVE);
    const int drop = (int)floorf(clampf(k->jaw, 0.0f, 1.0f) * (float)SKULL_MAX_DROP + 0.5f);
    const int col = (int)floorf(x - floorf(sx + 0.5f) + 6.0f);
    const int row = (int)floorf(top - up);
    if (col < 0 || col >= SKULL_COLS || row < 0 || row >= SKULL_UPPER + drop + SKULL_JAW) {
        return SHAPE_NO_COLOUR;
    }
    const char *line;
    if (row < SKULL_UPPER) {
        line = k_skull_upper[row];
    } else if (row < SKULL_UPPER + drop) {
        line = k_skull_ramus;
    } else {
        line = k_skull_jaw[row - SKULL_UPPER - drop];
    }
    const char c = line[col];
    if (c == '.') {
        return SHAPE_NO_COLOUR;
    }
    return skull_colour(k, c, 1.0f);
}

/* The chest: a barrel of ribs that curve down from a spine, a sternum, collar bones and the shoulder balls; the lumbar spine below. */
static int chest_at(const Skeleton *k, float x, float up, int depth0, int *depth, int *group)
{
    const float bx = x - skeleton_sway(k, up);
    const float cy = (RIBS_BOTTOM + RIBS_TOP) / 2.0f;
    /* The neck: three knuckles of vertebra. */
    *depth = depth0 + 2;
    *group = 25;
    if (part_in_rect(bx, up, -0.9f, RIBS_TOP - 1.0f, 0.9f, NECK_UP + 0.9f)) {
        return (int)floorf(up * 1.4f) % 2 == 0 ? BONE : BONE_SHADE;
    }
    /* The collar bones and the shoulder balls: in front of the ribs' top. */
    *depth = depth0 + 1;
    *group = 21;
    float ox;
    float oy;
    for (int side = 0; side < 2; side++) {
        const float sgn = side == 0 ? 1.0f : -1.0f;
        if (stroke(bx, up, 0.0f, RIBS_TOP + 0.5f, sgn * 5.2f, SHOULDER_UP + 0.5f, 0.6f, &ox, &oy)) {
            return side == 0 ? round_tone(ox, oy) : far_tone(ox, oy);
        }
    }
    const float dx = bx / 5.5f;
    const float dy = (up - cy) / 4.6f;
    if (dx * dx + dy * dy <= 1.0f && up >= RIBS_BOTTOM && up <= RIBS_TOP + 0.4f) {
        if (bx > -0.65f && bx < 0.65f && up > RIBS_BOTTOM + 0.8f && up < RIBS_TOP - 0.2f) {
            return up < RIBS_BOTTOM + 2.0f ? BONE_SHADE : (bx > 0.1f ? BONE_LIT : BONE);                   /* the sternum */
        }
        const float phase = (up + 0.55f * fabsf(bx)) / 2.1f;                       /* ribs sloping down from the middle */
        const float frac = phase - floorf(phase);
        if (frac < 0.5f) {
            return weathered(frac < 0.2f ? (bx > -1.0f ? BONE_LIT : BONE) : (frac < 0.38f ? BONE : BONE_SHADE), bx, up);       /* a rib: lit along its top, a shaded underside */
        }
        if (frac > 0.66f && frac < 0.86f && bx < 0.4f) {
            return BONE_DARK;                                                       /* a far rib through the gap */
        }
        return BONE_GAP;
    }
    /* The lumbar spine below: knuckles, light and dark. */
    *depth = depth0 + 3;
    *group = 25;
    if (part_in_rect(bx, up, -0.9f, 15.6f, 0.9f, RIBS_BOTTOM + 0.2f)) {
        return (int)floorf(up * 1.5f) % 2 == 0 ? BONE_LIT : BONE_DARK;
    }
    return SHAPE_NO_COLOUR;
}

/* The pelvis: two wings of bone round an opening, a sacrum between, the hip sockets. */
static int pelvis_at(const Skeleton *k, float x, float up, int depth0, int *depth, int *group)
{
    const float bx = x - skeleton_sway(k, up);
    *depth = depth0 + 3;
    *group = 22;
    for (int side = 0; side < 2; side++) {
        const float sgn = side == 0 ? 1.0f : -1.0f;
        const float cx = sgn * 3.0f;
        if (part_in_ellipse(bx, up, cx, PELVIS_UP + 0.9f, 2.8f, 2.2f) && !part_in_ellipse(bx, up, sgn * 1.0f, PELVIS_UP - 0.2f, 1.1f, 1.3f)) {
            const float ex = (bx - cx) / 2.8f;
            const float ey = (up - PELVIS_UP - 0.9f) / 2.2f;
            return side == 0 ? round_tone(ex, ey) : far_tone(ex, ey);
        }
    }
    if (part_in_ellipse(bx, up, 0.0f, PELVIS_UP - 0.1f, 1.1f, 1.4f)) {
        return BONE_GAP;                                                            /* the opening, dark */
    }
    if (part_in_ellipse(bx, up, 0.0f, PELVIS_UP + 1.0f, 1.0f, 1.8f)) {
        return BONE_SHADE;                                                          /* the sacrum */
    }
    return SHAPE_NO_COLOUR;
}

/* An arm from the shoulder to the hand: upper arm, a knob of an elbow bent out, forearm, a bony hand with three fingers. */
static int arm_at(float x, float up, float sx_, float sy_, const float *hand, bool near_arm, float out)
{
    const float mx = (sx_ + hand[0]) * 0.5f + out;
    const float my = (sy_ + hand[1]) * 0.5f - 1.4f;
    float ox;
    float oy;
    if (stroke(x, up, hand[0], hand[1], mx, my, 0.85f, &ox, &oy) || stroke(x, up, mx, my, sx_, sy_, 0.95f, &ox, &oy)) {
        return near_arm ? round_tone(ox, oy) : far_tone(ox, oy);
    }
    if (part_in_ellipse(x, up, mx, my, 1.35f, 1.35f)) {
        return near_arm ? BONE_LIT : BONE_DARK;                                     /* the elbow knob */
    }
    if (part_in_ellipse(x, up, sx_, sy_, 1.7f, 1.7f)) {
        return near_arm ? BONE : BONE_SHADE;                                        /* the shoulder ball */
    }
    const float ax = hand[0] - mx;
    const float ay = hand[1] - my;
    const float len = sqrtf(ax * ax + ay * ay);
    const float ux = len > 0.01f ? ax / len : 1.0f;
    const float uy = len > 0.01f ? ay / len : 0.0f;
    if (part_in_ellipse(x, up, hand[0], hand[1], 1.35f, 1.15f)) {
        return near_arm ? BONE : BONE_SHADE;                                        /* the knuckles */
    }
    for (int f = -1; f <= 1; f++) {                                                 /* three finger bones, fanned */
        const float fx = hand[0] + ux * 2.9f - uy * (float)f * 1.1f;
        const float fy = hand[1] + uy * 2.9f + ux * (float)f * 1.1f;
        if (stroke(x, up, hand[0], hand[1], fx, fy, 0.34f, &ox, &oy)) {
            return near_arm ? BONE_LIT : BONE_SHADE;
        }
    }
    return SHAPE_NO_COLOUR;
}

/* A leg: the hip ball, a thigh, a knee that bends with the step and a cap on it, a shin, an ankle, a foot with toes. */
static int leg_at(float x, float up, float swing, float hx, bool near_leg)
{
    const float lift = swing > 0.4f ? 1.5f : 0.0f;
    const float kx = hx + swing * 2.2f + 1.1f;
    const float ky = 8.3f + lift * 0.45f;
    const float ax = hx + swing * 4.4f;
    const float ay = 2.0f + lift;
    float ox;
    float oy;
    if (stroke(x, up, hx, PELVIS_UP, kx, ky, 1.0f, &ox, &oy) || stroke(x, up, kx, ky, ax, ay, 0.85f, &ox, &oy)) {
        return near_leg ? round_tone(ox, oy) : far_tone(ox, oy);
    }
    if (part_in_ellipse(x, up, kx + 0.3f, ky, 1.5f, 1.5f)) {
        return near_leg ? BONE_LIT : BONE_DARK;                                     /* the knee's cap */
    }
    if (part_in_ellipse(x, up, hx, PELVIS_UP, 1.5f, 1.5f)) {
        return near_leg ? BONE : BONE_SHADE;                                        /* the hip ball */
    }
    if (part_in_ellipse(x, up, ax, ay, 1.3f, 1.3f)) {
        return near_leg ? BONE : BONE_SHADE;                                        /* the ankle */
    }
    if (part_in_rect(x, up, ax - 0.9f, lift * 0.2f, ax + 4.3f, lift + 1.5f) && !(((int)floorf(x - ax)) == 3 && up > lift + 0.4f)) {
        return near_leg ? (up > lift + 0.9f ? BONE_LIT : BONE) : BONE_SHADE;       /* the foot, with a gap between the toes */
    }
    return SHAPE_NO_COLOUR;
}

int skeleton_bone_at(const Skeleton *k, float x, float up, int depth0, int *depth, int *group)
{
    /* Front to back: the near arm, the skull, the collar and ribs, the near leg, the pelvis and the lumbar spine, the far arm, the far leg. It faces +x, so the near side
     * of it is the TRAILING one (-x): the arm and leg on the leading edge are on the far side, behind the body. */
    *depth = depth0;
    *group = GROUP_NEAR_ARM;
    const float bx = x - skeleton_sway(k, up);
    int colour = arm_at(bx, up, -5.0f, SHOULDER_UP, k->arm_b, true, -0.6f);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = skull_at(k, x, up, depth, group, depth0);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = chest_at(k, x, up, depth0, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = depth0 + 2;
    *group = GROUP_NEAR_LEG;
    colour = leg_at(x, up, -k->step, -HIP_X, true);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = pelvis_at(k, x, up, depth0, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = depth0 + 4;
    *group = 27;
    colour = arm_at(bx, up, 5.0f, SHOULDER_UP, k->arm_a, false, 0.8f);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = depth0 + 5;
    *group = 28;
    return leg_at(x, up, k->step, HIP_X, false);
}
