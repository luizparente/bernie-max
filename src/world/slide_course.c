/*
 * slide_course.[ch] - The mountain Glacier Slide is ridden down (see slide_course.h).
 */
#include "world/slide_course.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/sledge.h"

#define PI_F 3.14159265f
#define DEG (PI_F / 180.0f)
#define PX SLIDE_PX_PER_M
#define STREAM_RAMPS     0x51de0001u
#define STREAM_ZONES     0x51de0002u
#define STREAM_OBSTACLES 0x51de0003u
#define STREAM_COINS     0x51de0004u
#define STREAM_PROPS     0x51de0005u
#define MAX_PENDING_ARCS 64

/* ---- The slope the brief gives, and what is drawn of it --------------------------------------------- */

static float smooth(float t)
{
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static const struct {
    float fraction;
    float degrees;
} k_keys[] = {
    { 0.000f, 35.0f }, { SLIDE_PINE_FROM, 40.0f },                               /* Summit Drop 35 to 40 */
    { SLIDE_ICEFALL_FROM, 40.0f }, { 0.280f, 45.0f }, { SLIDE_ALLEY_FROM, 50.0f },     /* Pine Ridge 40; Icefall 45 to 50 */
    { 0.470f, 40.0f }, { SLIDE_BOULDERS_FROM, 45.0f },                           /* Snowman Alley 40 to 45 */
    { 0.660f, 50.0f }, { SLIDE_AVALANCHE_FROM, 55.0f },                          /* Boulder Field 50 to 55 */
    { 0.830f, 45.0f }, { SLIDE_CHUTE_FROM, 55.0f }, { 1.000f, 55.0f }            /* Avalanche Run 45 to 55; the chute stays steep */
};
#define KEY_COUNT ((int)(sizeof k_keys / sizeof k_keys[0]))

float slide_base_theta(float fraction)
{
    fraction = clampf(fraction, 0.0f, 1.0f);
    int i = 1;
    while (i < KEY_COUNT - 1 && fraction > k_keys[i].fraction) {
        i++;
    }
    const float t = (fraction - k_keys[i - 1].fraction) / (k_keys[i].fraction - k_keys[i - 1].fraction);
    return (k_keys[i - 1].degrees + (k_keys[i].degrees - k_keys[i - 1].degrees) * smooth(t)) * DEG;
}

float slide_display_angle(float theta)
{
    return atan2f(SLIDE_DISPLAY_SLOPE * sinf(theta), cosf(theta));
}

/* ---- Looking the height field up -------------------------------------------------------------------- */

static float sample_at(const float *table, const SlideCourse *course, float x)
{
    const float at = clampf(x / (float)SLIDE_STEP_PX, 0.0f, (float)(course->samples - 1));
    const int i = (int)at;
    const int j = i + 1 < course->samples ? i + 1 : i;
    const float t = at - (float)i;
    return table[i] + (table[j] - table[i]) * t;
}

float slide_ground_y(const SlideCourse *course, float x)
{
    return sample_at(course->y, course, x);
}

float slide_ground_angle(const SlideCourse *course, float x)
{
    const float reach = 2.0f * (float)SLIDE_STEP_PX;
    return atan2f(slide_ground_y(course, x + reach) - slide_ground_y(course, x - reach), 2.0f * reach);
}

float slide_ground_theta(const SlideCourse *course, float x)
{
    return sample_at(course->theta, course, x);
}

SlideSurface slide_ground_surface(const SlideCourse *course, float x)
{
    const int i = clampi((int)(x / (float)SLIDE_STEP_PX + 0.5f), 0, course->samples - 1);
    return (SlideSurface)course->surface[i];
}

SlideSection slide_section_at(const SlideCourse *course, float x)
{
    int section = 0;
    while (section + 1 < SLIDE_SECTION_COUNT && x >= course->section_x[section + 1]) {
        section++;
    }
    return (SlideSection)section;
}

const SlideRamp *slide_ramp_at(const SlideCourse *course, float x)
{
    for (int i = 0; i < course->ramp_count; i++) {
        if (x >= course->ramps[i].bench_x && x < course->ramps[i].lip_x) {
            return &course->ramps[i];
        }
    }
    return NULL;
}

const SlideRamp *slide_ramp_ahead(const SlideCourse *course, float x)
{
    for (int i = 0; i < course->ramp_count; i++) {
        if (course->ramps[i].lip_x > x) {
            return &course->ramps[i];
        }
    }
    return NULL;
}

int slide_first_obstacle_from(const SlideCourse *course, float x)
{
    int lo = 0;
    int hi = course->obstacle_count;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (course->obstacles[mid].x < x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

float slide_progress(const SlideCourse *course, float x)
{
    return clampf((x - course->start_x) / (course->finish_x - course->start_x), 0.0f, 1.0f);
}

void slide_course_free(SlideCourse *course)
{
    free(course);
}

/* ---- The plan: what lies at which arc of the run ----------------------------------------------------- */

typedef struct ArcZone {
    uint8_t surface;
    float s0;               /* metres of arc */
    float s1;
} ArcZone;

typedef struct RampPlan {
    uint8_t kind;
    bool finale;
    float start_m;          /* the bench begins here */
} RampPlan;

typedef struct Plan {
    RampPlan ramps[SLIDE_MAX_RAMPS];
    int ramp_count;
    ArcZone zones[SLIDE_MAX_ZONES];
    int zone_count;
} Plan;

typedef struct Site {
    float fraction;
    uint8_t kinds[2];       /* what it may be (the same twice: only one) */
} Site;

/* The six authored sites: Pine Ridge's first ramp, the Icefall's two, the Alley's end, the Boulder Field's big one and the finale's. */
static const Site k_sites[SLIDE_RAMP_SITES] = {
    { 0.205f, { RAMP_SMALL, RAMP_SMALL } },
    { 0.330f, { RAMP_SMALL, RAMP_MEDIUM } },
    { 0.425f, { RAMP_MEDIUM, RAMP_HIGH } },
    { 0.590f, { RAMP_MEDIUM, RAMP_HIGH } },
    { 0.735f, { RAMP_BIG, RAMP_HIGH } },
    { 0.862f, { RAMP_BIG, RAMP_BIG } }
};

static const float k_alpha_deg[RAMP_KIND_COUNT] = { [RAMP_SMALL] = 25.0f, [RAMP_MEDIUM] = 30.0f, [RAMP_HIGH] = 40.0f, [RAMP_BIG] = 35.0f };

static int plan_cmp(const void *a, const void *b)
{
    const float fa = ((const RampPlan *)a)->start_m;
    const float fb = ((const RampPlan *)b)->start_m;
    return fa < fb ? -1 : (fa > fb ? 1 : 0);
}

/* Picks the ramps: the finale always, and 2 to 4 of the other five with SLIDE_RAMP_MIN_APART_M between any two. */
static void plan_ramps(Plan *plan, uint32_t seed)
{
    Rng rng;
    rng_seed(&rng, seed ^ STREAM_RAMPS);
    int order[SLIDE_RAMP_SITES - 1] = { 0, 1, 2, 3, 4 };
    for (int i = SLIDE_RAMP_SITES - 2; i > 0; i--) {                    /* shuffled */
        const int j = rng_range(&rng, 0, i);
        const int tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }
    const int wanted = rng_range(&rng, SLIDE_RAMP_MIN_PICKS, SLIDE_RAMP_MAX_PICKS) - 1;     /* besides the finale */
    float taken[SLIDE_RAMP_SITES];
    int count = 0;
    const Site *finale = &k_sites[SLIDE_RAMP_SITES - 1];
    plan->ramps[plan->ramp_count++] = (RampPlan){ finale->kinds[0], true, (finale->fraction * SLIDE_COURSE_M) + rng_float(&rng, -8.0f, 8.0f) };
    taken[count++] = plan->ramps[0].start_m;
    for (int i = 0; i < SLIDE_RAMP_SITES - 1 && count - 1 < wanted; i++) {
        const Site *site = &k_sites[order[i]];
        const float at = site->fraction * SLIDE_COURSE_M + rng_float(&rng, -12.0f, 12.0f);
        bool apart = true;
        for (int k = 0; k < count; k++) {
            apart = apart && fabsf(taken[k] - at) >= SLIDE_RAMP_MIN_APART_M;
        }
        if (!apart) {
            continue;
        }
        taken[count++] = at;
        plan->ramps[plan->ramp_count++] = (RampPlan){ site->kinds[rng_range(&rng, 0, 1)], false, at };
    }
    qsort(plan->ramps, (size_t)plan->ramp_count, sizeof plan->ramps[0], plan_cmp);
}

/* True when no ramp window or zone overlaps [s0 - margin, s1 + margin] metres. */
static bool arc_free(const Plan *plan, float s0, float s1, float margin)
{
    for (int i = 0; i < plan->ramp_count; i++) {
        const float a = plan->ramps[i].start_m - SLIDE_RAMP_BANNER_LEAD_M;
        const float b = plan->ramps[i].start_m + SLIDE_RAMP_WINDOW_M;
        if (s1 + margin > a && s0 - margin < b) {
            return false;
        }
    }
    for (int i = 0; i < plan->zone_count; i++) {
        if (s1 + margin > plan->zones[i].s0 && s0 - margin < plan->zones[i].s1) {
            return false;
        }
    }
    return s0 >= SLIDE_START_CLEAR_M && s1 <= SLIDE_COURSE_M - SLIDE_END_CLEAR_M;
}

static void try_zone(Plan *plan, Rng *rng, uint8_t surface, float from, float to, float min_len, float max_len)
{
    for (int attempt = 0; attempt < 12 && plan->zone_count < SLIDE_MAX_ZONES - 1; attempt++) {
        const float len = rng_float(rng, min_len, max_len);
        const float s0 = rng_float(rng, from * SLIDE_COURSE_M, to * SLIDE_COURSE_M - len);
        if (arc_free(plan, s0, s0 + len, 18.0f)) {
            plan->zones[plan->zone_count++] = (ArcZone){ surface, s0, s0 + len };
            return;
        }
    }
}

static void plan_zones(Plan *plan, uint32_t seed)
{
    Rng rng;
    rng_seed(&rng, seed ^ STREAM_ZONES);
    for (int i = rng_range(&rng, 4, 6); i > 0; i--) {
        try_zone(plan, &rng, SURFACE_ICE, SLIDE_ICEFALL_FROM, SLIDE_ALLEY_FROM, 28.0f, 70.0f);     /* the Icefall's blue ice */
    }
    try_zone(plan, &rng, SURFACE_ICE, SLIDE_BOULDERS_FROM, SLIDE_AVALANCHE_FROM, 24.0f, 50.0f);
    for (int i = rng_range(&rng, 2, 3); i > 0; i--) {
        try_zone(plan, &rng, SURFACE_POWDER, SLIDE_PINE_FROM, SLIDE_ICEFALL_FROM, 30.0f, 60.0f);
    }
    try_zone(plan, &rng, SURFACE_POWDER, SLIDE_ALLEY_FROM, SLIDE_BOULDERS_FROM, 30.0f, 56.0f);
    try_zone(plan, &rng, SURFACE_PIPE, 0.02f, SLIDE_ICEFALL_FROM, 70.0f, 110.0f);                  /* wooden half-pipes: one early... */
    try_zone(plan, &rng, SURFACE_PIPE, SLIDE_ALLEY_FROM, SLIDE_BOULDERS_FROM, 70.0f, 100.0f);      /* ...one in the Alley... */
    try_zone(plan, &rng, SURFACE_PIPE, SLIDE_BOULDERS_FROM, SLIDE_AVALANCHE_FROM, 60.0f, 90.0f);   /* ...and one on the boulders' side */
}

/* The surface of the arc at `s` metres: the plan's zones, the chute at the end, else snow. */
static SlideSurface plan_surface(const Plan *plan, float s)
{
    if (s >= SLIDE_CHUTE_FROM * SLIDE_COURSE_M) {
        return SURFACE_CHUTE;
    }
    for (int i = 0; i < plan->zone_count; i++) {
        if (s >= plan->zones[i].s0 && s < plan->zones[i].s1) {
            return (SlideSurface)plan->zones[i].surface;
        }
    }
    return SURFACE_SNOW;
}

/* ---- The builder: the ground, a step at a time -------------------------------------------------------- */

typedef struct Build {
    SlideCourse *course;
    float x, y;             /* where the ground is now */
    float arc_px;           /* how far along it is */
    float prev_x, prev_y, prev_theta;
    uint8_t prev_surface;
    int next_sample;
    int next_meter;
} Build;

/* Puts the sample grid's points between the last point and this one by interpolation. */
static void emit(Build *b, float theta, SlideSurface surface)
{
    SlideCourse *c = b->course;
    while (b->next_sample < SLIDE_MAX_SAMPLES && (float)(b->next_sample * SLIDE_STEP_PX) <= b->x) {
        const float gx = (float)(b->next_sample * SLIDE_STEP_PX);
        const float t = b->x > b->prev_x ? (gx - b->prev_x) / (b->x - b->prev_x) : 1.0f;
        c->y[b->next_sample] = b->prev_y + (b->y - b->prev_y) * t;
        c->theta[b->next_sample] = b->prev_theta + (theta - b->prev_theta) * t;
        c->surface[b->next_sample] = t < 0.5f ? b->prev_surface : (uint8_t)surface;
        b->next_sample++;
    }
    const int meters = (int)(sizeof c->arc_x / sizeof c->arc_x[0]);
    while (b->next_meter < meters && (float)b->next_meter * PX <= b->arc_px) {
        c->arc_x[b->next_meter++] = b->x;
    }
    b->prev_x = b->x;
    b->prev_y = b->y;
    b->prev_theta = theta;
    b->prev_surface = (uint8_t)surface;
}

/* One step of `ds` px along the ground at the shown angle `angle`. */
static void step_arc(Build *b, float angle, float theta, SlideSurface surface, float ds)
{
    b->x += cosf(angle) * ds;
    b->y += sinf(angle) * ds;
    b->arc_px += ds;
    emit(b, theta, surface);
}

/* The x at `s` metres of arc, interpolated along the table. */
static float x_at_arc(const SlideCourse *c, float s)
{
    const int last = (int)(SLIDE_COURSE_M + SLIDE_RUNOUT_M);
    s = clampf(s, 0.0f, (float)last);
    const int i = (int)s;
    const float t = s - (float)i;
    return c->arc_x[i] + (c->arc_x[i + 1] - c->arc_x[i]) * t;
}

/* A ramp module spliced into the slope at the current point: bench, kicker, the flight's ground over the crevasse, the catch slope. */
static void build_ramp(Build *b, const RampPlan *plan, SlideRamp *ramp)
{
    const float frac = b->arc_px / PX / SLIDE_COURSE_M;
    const float theta0 = slide_base_theta(frac);
    const float angle0 = slide_display_angle(theta0);
    const float alpha = k_alpha_deg[plan->kind] * DEG;
    const float bench_end = SLIDE_RAMP_BENCH_ANGLE * DEG;
    const float bench = SLIDE_RAMP_BENCH_M * PX;
    const float kicker = SLIDE_RAMP_KICKER_M * PX;

    memset(ramp, 0, sizeof *ramp);
    ramp->kind = plan->kind;
    ramp->finale = plan->finale;
    ramp->alpha = alpha;
    ramp->v_design = sledge_terminal_speed(theta0, SURFACE_SNOW);
    ramp->bench_x = b->x;
    for (float done = 0.0f; done < bench; done += 1.0f) {
        const float a = angle0 + (bench_end - angle0) * smooth(done / bench);
        step_arc(b, a, a, SURFACE_RAMP, 1.0f);
    }
    for (float done = 0.0f; done < kicker; done += 1.0f) {
        const float a = bench_end + (-alpha - bench_end) * smooth(done / kicker);
        step_arc(b, a, a, SURFACE_RAMP, 1.0f);
    }
    ramp->lip_x = b->x;
    ramp->lip_y = b->y;

    /* The flight, by design: the parabola of the kicker's speed, and the ground that is it lowered by a hump that is nothing at either end, and
     * that comes back up to the path at the landing with a slope of SLIDE_RAMP_CATCH_SLOPE (a path a few pixels off the design, as a hop at the
     * lip makes one, then still meets the ground within a few degrees of its angle: a landing exactly tangent is a knife's edge). */
    const float g = slide_gravity() * PX;
    const float vx = ramp->v_design * PX * cosf(alpha);
    const float vy = ramp->v_design * PX * sinf(alpha);
    const float same = 2.0f * vy / g;
    const float apex = vy * vy / (2.0f * g);
    ramp->land_x = ramp->lip_x + vx * same * SLIDE_RAMP_LAND_LOWER;
    ramp->apex_m = apex / PX;
    ramp->range_m = vx * same / PX;
    ramp->air_s = same;
    ramp->crevasse_px = clampf(SLIDE_CREVASSE_MIN_PX + SLIDE_CREVASSE_PER_APEX * apex, SLIDE_CREVASSE_MIN_PX, SLIDE_CREVASSE_MAX_PX);
    const float span = ramp->land_x - ramp->lip_x;
    for (float x = ramp->lip_x + 1.0f; x < ramp->land_x; x += 1.0f) {
        const float u = (x - ramp->lip_x) / vx;
        const float t = (x - ramp->lip_x) / span;
        const float path = ramp->lip_y - vy * u + 0.5f * g * u * u;
        const float sin_t = sinf(PI_F * t);
        const float tail = SLIDE_RAMP_CATCH_SLOPE;
        const float slope = (-vy + g * u) / vx + ramp->crevasse_px * PI_F / span * sinf(2.0f * PI_F * t) + tail * (2.0f * t - 3.0f * t * t);
        const float angle = atanf(slope);
        const float ny = path + ramp->crevasse_px * sin_t * sin_t + tail * span * t * t * (1.0f - t);
        b->arc_px += hypotf(x - b->x, ny - b->y);
        b->x = x;
        b->y = ny;
        emit(b, angle, SURFACE_CREVASSE);
    }
    /* The landing: the path touches the ground here exactly tangentially (the hump is nothing and flat there), and the catch slope eases off it. */
    const float u_land = span / vx;
    const float land_y = ramp->lip_y - vy * u_land + 0.5f * g * u_land * u_land;
    const float land_angle = atanf((-vy + g * u_land) / vx);
    b->arc_px += hypotf(ramp->land_x - b->x, land_y - b->y);
    b->x = ramp->land_x;
    b->y = land_y;
    emit(b, land_angle, SURFACE_SNOW);
    const float ease = SLIDE_RAMP_EASE_M * PX;
    const float after = slide_base_theta((b->arc_px + ease) / PX / SLIDE_COURSE_M);
    const float target = slide_display_angle(after);
    for (float done = 0.0f; done < ease; done += 1.0f) {
        const float a = land_angle + (target - land_angle) * smooth(done / ease);
        step_arc(b, a, a, SURFACE_SNOW, 1.0f);
    }
    ramp->end_x = b->x;
}

static void build_ground(Build *b, const Plan *plan)
{
    SlideCourse *c = b->course;
    const float total = (SLIDE_COURSE_M + SLIDE_RUNOUT_M) * PX;
    int next_ramp = 0;
    b->prev_theta = slide_base_theta(0.0f);
    b->prev_surface = SURFACE_SNOW;
    emit(b, b->prev_theta, SURFACE_SNOW);
    while (b->arc_px < total && b->next_sample < SLIDE_MAX_SAMPLES - 1) {
        const float s = b->arc_px / PX;
        if (next_ramp < plan->ramp_count && s >= plan->ramps[next_ramp].start_m) {
            build_ramp(b, &plan->ramps[next_ramp], &c->ramps[next_ramp]);
            next_ramp++;
            c->ramp_count = next_ramp;
            continue;
        }
        const float theta = slide_base_theta(s / SLIDE_COURSE_M);
        step_arc(b, slide_display_angle(theta), theta, plan_surface(plan, s), 1.0f);
    }
    c->samples = b->next_sample;
}

/* ---- What stands on it ---------------------------------------------------------------------------------- */

static bool obstacle_blocked(const Plan *plan, float s)
{
    for (int i = 0; i < plan->ramp_count; i++) {
        if (s > plan->ramps[i].start_m - SLIDE_RAMP_BANNER_LEAD_M && s < plan->ramps[i].start_m + SLIDE_RAMP_WINDOW_M) {
            return true;
        }
    }
    for (int i = 0; i < plan->zone_count; i++) {
        if (plan->zones[i].surface == SURFACE_PIPE && s > plan->zones[i].s0 - 6.0f && s < plan->zones[i].s1 + 6.0f) {
            return true;      /* a half-pipe carries him: nothing stands in it */
        }
    }
    return s < SLIDE_START_CLEAR_M || s > SLIDE_COURSE_M - SLIDE_END_CLEAR_M || s >= SLIDE_CHUTE_FROM * SLIDE_COURSE_M;
}

typedef struct SectionRule {
    int weight[OBSTACLE_KIND_COUNT];    /* stone, rock, ice block, snowman */
    float gap_lo;                       /* metres added to the minimum gap... */
    float gap_hi;                       /* ...at random from here to here */
} SectionRule;

static const SectionRule k_rules[SLIDE_SECTION_COUNT] = {
    [SLIDE_SUMMIT] = { { 72, 8, 0, 20 }, 20.0f, 42.0f },
    [SLIDE_PINE_RIDGE] = { { 52, 36, 0, 12 }, 8.0f, 26.0f },
    [SLIDE_ICEFALL] = { { 24, 14, 56, 6 }, 6.0f, 20.0f },
    [SLIDE_ALLEY] = { { 20, 5, 5, 70 }, 2.0f, 9.0f },
    [SLIDE_BOULDERS] = { { 14, 58, 22, 6 }, 6.0f, 20.0f },
    [SLIDE_AVALANCHE_RUN] = { { 30, 24, 22, 24 }, 12.0f, 26.0f }
};

static SlideSection section_of_arc(float s)
{
    const float f = s / SLIDE_COURSE_M;
    if (f < SLIDE_PINE_FROM) {
        return SLIDE_SUMMIT;
    }
    if (f < SLIDE_ICEFALL_FROM) {
        return SLIDE_PINE_RIDGE;
    }
    if (f < SLIDE_ALLEY_FROM) {
        return SLIDE_ICEFALL;
    }
    if (f < SLIDE_BOULDERS_FROM) {
        return SLIDE_ALLEY;
    }
    return f < SLIDE_AVALANCHE_FROM ? SLIDE_BOULDERS : SLIDE_AVALANCHE_RUN;
}

static void add_obstacle(SlideCourse *c, uint8_t kind, uint8_t variant, uint8_t hat, float s_m, float w_px, float h_px)
{
    c->obstacles[c->obstacle_count++] = (SlideObstacle){ kind, variant, hat, OBSTACLE_STANDING, x_at_arc(c, s_m), w_px, h_px, 0.0f };
}

/* How far a hop carries him (m), and the space after a group that keeps the next one clear of it. */
static float hop_reach(float theta, float speed)
{
    return sledge_hop_air_time(theta) * speed;
}

static void place_group(SlideCourse *c, Rng *rng, SlideObstacleKind kind, float s, float theta, float *end)
{
    const float clearance = sledge_hop_clearance(theta);
    switch (kind) {
    case OBSTACLE_STONE: {
        const int count = rng_range(rng, 1, 5);
        float at = s;
        for (int i = 0; i < count; i++) {
            const int variant = rng_range(rng, 0, 2);
            const float h_m = SLIDE_STONE_H_M * (0.85f + 0.15f * (float)variant);
            add_obstacle(c, OBSTACLE_STONE, (uint8_t)variant, 0, at, 9.0f + 3.0f * (float)variant, h_m * PX);
            at += rng_float(rng, 0.9f, 1.8f);
        }
        *end = at;
        break;
    }
    case OBSTACLE_ROCK: {
        const int count = rng_range(rng, 1, 2);
        const float top = clampf(clearance / SLIDE_HOP_MARGIN, SLIDE_ROCK_MIN_H_M, SLIDE_ROCK_MAX_H_M);
        float at = s;
        for (int i = 0; i < count; i++) {
            const int variant = rng_range(rng, 0, 2);
            const float h_m = rng_float(rng, SLIDE_ROCK_MIN_H_M, maxf(top, SLIDE_ROCK_MIN_H_M + 0.01f));
            add_obstacle(c, OBSTACLE_ROCK, (uint8_t)variant, 0, at, (20.0f + 6.0f * (float)variant) * (h_m / 0.9f), h_m * PX);
            at += rng_float(rng, 1.6f, 2.6f);
        }
        *end = at;
        break;
    }
    case OBSTACLE_ICE: {
        const int count = rng_range(rng, 1, 3);
        float at = s;
        for (int i = 0; i < count; i++) {
            add_obstacle(c, OBSTACLE_ICE, (uint8_t)rng_range(rng, 0, 2), 0, at, SLIDE_ICE_H_M * PX * 1.05f, SLIDE_ICE_H_M * PX);
            at += SLIDE_ICE_H_M * 1.05f;
        }
        *end = at;
        break;
    }
    default: {
        const int count = rng_range(rng, 1, section_of_arc(s) == SLIDE_ALLEY ? 4 : 2);
        float at = s;
        for (int i = 0; i < count; i++) {
            const int hat = rng_percent(rng, 30) ? 1 : (rng_percent(rng, 35) ? 2 : 0);
            add_obstacle(c, OBSTACLE_SNOWMAN, (uint8_t)rng_range(rng, 0, 2), (uint8_t)hat, at, SLIDE_SNOWMAN_W_M * PX, SLIDE_SNOWMAN_H_M * PX);
            at += rng_float(rng, 5.0f, 7.5f);
        }
        *end = at;
        break;
    }
    }
}

static void place_obstacles(SlideCourse *c, const Plan *plan, uint32_t seed, int density_percent)
{
    Rng rng;
    rng_seed(&rng, seed ^ STREAM_OBSTACLES);
    float s = SLIDE_START_CLEAR_M + rng_float(&rng, 0.0f, 12.0f);
    SlideObstacleKind previous = OBSTACLE_STONE;
    while (s < SLIDE_COURSE_M - SLIDE_END_CLEAR_M && c->obstacle_count < SLIDE_MAX_OBSTACLES - 8) {
        const SlideSection section = section_of_arc(s);
        if (obstacle_blocked(plan, s)) {
            s += 4.0f;
            continue;
        }
        const SectionRule *rule = &k_rules[section];
        int weight[OBSTACLE_KIND_COUNT];
        int total = 0;
        for (int k = 0; k < OBSTACLE_KIND_COUNT; k++) {
            weight[k] = rule->weight[k];
            if (k == OBSTACLE_SNOWMAN && section == SLIDE_SUMMIT && s < SLIDE_PINE_FROM * SLIDE_COURSE_M * 0.55f) {
                weight[k] = 0;      /* the first snowmen come toward the end of the Summit Drop */
            }
            total += weight[k];
        }
        int pick = rng_range(&rng, 0, total - 1);
        SlideObstacleKind kind = OBSTACLE_STONE;
        for (int k = 0; k < OBSTACLE_KIND_COUNT; k++) {
            if (pick < weight[k]) {
                kind = (SlideObstacleKind)k;
                break;
            }
            pick -= weight[k];
        }
        const float theta = slide_base_theta(s / SLIDE_COURSE_M);
        const float speed = sledge_terminal_speed(theta, SURFACE_SNOW);
        float end = s;
        const int before = c->obstacle_count;
        place_group(c, &rng, kind, s, theta, &end);
        for (float at = s + 2.0f; at < end + 2.0f; at += 2.0f) {
            if (obstacle_blocked(plan, at)) {        /* a group that runs on into a half-pipe or a ramp's window is cut where it would enter */
                const float limit = x_at_arc(c, at);
                while (c->obstacle_count > before && c->obstacles[c->obstacle_count - 1].x + c->obstacles[c->obstacle_count - 1].w / 2.0f > limit) {
                    c->obstacle_count--;
                }
                break;
            }
        }
        /* After a group, room to come down from a hop (or, after a snowman, to throw at the next one), and the section's own spread. */
        const float room = kind == OBSTACLE_SNOWMAN && previous == OBSTACLE_SNOWMAN ? 8.0f : (kind == OBSTACLE_SNOWMAN ? 12.0f : hop_reach(theta, speed) * 0.78f + 4.0f);
        const float extra = rng_float(&rng, rule->gap_lo, rule->gap_hi) * 0.8f * 100.0f / (float)density_percent;
        s = end + room + extra;
        previous = kind;
    }
}

static void add_coin(SlideCourse *c, SlideCoinKind kind, float x, float y)
{
    if (c->coin_count < SLIDE_MAX_COINS) {
        c->coins[c->coin_count++] = (SlideCoin){ (uint8_t)kind, false, x, y };
    }
}

static void place_coins(SlideCourse *c, uint32_t seed)
{
    Rng rng;
    rng_seed(&rng, seed ^ STREAM_COINS);
    const float g = slide_gravity() * PX;
    /* A trail along every ramp's flight, which marks the line, and a gift box at the top of the high ones. */
    for (int r = 0; r < c->ramp_count; r++) {
        const SlideRamp *ramp = &c->ramps[r];
        const float vx = ramp->v_design * PX * cosf(ramp->alpha);
        const float vy = ramp->v_design * PX * sinf(ramp->alpha);
        const float step = SLIDE_COIN_TRAIL_GAP_M * PX;
        const bool gifted = ramp->kind == RAMP_HIGH || ramp->kind == RAMP_BIG;
        for (float x = ramp->lip_x + step; x < ramp->land_x - step; x += step) {
            const float u = (x - ramp->lip_x) / vx;
            const float y = ramp->lip_y - vy * u + 0.5f * g * u * u - 8.0f;
            const bool top = fabsf(u - vy / g) < 0.5f * step / vx;
            add_coin(c, gifted && top ? COIN_GIFT : COIN_SNOWFLAKE, x, y);
        }
    }
    /* Over every rock group: an arch that shows the hop; behind some of them: a little cluster, his if he lands well. */
    int i = 0;
    while (i < c->obstacle_count) {
        if (c->obstacles[i].kind != OBSTACLE_ROCK) {
            i++;
            continue;
        }
        int j = i;
        while (j + 1 < c->obstacle_count && c->obstacles[j + 1].kind == OBSTACLE_ROCK && c->obstacles[j + 1].x - c->obstacles[j].x < 6.0f * PX) {
            j++;
        }
        const float mid = 0.5f * (c->obstacles[i].x + c->obstacles[j].x);
        for (int k = 0; k < 4; k++) {
            const float x = mid + ((float)k - 1.5f) * 2.0f * PX;
            const float lift = 0.5f + 1.0f * sinf(PI_F * ((float)k + 0.5f) / 4.0f);
            add_coin(c, COIN_SNOWFLAKE, x, slide_ground_y(c, x) - PX * (1.0f + lift) - 6.0f);
        }
        if (rng_percent(&rng, 60)) {
            const float behind = c->obstacles[j].x + 3.6f * PX;
            for (int k = rng_range(&rng, 3, 5); k > 0; k--) {
                const float x = behind + (float)(k % 3) * 0.9f * PX;
                add_coin(c, COIN_SNOWFLAKE, x, slide_ground_y(c, x) - 9.0f - (float)(k / 3) * 9.0f);
            }
        }
        i = j + 1;
    }
}

static int prop_cmp(const void *a, const void *b)
{
    const float fa = ((const SlideProp *)a)->x;
    const float fb = ((const SlideProp *)b)->x;
    return fa < fb ? -1 : (fa > fb ? 1 : 0);
}

static void add_prop(SlideCourse *c, SlidePropKind kind, uint8_t look, uint8_t size, float x, float lift)
{
    if (c->prop_count < SLIDE_MAX_PROPS) {
        c->props[c->prop_count++] = (SlideProp){ (uint8_t)kind, look, size, x, lift };
    }
}

static void place_props(SlideCourse *c, uint32_t seed)
{
    Rng rng;
    rng_seed(&rng, seed ^ STREAM_PROPS);
    const float end_m = SLIDE_COURSE_M + SLIDE_RUNOUT_M - 4.0f;
    for (float s = 4.0f; s < end_m; s += rng_float(&rng, SLIDE_PINE_GAP_MIN_M, SLIDE_PINE_GAP_MAX_M)) {
        const float lift = rng_float(&rng, SLIDE_PINE_FACE_MIN, SLIDE_PINE_FACE_MAX);
        add_prop(c, PROP_PINE, (uint8_t)rng_range(&rng, 0, TREE_LOOKS - 1), (uint8_t)rng_range(&rng, 0, 2), x_at_arc(c, s), lift);
    }
    for (int i = 0; i < c->ramp_count; i++) {
        add_prop(c, PROP_SIGNPOST, 0, 0, c->ramps[i].banner_x - 14.0f * PX, 0.0f);
    }
    qsort(c->props, (size_t)c->prop_count, sizeof c->props[0], prop_cmp);
}

SlideCourse *slide_course_build(uint32_t seed, int density_percent)
{
    SlideCourse *c = calloc(1, sizeof *c);
    if (c == NULL) {
        return NULL;
    }
    c->seed = seed;
    c->density_percent = clampi(density_percent, 40, 220);

    Plan plan;
    memset(&plan, 0, sizeof plan);
    plan_ramps(&plan, seed);
    plan_zones(&plan, seed);

    Build b = { .course = c };
    build_ground(&b, &plan);

    /* Where things are, by distance. */
    c->start_x = SLIDE_START_PX;
    c->finish_x = x_at_arc(c, SLIDE_COURSE_M);
    c->end_x = (float)((c->samples - 1) * SLIDE_STEP_PX);
    static const float k_from[SLIDE_SECTION_COUNT] = { 0.0f, SLIDE_PINE_FROM, SLIDE_ICEFALL_FROM, SLIDE_ALLEY_FROM, SLIDE_BOULDERS_FROM, SLIDE_AVALANCHE_FROM };
    for (int i = 0; i < SLIDE_SECTION_COUNT; i++) {
        c->section_x[i] = x_at_arc(c, k_from[i] * SLIDE_COURSE_M);
    }
    c->section_x[SLIDE_SECTION_COUNT] = c->end_x;
    c->avalanche_x = c->section_x[SLIDE_AVALANCHE_RUN];
    for (int i = 0; i < plan.ramp_count; i++) {
        c->ramps[i].banner_x = x_at_arc(c, plan.ramps[i].start_m - SLIDE_RAMP_BANNER_LEAD_M);
    }
    for (int i = 0; i < plan.zone_count; i++) {
        c->zones[c->zone_count++] = (SlideZone){ plan.zones[i].surface, x_at_arc(c, plan.zones[i].s0), x_at_arc(c, plan.zones[i].s1) };
    }
    c->zones[c->zone_count++] = (SlideZone){ SURFACE_CHUTE, x_at_arc(c, SLIDE_CHUTE_FROM * SLIDE_COURSE_M), c->end_x };

    place_obstacles(c, &plan, seed, c->density_percent);
    place_coins(c, seed);
    place_props(c, seed);
    return c;
}
