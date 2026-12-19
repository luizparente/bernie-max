/*
 * draw_slide_avalanche.[ch] - The avalanche (see draw_slide_avalanche.h).
 */
#include "render/draw_slide_avalanche.h"

#include <math.h>
#include <stdbool.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_slide_util.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/slide_course.h"

/* The cloud's snow, from its shadow to its lit side (the upper right). */
static const uint32_t k_ramp[6] = { 0x2a2f74u, 0x5a62b4u, 0x8890d8u, 0xb9bdf0u, 0xe8e6fcu, 0xffffffu };
#define INK 0x2a2f74u

#define MAX_BALLS 420
#define CLOUD_HEIGHT 236.0f             /* px of cloud above the run when the wall is at its full height */
#define CLOUD_GROW_FROM 0.55f           /* ...and the share of it the first rumble already has */
#define CLOUD_LEAN_FAR 2.6f             /* how far the head leads the foot, per px of height, when the rumble has just begun... */
#define CLOUD_LEAN_NEAR 1.1f            /* ...and once the wall has caught up with it */
#define CLOUD_DEPTH 360.0f              /* px behind the front that are built from lobes (further back, the screen is already inside the cloud) */
#define CLOUD_DEPTH_MAX 900.0f
#define LIGHT_X 0.50f                   /* the sun, low in the upper right (the project's rule) */
#define LIGHT_Y (-0.55f)
#define LIGHT_Z 0.67f

typedef struct Ball {
    float x, y;         /* the middle, screen px */
    float r;
    float z;            /* how near it stands to the eye (px) */
    int tone;           /* 0 bright and near ... 3 deep inside the cloud */
    bool wisp;          /* a thin wisp: dithered, never solid */
} Ball;

static Ball g_balls[MAX_BALLS];
static int g_count;
static float g_depth[SCREEN_H][MAX_SCREEN_W];
static short g_who[SCREEN_H][MAX_SCREEN_W];

static void add_ball(float x, float y, float r, float z, int tone, bool wisp)
{
    if (g_count < MAX_BALLS) {
        g_balls[g_count++] = (Ball){ x, y, r, z, tone, wisp };
    }
}

static float unit(int a, int b, uint32_t salt)
{
    return (float)(hash2(a, b, salt) & 0xffffu) / 65535.0f;
}

/* How tall the cloud stands `u` px behind its tip: nothing at the tip, a long rise, full height far back. */
static float envelope(float height, float u)
{
    return height * powf(1.0f - expf(-fmaxf(u, 0.0f) / 80.0f), 0.8f);
}

typedef struct Cloud {
    const SlideCourse *course;
    const SlideView *view;
    float front_x;      /* the foot's world x */
    float height;
    float lean;
    float depth;        /* U: how far behind the front the lobes reach */
    float time;
} Cloud;

/* Where a lobe `u` px behind the foot and `v` px above the run stands on the screen: it follows the slope, and the head leans forward over the foot. */
static void place(const Cloud *c, float u, float v, float *sx, float *sy)
{
    const float lean = c->lean * v * powf(clampf(1.0f - u / c->depth, 0.0f, 1.0f), 1.2f);
    const float wx = c->front_x - u + lean;
    *sx = (float)(to_pixel(wx) + c->view->ox);
    *sy = (float)(to_pixel(slide_ground_y(c->course, wx) - v) + c->view->oy);
}

static void build(const Cloud *c)
{
    g_count = 0;
    const float t = c->time;
    /* The body: four layers of big lobes that fill the cloud from the ground to its crest, bluer and darker the deeper they lie, so no sky shows through it. */
    for (float u = 2.0f; u < c->depth; u += 20.0f) {
        const int cell = (int)(u / 20.0f);
        const float env = envelope(c->height, u);
        for (int m = 0; m < 4; m++) {
            const float v = (0.10f + 0.24f * (float)m + 0.10f * unit(cell, m, 0xa7a1u)) * env;
            const float r = fminf(14.0f + 0.30f * env + 6.0f * unit(cell, m, 0xa7a2u), 46.0f);
            float sx, sy;
            place(c, u + 7.0f * sinf(t * 0.9f + (float)(cell * 3 + m)), v + 3.0f * sinf(t * 1.3f + (float)(cell + 5 * m)), &sx, &sy);
            add_ball(sx, sy, r, -30.0f - 18.0f * (float)m, 1 + m / 2, false);
        }
    }
    /* The crest: big lobes along the top that roll and boil, the near ones bright. */
    const int crest = 14 + (int)(c->depth / 55.0f);
    for (int k = 0; k < crest; k++) {
        const float s = ((float)k + 0.5f) / (float)crest;
        const float u = -8.0f + (c->depth + 8.0f) * powf(s, 1.5f);
        const float r = 9.0f + fminf(0.05f * u, 19.0f) + 4.0f * unit(k, 1, 0xc7e5u);
        const float roll = t * (1.2f + 0.3f * unit(k, 2, 0xc7e5u)) + (float)k * 1.9f;
        float sx, sy;
        place(c, u + 6.0f * sinf(roll), envelope(c->height, u) - 0.45f * r + 4.0f * sinf(roll * 1.37f), &sx, &sy);
        add_ball(sx, sy, r * (1.0f + 0.08f * sinf(roll * 1.6f)), 10.0f - 0.1f * u, u < 150.0f ? 0 : 1, false);
    }
    /* Thin wisps over the crest. */
    for (int k = 0; k < 7; k++) {
        const float u = 40.0f + c->depth * 0.8f * unit(k, 3, 0x91e5u);
        float sx, sy;
        place(c, u, envelope(c->height, u) + 6.0f + 10.0f * unit(k, 4, 0x91e5u) + 3.0f * sinf(t * 1.1f + (float)k), &sx, &sy);
        add_ball(sx, sy, 5.0f + 5.0f * unit(k, 5, 0x91e5u), -8.0f, 0, true);
    }
    /* The dense flow along the ground: small bright lobes churning at the foot. */
    for (int i = 0; i < 14; i++) {
        const float phase = t * 3.4f + (float)i * 2.3f;
        const float r = 7.0f + 5.0f * unit(i, 6, 0xf007u) + 0.02f * (float)i * 18.0f + 1.5f * sinf(phase);
        float sx, sy;
        place(c, -10.0f + (float)i * 18.0f + 3.0f * sinf(phase * 0.7f), 0.6f * r, &sx, &sy);
        add_ball(sx, sy, r, 60.0f, 0, false);
    }
    /* The air blast: puffs running ahead of the tip. */
    for (int i = 0; i < 6; i++) {
        const float phase = t * 4.5f + (float)i * 1.7f;
        float sx, sy;
        place(c, -16.0f - (float)i * 11.0f, 3.0f + 3.0f * (0.5f + 0.5f * sinf(phase)), &sx, &sy);
        add_ball(sx, sy, 5.0f - 0.4f * (float)i + 1.2f * sinf(phase), 70.0f, 0, true);
    }
}

/* Draws every lobe into the depth buffer: the nearest surface of any lobe wins, so the lobes overlap like real heaps. */
static void rasterise(int width)
{
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < width; x++) {
            g_who[y][x] = -1;
        }
    }
    for (int i = 0; i < g_count; i++) {
        const Ball *b = &g_balls[i];
        const int y0 = clampi((int)floorf(b->y - b->r), 0, SCREEN_H - 1);
        const int y1 = clampi((int)ceilf(b->y + b->r), 0, SCREEN_H - 1);
        const int x0 = clampi((int)floorf(b->x - b->r), 0, width - 1);
        const int x1 = clampi((int)ceilf(b->x + b->r), 0, width - 1);
        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                const float dx = (float)x + 0.5f - b->x;
                const float dy = (float)y + 0.5f - b->y;
                const float rest = b->r * b->r - dx * dx - dy * dy;
                if (rest <= 0.0f) {
                    continue;
                }
                const float z = b->z + sqrtf(rest);
                if (g_who[y][x] < 0 || z > g_depth[y][x]) {
                    g_depth[y][x] = z;
                    g_who[y][x] = (short)i;
                }
            }
        }
    }
}

/* The colour of one pixel of a lobe: a sphere lit from the upper right, a rim light on its lit edge, its rim sinking into shadow, the deeper ones bluer. */
static uint32_t shade(const Ball *b, int x, int y)
{
    const float dx = ((float)x + 0.5f - b->x) / b->r;
    const float dy = ((float)y + 0.5f - b->y) / b->r;
    const float rho2 = dx * dx + dy * dy;
    const float nz = sqrtf(maxf(1.0f - rho2, 0.0f));
    const float lam = clampf(dx * LIGHT_X + dy * LIGHT_Y + nz * LIGHT_Z, 0.0f, 1.0f);
    float v = 0.32f + 0.68f * lam;
    v += 0.30f * (unit(x / 3, y / 3, 0x5a0eu) - 0.5f) + 0.16f * (unit(x, y, 0x5a0fu) - 0.5f);         /* the grain of blown snow: clumps and flecks, so a lobe is never a smooth ball */
    v *= 1.0f - 0.15f * (float)b->tone;
    v += 0.10f * clampf((200.0f - (float)y) / 200.0f, 0.0f, 1.0f);                  /* the sky lights its top; near the run it is in its own shadow */
    if (rho2 > 0.64f) {
        v -= (sqrtf(rho2) - 0.8f) * 1.1f;                                   /* the rim turns away: the crease between two lobes */
        if (dx * 0.7f - dy * 0.7f > 0.62f) {
            v += 0.42f;                                                     /* ...except on the side the sun is on */
        }
    }
    const int level = clampi(dither_level(clampf(v, 0.0f, 1.0f) * 5.0f, x, y), 0, 5);
    return k_ramp[level];
}

/* Paints the depth buffer: a one pixel ink round the whole cloud, wisps dithered through, runs of one colour as one rectangle. */
static void paint(SDL_Renderer *renderer, int width)
{
    for (int y = 0; y < SCREEN_H; y++) {
        int run_from = 0;
        uint32_t run_rgb = 0;
        bool running = false;
        for (int x = 0; x <= width; x++) {
            bool solid = false;
            uint32_t rgb = 0;
            if (x < width && g_who[y][x] >= 0) {
                const Ball *b = &g_balls[g_who[y][x]];
                const float dx = ((float)x + 0.5f - b->x) / b->r;
                const float dy = ((float)y + 0.5f - b->y) / b->r;
                const float edge = 1.0f - (dx * dx + dy * dy);
                if (!b->wisp || edge * 24.0f > (float)bayer4(x, y)) {
                    solid = true;
                    const bool open = (x == 0 || g_who[y][x - 1] >= 0) && (x == width - 1 || g_who[y][x + 1] >= 0) && (y == 0 || g_who[y - 1][x] >= 0) &&
                                      (y == SCREEN_H - 1 || g_who[y + 1][x] >= 0);
                    rgb = open || b->wisp ? shade(b, x, y) : INK;                    /* (the screen's own edge is not the cloud's: off the screen counts as covered) */
                }
            }
            if (running && (!solid || rgb != run_rgb)) {
                slide_rect(renderer, run_rgb, run_from, y, x - run_from, 1);
                running = false;
            }
            if (solid && !running) {
                run_from = x;
                run_rgb = rgb;
                running = true;
            }
        }
    }
}

/* Blocks of ice and packed snow tumbling in the flow at the foot. */
static void debris(SDL_Renderer *renderer, const Cloud *c)
{
    for (int i = 0; i < 9; i++) {
        const float u = 6.0f + 24.0f * (float)i + 10.0f * sinf(c->time * 2.0f + (float)i * 1.9f);
        const float size = 3.0f + 3.0f * unit(i, 8, 0xdeb5u);
        float sx, sy;
        place(c, u, size + 3.0f + 5.0f * (0.5f + 0.5f * sinf(c->time * 5.0f + (float)i * 2.7f)), &sx, &sy);
        const int s = (int)size;
        slide_rect(renderer, INK, (int)sx - s - 1, (int)sy - s - 1, 2 * s + 2, 2 * s + 2);
        slide_rect(renderer, i % 3 == 0 ? 0xffffffu : 0x9fd2f5u, (int)sx - s, (int)sy - s, 2 * s, 2 * s);
        slide_rect(renderer, 0xffffffu, (int)sx - s + 1, (int)sy - s, s, 1);
    }
}

void draw_slide_avalanche(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time)
{
    const Slide *slide = &game->slide;
    if (!slide->avalanche_on) {
        return;
    }
    const float grow = slide->avalanche_dust * slide->avalanche_dust * (3.0f - 2.0f * slide->avalanche_dust);
    const int front_px = to_pixel(slide->avalanche_front) + view->ox;
    Cloud cloud = { .course = slide->course, .view = view, .front_x = slide->avalanche_front, .time = time };
    cloud.height = CLOUD_HEIGHT * (CLOUD_GROW_FROM + (1.0f - CLOUD_GROW_FROM) * grow);
    cloud.lean = CLOUD_LEAN_FAR + (CLOUD_LEAN_NEAR - CLOUD_LEAN_FAR) * grow;
    cloud.depth = clampf((float)front_px + 80.0f, CLOUD_DEPTH, CLOUD_DEPTH_MAX);
    const int width = view->w < MAX_SCREEN_W ? view->w : MAX_SCREEN_W;
    /* The head is as far ahead of the foot as the cloud's tallest lobe leans: nothing of it is on the screen until that reaches the left edge. */
    if (front_px + (int)(cloud.lean * cloud.height) + 40 < 0) {
        return;
    }
    build(&cloud);
    rasterise(width);
    paint(renderer, width);
    debris(renderer, &cloud);
}

void draw_slide_haze(SDL_Renderer *renderer, const Game *game, const SlideView *view)
{
    const float dust = game->slide.avalanche_dust;
    if (dust <= 0.0f) {
        return;
    }
    /* Blown snow: short streaks that run down the slope's way across the whole screen, more of them the longer the rumble has lasted; and a faint veil over everything. */
    const int count = 8 + (int)(56.0f * dust);
    const float t = game->slide.time;
    for (int i = 0; i < count; i++) {
        const uint32_t h = hash2(i, 5, 0x4a5eu);
        const float speed = 260.0f + (float)((h >> 8) % 220u);
        const int length = 5 + (int)((h >> 4) % 11u);
        const int x0 = (int)fmodf((float)(h % (uint32_t)(view->w + 80)) + t * speed, (float)(view->w + 80)) - 40;
        const int y0 = (int)((h >> 16) % (uint32_t)SCREEN_H) + (int)(0.35f * (float)(x0 % 7));
        for (int k = 0; k < length; k++) {
            slide_rect_alpha(renderer, 0xf4f6ff, 60 + 14 * (k < length / 2 ? k : length - k), x0 + k, y0 + (int)(0.35f * (float)k), 1, 1);
        }
    }
    slide_rect_alpha(renderer, 0xdfe6ff, (int)(26.0f * dust), 0, 0, view->w, SCREEN_H);
}
