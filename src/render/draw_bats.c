/*
 * draw_bats.[ch] - The cave's bats.
 */
#include "render/draw_frozen.h"
#include "npc/freeze.h"
#include "render/draw_bats.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define BAT_OUTLINE   0x1a1018
#define BAT_FUR       0x6e5448
#define BAT_FUR_LIT   0x9a7868
#define BAT_BELLY     0xb89a84
#define BAT_EAR_IN    0xd48a7a
#define BAT_MEMB      0x573a44
#define BAT_MEMB_LIT  0x84565c
#define BAT_MEMB_EDGE 0x2c1a24
#define BAT_BONE      0x241520
#define BAT_EYE       0xff5a1e
#define BAT_EYE_HOT   0xffd060

#define NO_COLOUR     (-1)
#define DEG           0.017453293f
#define SHOULDER_ARM  6.0f      /* shoulder to wrist, px */
#define FINGERS       3

typedef struct Pt {
    float x, y;
} Pt;

/* One wing in the bat's own picture (x right, y down, head up): the shoulder, the wrist, three finger tips with the
 * scallop between each pair of them, and the hip: the outline of the membrane in order. */
typedef struct Wing {
    Pt shoulder, wrist, hip;
    Pt tip[FINGERS];
    Pt scallop[FINGERS];    /* between tip 0 and 1, tip 1 and 2, and tip 2 and the hip */
} Wing;

static Pt pt(float x, float y)
{
    return (Pt){ x, y };
}

static float dist_to_segment(Pt p, Pt a, Pt b)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len2 = dx * dx + dy * dy;
    const float u = len2 > 0.0f ? clampf(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
    return hypotf(p.x - (a.x + dx * u), p.y - (a.y + dy * u));
}

static bool in_triangle(Pt p, Pt a, Pt b, Pt c)
{
    const float d1 = (p.x - b.x) * (a.y - b.y) - (a.x - b.x) * (p.y - b.y);
    const float d2 = (p.x - c.x) * (b.y - c.y) - (b.x - c.x) * (p.y - c.y);
    const float d3 = (p.x - a.x) * (c.y - a.y) - (c.x - a.x) * (p.y - a.y);
    const bool neg = d1 < 0.0f || d2 < 0.0f || d3 < 0.0f;
    const bool pos = d1 > 0.0f || d2 > 0.0f || d3 > 0.0f;
    return !(neg && pos);
}

/* The value of an ellipse's equation: under 1 is inside, and the nearer to 1 the nearer the rim. */
static float ellipse(Pt p, float cx, float cy, float rx, float ry)
{
    const float dx = (p.x - cx) / rx;
    const float dy = (p.y - cy) / ry;
    return dx * dx + dy * dy;
}

/* The wing of `side` (-1 left, +1 right) at `flap` (-1 right up .. +1 right down): the arm out to the wrist, three
 * fingers fanning from it back toward the hip, the membrane scalloped between their tips. */
static Wing make_wing(float side, float flap)
{
    static const float k_fan[FINGERS] = { -10.0f, 22.0f, 50.0f };        /* each finger's angle off the arm, degrees */
    static const float k_length[FINGERS] = { 9.0f, 9.0f, 7.5f };
    const float phi = (-58.0f + 108.0f * (flap * 0.5f + 0.5f)) * DEG;   /* the arm's angle: up is negative */
    Wing wing;
    wing.shoulder = pt(side * 2.4f, -0.4f);
    wing.wrist = pt(wing.shoulder.x + side * SHOULDER_ARM * cosf(phi), wing.shoulder.y + SHOULDER_ARM * sinf(phi));
    wing.hip = pt(side * 2.2f, 5.4f);
    for (int i = 0; i < FINGERS; i++) {
        const float angle = phi + k_fan[i] * DEG;
        wing.tip[i] = pt(wing.wrist.x + side * k_length[i] * cosf(angle), wing.wrist.y + k_length[i] * sinf(angle));
    }
    for (int i = 0; i < FINGERS; i++) {
        const Pt next = i + 1 < FINGERS ? wing.tip[i + 1] : wing.hip;
        const Pt mid = pt((wing.tip[i].x + next.x) / 2.0f, (wing.tip[i].y + next.y) / 2.0f);
        const float pull = 0.22f;               /* the edge sags in toward the wrist between the fingers */
        wing.scallop[i] = pt(mid.x + (wing.wrist.x - mid.x) * pull, mid.y + (wing.wrist.y - mid.y) * pull);
    }
    return wing;
}

/* The ring of points round the membrane, in order. */
static int wing_ring(const Wing *wing, Pt *ring)
{
    int n = 0;
    ring[n++] = wing->shoulder;
    ring[n++] = wing->wrist;
    for (int i = 0; i < FINGERS; i++) {
        ring[n++] = wing->tip[i];
        ring[n++] = wing->scallop[i];
    }
    ring[n++] = wing->hip;
    return n;
}

/* The colour of the wing at `p`, or NO_COLOUR: bones, the dark edge, then the membrane (lighter on top). */
static int wing_colour(const Wing *wing, Pt p)
{
    Pt ring[2 + 2 * FINGERS + 1];
    const int n = wing_ring(wing, ring);
    if (dist_to_segment(p, wing->shoulder, wing->wrist) < 0.75f) {
        return BAT_BONE;
    }
    for (int i = 0; i < FINGERS; i++) {
        if (dist_to_segment(p, wing->wrist, wing->tip[i]) < 0.6f) {
            return BAT_BONE;
        }
    }
    for (int i = 2; i + 1 < n; i++) {           /* the trailing edge, from the first tip round to the hip */
        if (dist_to_segment(p, ring[i], ring[i + 1]) < 0.55f) {
            return BAT_MEMB_EDGE;
        }
    }
    for (int i = 2; i + 1 < n; i++) {
        if (in_triangle(p, wing->wrist, ring[i], ring[i + 1])) {
            return p.y < wing->wrist.y + 1.5f ? BAT_MEMB_LIT : BAT_MEMB;
        }
    }
    return in_triangle(p, wing->shoulder, wing->wrist, wing->hip) ? BAT_MEMB_LIT : NO_COLOUR;
}

/* An ear of `side`: a pointed triangle leaning outward, pink inside. `flick` throws it out and down a little. */
static int ear_colour(Pt p, float side, float flick)
{
    const Pt a = pt(side * 0.9f, -4.4f);
    const Pt b = pt(side * 3.5f, -3.7f);
    const Pt tip = pt(side * (3.9f + flick * 1.2f), -9.6f + flick * 1.4f);
    if (!in_triangle(p, a, b, tip)) {
        return NO_COLOUR;
    }
    const Pt centre = pt((a.x + b.x + tip.x) / 3.0f, (a.y + b.y + tip.y) / 3.0f);
    const Pt ia = pt(centre.x + (a.x - centre.x) * 0.55f, centre.y + (a.y - centre.y) * 0.55f);
    const Pt ib = pt(centre.x + (b.x - centre.x) * 0.55f, centre.y + (b.y - centre.y) * 0.55f);
    const Pt itip = pt(centre.x + (tip.x - centre.x) * 0.55f, centre.y + (tip.y - centre.y) * 0.55f);
    return in_triangle(p, ia, ib, itip) ? BAT_EAR_IN : BAT_OUTLINE;
}

/* The head: ears, a round skull with a pale muzzle and a dark nose, and the eyes (embers when it is awake). */
static int head_colour(Pt p, float eyes, float flick)
{
    if (eyes > 0.5f && fabsf(fabsf(p.x) - 1.4f) < 0.75f && fabsf(p.y + 2.9f) < 0.75f) {
        return fabsf(fabsf(p.x) - 1.4f) < 0.4f && fabsf(p.y + 2.9f) < 0.4f ? BAT_EYE_HOT : BAT_EYE;
    }
    if (eyes <= 0.5f && fabsf(fabsf(p.x) - 1.4f) < 0.9f && fabsf(p.y + 2.9f) < 0.35f) {
        return BAT_OUTLINE;                                         /* shut */
    }
    if (fabsf(p.x) < 0.55f && fabsf(p.y + 1.3f) < 0.55f) {
        return BAT_OUTLINE;                                         /* the nose */
    }
    const float skull = ellipse(p, 0.0f, -2.4f, 3.3f, 3.0f);
    if (skull < 1.0f) {
        if (ellipse(p, 0.0f, -1.1f, 1.5f, 1.1f) < 1.0f) {
            return BAT_BELLY;                                       /* the muzzle */
        }
        return skull > 0.8f ? BAT_OUTLINE : (p.x > 0.4f && p.y < -2.4f ? BAT_FUR_LIT : BAT_FUR);
    }
    const int ear = ear_colour(p, -1.0f, flick);
    return ear != NO_COLOUR ? ear : ear_colour(p, 1.0f, 0.0f);
}

/* The body of a bat in flight: a furry torso with a pale chest, and two tiny feet. */
static int torso_colour(Pt p)
{
    const float d = ellipse(p, 0.0f, 2.4f, 2.8f, 3.9f);
    if (d < 1.0f) {
        if (d > 0.82f) {
            return BAT_OUTLINE;
        }
        return fabsf(p.x) < 1.3f && p.y > 0.8f ? BAT_BELLY : (p.x > 0.5f && p.y < 3.0f ? BAT_FUR_LIT : BAT_FUR);
    }
    return fabsf(fabsf(p.x) - 1.4f) < 0.6f && fabsf(p.y - 6.5f) < 0.6f ? BAT_OUTLINE : NO_COLOUR;
}

/* The wings wrapped round it like a cloak, a seam down the front and the thumb claws at the shoulders. */
static int cloak_colour(Pt p)
{
    const float d = ellipse(p, 0.0f, 3.0f, 3.9f, 5.3f);
    if (d < 1.0f) {
        if (d > 0.78f) {
            return BAT_OUTLINE;
        }
        if (fabsf(p.x) < 0.5f || (fabsf(fabsf(p.x) - 2.1f) < 0.45f && p.y > 1.0f)) {
            return BAT_BONE;
        }
        return p.x > 0.3f && p.y < 3.0f ? BAT_MEMB_LIT : BAT_MEMB;
    }
    return fabsf(fabsf(p.x) - 4.2f) < 0.5f && fabsf(p.y + 0.6f) < 0.5f ? BAT_BONE : NO_COLOUR;
}

typedef struct Look {
    BatPose pose;
    Wing left, right;
    float cs, sn;       /* the rotation: tilt */
} Look;

/* What colour is the bat at the point (x, y) of its own picture? */
static int colour_at(const Look *look, Pt p)
{
    const int head = head_colour(p, look->pose.eyes, look->pose.ear);
    if (head != NO_COLOUR) {
        return head;
    }
    if (look->pose.folded) {
        return cloak_colour(p);
    }
    const int torso = torso_colour(p);
    if (torso != NO_COLOUR) {
        return torso;
    }
    const int left = wing_colour(&look->left, p);
    return left != NO_COLOUR ? left : wing_colour(&look->right, p);
}

/* Where the bat's own point (x, y) is on the screen, relative to its middle. */
static Pt to_screen(const Look *look, float x, float y)
{
    return pt(x * look->cs - y * look->sn, x * look->sn + y * look->cs);
}

static void paint_bat(SDL_Renderer *renderer, const Look *look, int cx, int cy)
{
    const int reach = 17;                                           /* the widest it can be, either way */
    for (int sy = -reach; sy <= reach; sy++) {
        for (int sx = -reach; sx <= reach; sx++) {
            /* The inverse turn: the screen pixel to the picture. */
            const Pt p = pt((float)sx * look->cs + (float)sy * look->sn, -(float)sx * look->sn + (float)sy * look->cs);
            const int colour = colour_at(look, p);
            if (colour != NO_COLOUR) {
                fill_square(renderer, (uint32_t)colour, cx + sx, cy + sy, 1);
            }
        }
    }
}

void draw_bats(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &game->bats.items[i];
        const int sx = origin_x + to_pixel(bat->pos.x);
        if (!bat->active || sx < -24 || sx > view_w + 24) {
            continue;
        }
        Look look;
        look.pose = bat_pose(bat);
        /* It leans into the way it is going; a knocked-out one's spin is already turned that way. */
        const float tilt = look.pose.tilt * (bat->phase == BAT_STRUCK ? 1.0f : (float)bat->facing) * DEG;
        look.cs = cosf(tilt);
        look.sn = sinf(tilt);
        look.left = make_wing(-1.0f, look.pose.wing);
        look.right = make_wing(1.0f, look.pose.wing);
        const int sy = to_pixel(bat->pos.y);

        /* Asleep, and while it pushes out of the roof, it is only seen below the rock's edge. */
        const bool inside_roof = bat->phase == BAT_ASLEEP || bat->phase == BAT_WAKE;
        if (inside_roof) {
            const SDL_Rect clip = { 0, CAVE_ROOF_ROWS * TILE_SIZE, view_w, SCREEN_H - CAVE_ROOF_ROWS * TILE_SIZE };
            SDL_RenderSetClipRect(renderer, &clip);
        }
        if (look.pose.eyes > 0.1f) {
            const Pt head = to_screen(&look, 0.0f, -2.9f);
            lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE, sx + to_pixel(head.x), sy + to_pixel(head.y),
                          (int)(30.0f + 40.0f * look.pose.eyes));
        }
        const SDL_Rect box = { sx - 12, sy - 9, 24, 18 };
        if (bat->frozen > 0.0f) {
            frost_begin(box.x, box.y, freeze_amount(bat->frozen), (float)game->level_ticks * TICK_DT);
        }
        paint_bat(renderer, &look, sx, sy);
        frost_end();
        if (bat->frozen > 0.0f) {
            draw_frozen(renderer, box, freeze_amount(bat->frozen), (uint32_t)i, (float)game->level_ticks * TICK_DT);
        }
        if (inside_roof) {
            SDL_RenderSetClipRect(renderer, NULL);
        }
    }
}
