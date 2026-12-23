/*
 * draw_toon.[ch] - See draw_toon.h. Every part is tested pixel by pixel: the pixel's centre is taken back into the figure's own units (undoing the lean, the size, the facing and the
 * squash), and there asked whether it is in the shape and which way the surface faces.
 */
#include "render/draw_toon.h"

#include <math.h>
#include <string.h>

#include "core/mathutil.h"
#include "render/paint.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define GAP_TIP 0.9f      /* how much of a limb's half-width is opened at its tip (toon_gap_tip) */

#define CURVE_STEPS 14
#define THINNEST_PX 0.62f       /* no stroke is thinner than this on screen, or it breaks into dots */
#define SIDE (2 * SHAPE_MAX_RADIUS + 1)

static struct {
    ToonStance stance;
    int radius;
    int rise;               /* px from the origin up to the box's middle */
    int depth;
    int group;
    bool painted[SIDE][SIDE];
    bool feature;           /* the part being painted keeps its ink on a body */
} g_toon;

/* The one light: up and to the left, on the screen whichever way the figure faces. */
static const ToonPt k_light = { -0.50f, -0.866f };

ToonPt toon_pt(float x, float y)
{
    return (ToonPt){ x, y };
}

ToonPt toon_mix(ToonPt a, ToonPt b, float t)
{
    return (ToonPt){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
}

ToonPt toon_from(ToonPt from, float angle, float length)
{
    return (ToonPt){ from.x + cosf(angle) * length, from.y + sinf(angle) * length };
}

static float widening(void)
{
    return 1.0f / sqrtf(g_toon.stance.stretch);
}

/* Figure units to pixels round the origin. */
static ToonPt place(ToonPt p)
{
    const float x = p.x * widening(), y = p.y * g_toon.stance.stretch;
    const float c = cosf(g_toon.stance.turn), s = sinf(g_toon.stance.turn);
    return (ToonPt){ (float)g_toon.stance.dir * (x * c - y * s) * g_toon.stance.scale, (x * s + y * c) * g_toon.stance.scale };
}

/* Pixels round the origin back to figure units. */
static ToonPt unplace(float px, float py)
{
    const float x = px / g_toon.stance.scale * (float)g_toon.stance.dir, y = py / g_toon.stance.scale;
    const float c = cosf(g_toon.stance.turn), s = sinf(g_toon.stance.turn);
    return (ToonPt){ (x * c + y * s) / widening(), (-x * s + y * c) / g_toon.stance.stretch };
}

/* How a surface facing `n` (figure units, length up to 1) is lit: -1 squarely to the light .. +1 squarely away. */
static float lit(ToonPt n)
{
    const float c = cosf(g_toon.stance.turn), s = sinf(g_toon.stance.turn);
    const ToonPt screen = { (float)g_toon.stance.dir * (n.x * c - n.y * s), n.x * s + n.y * c };
    return -(screen.x * k_light.x + screen.y * k_light.y);
}

void toon_begin(int radius, float rise, ToonStance stance)
{
    g_toon.stance = stance;
    g_toon.stance.dir = stance.dir < 0 ? -1 : 1;
    g_toon.stance.scale = stance.scale > 0.0f ? stance.scale : 1.0f;
    g_toon.stance.stretch = stance.stretch > 0.0f ? stance.stretch : 1.0f;
    g_toon.radius = radius > SHAPE_MAX_RADIUS ? SHAPE_MAX_RADIUS : radius;
    g_toon.rise = (int)lroundf(rise * g_toon.stance.scale);
    g_toon.depth = 127;
    g_toon.group = 0;
    g_toon.feature = false;
    memset(g_toon.painted, 0, sizeof g_toon.painted);
    shape_begin(g_toon.radius);
}

static void start_part(int group)
{
    g_toon.group = (g_toon.group + (group == TOON_JOIN ? 0 : 1)) % 127;
    if (group != TOON_JOIN) {
        g_toon.feature = group == TOON_FEATURE;
    }
    g_toon.depth = g_toon.depth > -128 ? g_toon.depth - 1 : -128;
}

static void put(int x, int y, uint32_t colour)
{
    if (x < -g_toon.radius || x > g_toon.radius || y < -g_toon.radius || y > g_toon.radius) {
        return;
    }
    g_toon.painted[y + g_toon.radius][x + g_toon.radius] = true;
    shape_set(x, y, (int)colour, g_toon.depth, g_toon.feature ? SHAPE_FEATURE - g_toon.group : g_toon.group);        /* each feature its own group, all below SHAPE_FEATURE */
}

/* A shape: is the figure point in it, and which way does its surface face there? */
typedef bool (*Inside)(ToonPt p, const void *shape, ToonPt *normal);

/* Paints `inside` over the figure box lo..hi. */
static void fill(Inside inside, const void *shape, ToonPt lo, ToonPt hi, uint32_t colour, ToonShade shade)
{
    const ToonPt corners[4] = { place(lo), place((ToonPt){ hi.x, lo.y }), place(hi), place((ToonPt){ lo.x, hi.y }) };
    float x0 = corners[0].x, x1 = corners[0].x, y0 = corners[0].y, y1 = corners[0].y;
    for (int i = 1; i < 4; i++) {
        x0 = minf(x0, corners[i].x);
        x1 = maxf(x1, corners[i].x);
        y0 = minf(y0, corners[i].y);
        y1 = maxf(y1, corners[i].y);
    }
    for (int y = (int)floorf(y0) - 1; y <= (int)ceilf(y1) + 1; y++) {
        for (int x = (int)floorf(x0) - 1; x <= (int)ceilf(x1) + 1; x++) {
            ToonPt normal = { 0.0f, 0.0f };
            const ToonPt p = unplace((float)x + 0.5f, (float)y + 0.5f);
            if (inside(p, shape, &normal)) {
                put(x, y + g_toon.rise, shade == TOON_FLAT ? colour : tone(colour, 0.95f * lit(normal)));
            }
        }
    }
}

typedef struct Oval {
    ToonPt at;
    float rx, ry, c, s;
} Oval;

static bool in_oval(ToonPt p, const void *shape, ToonPt *normal)
{
    const Oval *o = shape;
    const float dx = p.x - o->at.x, dy = p.y - o->at.y;
    const float u = (dx * o->c + dy * o->s) / o->rx, v = (-dx * o->s + dy * o->c) / o->ry;
    *normal = (ToonPt){ u * o->c - v * o->s, u * o->s + v * o->c };
    return u * u + v * v <= 1.0f;
}

void toon_ellipse(ToonPt at, float rx, float ry, float angle, uint32_t colour, ToonShade shade, int group)
{
    const float thin = THINNEST_PX / g_toon.stance.scale;
    const Oval oval = { at, maxf(rx, thin), maxf(ry, thin), cosf(angle), sinf(angle) };
    const float reach = maxf(oval.rx, oval.ry);
    start_part(group);
    fill(in_oval, &oval, (ToonPt){ at.x - reach, at.y - reach }, (ToonPt){ at.x + reach, at.y + reach }, colour, shade);
}

void toon_ball(ToonPt at, float r, uint32_t colour, int group)
{
    toon_ellipse(at, r, r, 0.0f, colour, TOON_ROUND, group);
}

typedef struct Stroke {
    ToonPt pts[CURVE_STEPS + 1];
    float half[CURVE_STEPS + 1];
    int count;
} Stroke;

static bool in_stroke(ToonPt p, const void *shape, ToonPt *normal)
{
    const Stroke *k = shape;
    float best = 2.0f;                  /* how deep in: the distance over the width there, the least wins */
    for (int i = 0; i + 1 < k->count; i++) {
        const ToonPt a = k->pts[i], b = k->pts[i + 1];
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float len2 = dx * dx + dy * dy;
        const float t = len2 > 0.0f ? clampf(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
        const float half = k->half[i] + (k->half[i + 1] - k->half[i]) * t;
        const float ox = p.x - (a.x + dx * t), oy = p.y - (a.y + dy * t);
        const float away = hypotf(ox, oy) / half;
        if (away < best) {
            best = away;
            *normal = (ToonPt){ ox / half, oy / half };
        }
    }
    return best <= 1.0f;
}

static void stroke(const Stroke *k, uint32_t colour, ToonShade shade, int group)
{
    ToonPt lo = k->pts[0], hi = k->pts[0];
    float wide = 0.0f;
    for (int i = 0; i < k->count; i++) {
        lo = (ToonPt){ minf(lo.x, k->pts[i].x), minf(lo.y, k->pts[i].y) };
        hi = (ToonPt){ maxf(hi.x, k->pts[i].x), maxf(hi.y, k->pts[i].y) };
        wide = maxf(wide, k->half[i]);
    }
    start_part(group);
    fill(in_stroke, k, (ToonPt){ lo.x - wide, lo.y - wide }, (ToonPt){ hi.x + wide, hi.y + wide }, colour, shade);
}

void toon_limb(ToonPt a, ToonPt b, float wa, float wb, uint32_t colour, ToonShade shade, int group)
{
    const float thin = THINNEST_PX / g_toon.stance.scale;
    const Stroke k = { { a, b }, { maxf(wa, thin), maxf(wb, thin) }, 2 };
    stroke(&k, colour, shade, group);
}

void toon_curve(ToonPt a, ToonPt b, ToonPt c, ToonPt d, float wa, float wd, uint32_t colour, ToonShade shade, int group)
{
    const float thin = THINNEST_PX / g_toon.stance.scale;
    Stroke k = { .count = CURVE_STEPS + 1 };
    for (int i = 0; i <= CURVE_STEPS; i++) {
        const float t = (float)i / (float)CURVE_STEPS, u = 1.0f - t;
        const float wa3 = u * u * u, wb3 = 3.0f * u * u * t, wc3 = 3.0f * u * t * t, wd3 = t * t * t;
        k.pts[i] = (ToonPt){ a.x * wa3 + b.x * wb3 + c.x * wc3 + d.x * wd3, a.y * wa3 + b.y * wb3 + c.y * wc3 + d.y * wd3 };
        k.half[i] = maxf(wa + (wd - wa) * t, thin);
    }
    stroke(&k, colour, shade, group);
}

typedef struct Polygon {
    const ToonPt *points;
    int count;
    ToonPt middle;
    float half_w, half_h;
} Polygon;

static bool in_polygon(ToonPt p, const void *shape, ToonPt *normal)
{
    const Polygon *g = shape;
    bool inside = false;
    for (int i = 0, j = g->count - 1; i < g->count; j = i++) {
        const ToonPt a = g->points[i], b = g->points[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) {
            inside = !inside;
        }
    }
    /* Lit as if it bulged: by where on its box the point lies. */
    *normal = (ToonPt){ (p.x - g->middle.x) / g->half_w * 0.8f, (p.y - g->middle.y) / g->half_h * 0.8f };
    return inside;
}

void toon_poly(const ToonPt *points, int count, uint32_t colour, ToonShade shade, int group)
{
    if (points == NULL || count < 3 || count > TOON_MAX_POINTS) {
        return;
    }
    ToonPt lo = points[0], hi = points[0];
    for (int i = 1; i < count; i++) {
        lo = (ToonPt){ minf(lo.x, points[i].x), minf(lo.y, points[i].y) };
        hi = (ToonPt){ maxf(hi.x, points[i].x), maxf(hi.y, points[i].y) };
    }
    const Polygon polygon = { points, count, toon_mix(lo, hi, 0.5f), maxf((hi.x - lo.x) / 2.0f, 1.0f), maxf((hi.y - lo.y) / 2.0f, 1.0f) };
    start_part(group);
    fill(in_polygon, &polygon, lo, hi, colour, shade);
}

void toon_dot(ToonPt at, uint32_t colour, int group)
{
    const ToonPt p = place(at);
    start_part(group);
    put((int)floorf(p.x), (int)floorf(p.y) + g_toon.rise, colour);
}

void toon_stamp(const ToonStamp *stamp, ToonPt shift, bool flip, int group)
{
    if (stamp == NULL) {
        return;
    }
    const int dx = (int)lroundf(shift.x), dy = (int)lroundf(shift.y);
    start_part(group);
    for (int j = 0; j < stamp->rows; j++) {
        for (int i = 0; stamp->row[j][i] != '\0'; i++) {
            const ToonInk *ink = stamp->inks;
            while (ink->key != '\0' && ink->key != stamp->row[j][i]) {
                ink++;
            }
            if (ink->key != '\0') {
                const int across = (flip ? -(stamp->x + i) - 1 : stamp->x + i) + dx;
                put(g_toon.stance.dir < 0 ? -across - 1 : across, stamp->y + j + dy + g_toon.rise, ink->colour);
            }
        }
    }
}

void toon_fade(ToonPt from, ToonPt to, int least)
{
    const float dx = to.x - from.x, dy = to.y - from.y;
    const float len2 = maxf(dx * dx + dy * dy, 1.0f);
    for (int y = -g_toon.radius; y <= g_toon.radius; y++) {
        for (int x = -g_toon.radius; x <= g_toon.radius; x++) {
            if (!g_toon.painted[y + g_toon.radius][x + g_toon.radius]) {
                continue;
            }
            const ToonPt p = unplace((float)x + 0.5f, (float)(y - g_toon.rise) + 0.5f);
            const float u = clampf(((p.x - from.x) * dx + (p.y - from.y) * dy) / len2, 0.0f, 1.0f);
            const float alpha = 255.0f - (float)(255 - least) * u * u * (3.0f - 2.0f * u);
            shape_fade(x, y, mini(dither_level(alpha / 4.0f, x, y) * 4, 255));      /* (the glow's own fine steps: none is seen) */
        }
    }
}

void toon_gap(ToonPt at, float r)
{
    const int group = g_toon.feature ? SHAPE_FEATURE - g_toon.group : g_toon.group;
    for (int y = -g_toon.radius; y <= g_toon.radius; y++) {
        for (int x = -g_toon.radius; x <= g_toon.radius; x++) {
            const ToonPt p = unplace((float)x + 0.5f, (float)(y - g_toon.rise) + 0.5f);
            if (hypotf(p.x - at.x, p.y - at.y) <= r) {
                shape_joint(x, y, group);
            }
        }
    }
}

void toon_gap_tip(ToonPt joint, ToonPt next, float half_width)
{
    const float length = hypotf(next.x - joint.x, next.y - joint.y);
    const float back = length > 0.0f ? half_width / length : 0.0f;
    toon_gap(toon_pt(joint.x - (next.x - joint.x) * back, joint.y - (next.y - joint.y) * back), half_width * GAP_TIP);
}

void toon_end(SDL_Renderer *renderer, int x, int y, uint32_t outline, int rim)
{
    shape_end(renderer, x, y - g_toon.rise, outline, rim);
}

void toon_end_body(SDL_Renderer *renderer, int x, int y, uint32_t outline, int rim)
{
    shape_end_body(renderer, x, y - g_toon.rise, outline, rim);
}
