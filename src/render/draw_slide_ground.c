/*
 * draw_slide_ground.[ch] - The mountain itself (see draw_slide_ground.h).
 */
#include "render/draw_slide_ground.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define SNOW_LIT 0xfbfdffu
#define SNOW_RIM 0xfff1e8u              /* the low sun's coral on the very top */
#define SNOW_BODY 0xe6effcu
#define SNOW_SHADE 0xc3d4f2u
#define SNOW_DEEP 0x9db4e8u
#define SNOW_FOOT 0x7d97d8u
#define SNOW_DASH 0xd2defaU

#define ICE_RIM 0xeafaffu
#define ICE_BODY 0xa7defcu
#define ICE_DEEP 0x5fb2ecu
#define ICE_FOOT 0x3f86d4u

#define WOOD_LIT 0xe6aa66u
#define WOOD 0xb9783au
#define WOOD_SHADE 0x7a4a28u
#define WOOD_DEEP 0x3f2a2eu
#define WOOD_SEAM 0x5d3a24u

#define CHASM_RIM 0x6aa8ecu
#define CHASM_MID 0x2f5fb0u
#define CHASM_DEEP 0x16296eu
#define CHASM_FLOOR 0x0b1240u

static void column(SDL_Renderer *renderer, int x, int y0, int y1, uint32_t rgb)
{
    if (y1 <= y0 || y1 <= 0 || y0 >= SCREEN_H) {
        return;
    }
    y0 = clampi(y0, 0, SCREEN_H);
    y1 = clampi(y1, 0, SCREEN_H);
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), 255);
    const SDL_Rect r = { x, y0, 1, y1 - y0 };
    SDL_RenderFillRect(renderer, &r);
}

/* Where depth `d` (px under the surface) switches colour, jittered by a Bayer dither so the bands meet in a short dithered seam. */
static int band(int d, int x, int edge)
{
    return d + (bayer4(x, edge) - 8) / 3 >= edge ? 1 : 0;
}

static const SlideRamp *crevasse_at(const SlideCourse *course, float x);

float slide_hillside_height(float x)
{
    return 46.0f + 12.0f * sinf(x * 0.011f) + 6.0f * sinf(x * 0.031f + 1.3f);
}

float slide_run_line_y(const SlideCourse *course, float x)
{
    const SlideRamp *ramp = crevasse_at(course, x);
    if (ramp == NULL) {
        return slide_ground_y(course, x);
    }
    const float t = (x - ramp->lip_x) / (ramp->land_x - ramp->lip_x);                /* over a crevasse: the line the two banks would make */
    return ramp->lip_y + (slide_ground_y(course, ramp->land_x) - ramp->lip_y) * t;
}

void draw_slide_hillside(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view)
{
    for (int sx = 0; sx < view->w; sx++) {
        const float x = (float)(sx - view->ox);
        const int sy = to_pixel(slide_run_line_y(course, x)) + view->oy;
        const int top = sy - to_pixel(slide_hillside_height(x));
        column(renderer, sx, top, top + 2, 0xf4f9ff);
        column(renderer, sx, top + 2, top + 12, 0xd7e3f8);
        column(renderer, sx, top + 12, SCREEN_H, 0xbdd0f2);                       /* all the way down: the run and the gorge are painted over it, so no sky shows through */
    }
}

static uint32_t snow_colour(int depth, int sx, float lit, int wob)
{
    depth += wob;
    if (depth < 1) {
        return lit > 0.55f ? SNOW_RIM : SNOW_LIT;
    }
    if (depth < 3) {
        return SNOW_LIT;
    }
    if (!band(depth, sx, 14)) {
        return SNOW_BODY;
    }
    if (!band(depth, sx, 40)) {
        return SNOW_SHADE;
    }
    return band(depth, sx, 90) ? SNOW_FOOT : SNOW_DEEP;
}

/* Packed ice: a glassy rim, then ice-blue deepening with depth (dithered, no bands) and short gleams frozen into its layers. */
static uint32_t ice_colour(int depth, int sx)
{
    if (depth < 2) {
        return ICE_RIM;
    }
    const int level = dither_level(clampf((float)depth / 150.0f, 0.0f, 1.0f) * 2.0f, sx, depth / 2);        /* (rows are 2 px: the matrix steps once a row, or it stripes) */
    uint32_t rgb = level <= 0 ? ICE_BODY : level == 1 ? ICE_DEEP : ICE_FOOT;
    /* Gleams lie in the ice's own layers (parallel to the surface), short dashes, never a streak across them. */
    const uint32_t h = hash2(sx / 9, depth / 8, 0x1ce5u);
    if ((h % 6u) == 0u && (sx % 9) < 3 && (depth % 8) < 2 && depth < 190) {
        rgb = rgb_mix(rgb, 0xffffff, 110);
    }
    if (((sx * 3 + depth) % 131) < 2 && depth > 24) {
        rgb = rgb_mix(rgb, ICE_RIM, 90);
    }
    return rgb;
}

static const SlideRamp *crevasse_at(const SlideCourse *course, float x)
{
    for (int i = 0; i < course->ramp_count; i++) {
        if (x >= course->ramps[i].lip_x && x <= course->ramps[i].land_x) {
            return &course->ramps[i];
        }
    }
    return NULL;
}

/* A column of the crevasse: the rim between the lip and the landing, then ice walls falling to the blue dark and a floor. */
static void draw_chasm_column(SDL_Renderer *renderer, const SlideCourse *course, float x, int sx, int floor_y, const SlideView *view)
{
    const int rim = to_pixel(slide_run_line_y(course, x)) + view->oy;
    const int wx = sx - view->ox;
    column(renderer, sx, rim, rim + 2, 0xf4f9ff);                     /* the snow cornice over the edge */
    const int depth = clampi(floor_y - rim, 60, 230);                    /* a gorge always, even where the ground's hump has barely begun */
    const uint32_t seam = hash2(wx / 7, 5, 0x5c1du);
    for (int y = rim + 2; y < SCREEN_H; y++) {
        const float u = clampf((float)(y - rim) / (float)depth, 0.0f, 1.0f);
        if (y >= rim + depth && y == rim + depth) {
            column(renderer, sx, y, y + 3, 0x7fa6e8);                      /* the floor's ice, a shelf far down */
        }
        /* The walls fall through ice-blue into violet dark, dithered where the bands meet. */
        const int level = dither_level(u * 3.0f, wx, y);
        uint32_t rgb = level <= 0 ? CHASM_RIM : level == 1 ? CHASM_MID : level == 2 ? 0x23428eu : CHASM_DEEP;
        const int cell = (wx + (int)(seam % 5u)) / 5;
        if ((cell + y / 11) % 4 == 0 && u < 0.8f) {
            rgb = rgb_mix(rgb, 0xbfe3ff, 70);                          /* bands of older ice in the walls */
        }
        if ((wx % 13) == 0 && u > 0.1f && u < 0.7f) {
            rgb = rgb_mix(rgb, 0xffffff, 55);                          /* a vertical gleam */
        }
        column(renderer, sx, y, y + 1, rgb);
    }
    if (wx % 6 < 2) {                                                  /* icicles hanging from the rim */
        const int len = 3 + (int)(hash2(wx / 6, 9, 0x1c1cu) % 7u);
        column(renderer, sx, rim + 2, rim + 2 + len, 0xdff2ff);
    }
}

/* ---- Where one ground meets another ------------------------------------------------------------------
 * The ground is not cut in vertical slices (the user, 2026-12-19: "the transition is just one straight vertical line"). Packed ice lies UNDER the snow as a lens that
 * widens with depth, so the boundary runs away from the surface at a slant in a ragged, stratified line; across it the two grounds mix through a Bayer dither a few pixels wide;
 * the powder's soft heaps thin out over a dozen pixels; and a wooden trestle sinks into the snow instead of ending in a wall. */

static bool icy(SlideSurface surface)
{
    return surface == SURFACE_ICE || surface == SURFACE_CHUTE;
}

/* How much of the ground at world x and depth d (px under the surface) is ice, 0..1: the ice of the surface at the same x, or of a surface that is up to ~1.1 d away on either side (a lens that meets the surface at a slant of about 42 degrees). */
static float ice_cover(const SlideCourse *course, float x, int d)
{
    const float reach = 1.1f * (float)d + 6.0f * (float)(hash2(d / 4, 3, 0x1ce0u) % 3u);        /* ragged strata */
    const float spread = 3.0f + 0.12f * (float)d;                                              /* the dither is wider the deeper it lies */
    float left = 0.0f;
    float right = 0.0f;
    for (int k = -2; k <= 2; k++) {
        left += icy(slide_ground_surface(course, x - reach + spread * (float)k)) ? 1.0f : 0.0f;
        right += icy(slide_ground_surface(course, x + reach + spread * (float)k)) ? 1.0f : 0.0f;
    }
    return fmaxf(left, right) / 5.0f;
}

/* The share of powder within 8 px either side of x. */
static float powder_cover(const SlideCourse *course, float x)
{
    float n = 0.0f;
    for (int k = -2; k <= 2; k++) {
        n += slide_ground_surface(course, x + 4.0f * (float)k) == SURFACE_POWDER ? 1.0f : 0.0f;
    }
    return n / 5.0f;
}

/* How far x is from the nearest ground that is not a wooden structure (a ramp or a half-pipe), up to 30 px. */
static float structure_edge(const SlideCourse *course, float x)
{
    for (int k = 0; k <= 15; k++) {
        const float dx = 2.0f * (float)k;
        const SlideSurface a = slide_ground_surface(course, x - dx);
        const SlideSurface b = slide_ground_surface(course, x + dx);
        if ((a != SURFACE_RAMP && a != SURFACE_PIPE) || (b != SURFACE_RAMP && b != SURFACE_PIPE)) {
            return dx;
        }
    }
    return 30.0f;
}

/* A ground column: the surface's own top, then the body under it as a mix of snow and ice. */
static void draw_body(SDL_Renderer *renderer, const SlideCourse *course, int sx, float x, int sy, int from, int lit_wob, float lit, float time, bool near_chasm)
{
    const int world_x = (int)floorf(x);
    const float powder = powder_cover(course, x);
    for (int d = from; d < SCREEN_H - sy; d += 2) {
        const float ice = ice_cover(course, x, d);
        uint32_t rgb;
        if (ice * 16.0f > (float)bayer4(sx, d / 2) + 0.5f) {
            rgb = ice_colour(d, sx);
        } else {
            rgb = powder * 16.0f > (float)bayer4(sx, d / 2) + 0.5f && d < 5 ? 0xffffffu : snow_colour(d, sx, lit, lit_wob);
            if (near_chasm) {
                rgb = rgb_mix(rgb, CHASM_RIM, 110);                 /* the edge's snow sinks toward the blue of the gorge */
            }
        }
        column(renderer, sx, sy + d, sy + d + 2, rgb);
    }
    if (powder > 0.0f) {
        const int heap = (int)lroundf(powder * (1.0f + (float)(hash2(world_x / 3, 7, 0x70dau) % 3u)));        /* soft heaps over the line, thinning out toward the edge */
        column(renderer, sx, sy - heap, sy, 0xffffff);
    }
    const float edge = ice_cover(course, x, 0);
    if (edge > 0.0f && edge < 1.0f && (hash2(world_x / 3, 13, 0x5170u) & 1u) != 0u) {
        column(renderer, sx, sy - 2, sy, SNOW_LIT);                 /* a drift of snow spilled over the ice's edge */
    }
    if (ice_cover(course, x, 6) > 0.99f && ((world_x + (int)(time * 90.0f)) % 37) < 2) {
        column(renderer, sx, sy + 1, sy + 3, 0xffffff);             /* a gleam that slides along the ice */
    }
    /* Wind-carved dashes in the snow, a little lighter or bluer, flowing with the run. */
    if (edge < 0.5f) {
        const uint32_t h = hash2(world_x / 5, 11, 0xd45eu);
        if ((h & 7u) == 0u && (world_x % 5) < 4) {
            column(renderer, sx, sy + 4 + (int)((h >> 8) % 12u), sy + 5 + (int)((h >> 8) % 12u), SNOW_DASH);
        }
    }
}

/* A wooden ramp or half-pipe: its deck, and under it a trestle that grows out of the snow (it is as deep as it is far from the structure's end) over the snow's own body. */
static void draw_structure_column(SDL_Renderer *renderer, const SlideCourse *course, int sx, float x, int sy, bool ramp, int wob, float lit, float time)
{
    const int world_x = (int)floorf(x);
    const int deck = ramp ? 7 : 6;
    column(renderer, sx, sy, sy + 1, WOOD_LIT);
    if (ramp) {
        column(renderer, sx, sy + 1, sy + 5, (world_x % 9) == 0 ? WOOD_SEAM : WOOD);
    } else {
        column(renderer, sx, sy + 1, sy + 4, (world_x % 11) == 0 ? WOOD_SEAM : WOOD);
    }
    column(renderer, sx, sy + deck - 2, sy + deck, WOOD_SHADE);
    draw_body(renderer, course, sx, x, sy, deck, wob, lit, time, false);
    if (ramp) {
        const int depth = (int)lroundf(15.0f * clampf(structure_edge(course, x) / 26.0f, 0.0f, 1.0f));
        const bool post = (world_x % 22) < 3;
        column(renderer, sx, sy + deck, sy + deck + depth, post ? WOOD : WOOD_DEEP);
    }
}

void draw_slide_ground(SDL_Renderer *renderer, const SlideCourse *course, const SlideView *view, float time)
{
    for (int sx = 0; sx < view->w; sx++) {
        const float x = (float)(sx - view->ox);
        const int sy = to_pixel(slide_ground_y(course, x)) + view->oy;
        const SlideSurface surface = slide_ground_surface(course, x);
        const float angle = slide_ground_angle(course, x);
        const float lit = clampf(1.0f - angle * 1.1f, 0.0f, 1.0f);
        const int wob = (int)lroundf(5.0f * sinf(x * 0.021f) + 3.0f * sinf(x * 0.057f + 1.0f));        /* the dunes: bands that roll with the snow */
        const SlideRamp *chasm = surface == SURFACE_CREVASSE ? crevasse_at(course, x) : NULL;
        const bool near_chasm = chasm == NULL && (crevasse_at(course, x + 7.0f) != NULL || crevasse_at(course, x - 7.0f) != NULL);
        if (chasm != NULL) {
            draw_chasm_column(renderer, course, x, sx, sy, view);
            continue;
        }
        if (sy >= SCREEN_H) {
            continue;
        }
        if (surface == SURFACE_RAMP || surface == SURFACE_PIPE) {
            draw_structure_column(renderer, course, sx, x, sy, surface == SURFACE_RAMP, wob, lit, time);
        } else {
            draw_body(renderer, course, sx, x, sy, 0, wob, lit, time, near_chasm);
        }
    }
}
