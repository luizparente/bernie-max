#include "npc/snowman.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "npc/penguin.h"
#include "core/mathutil.h"

#define PI_F 3.14159265f

/* Solid colours only, and none of them Bernie's red and white. */
static const uint32_t k_scarf_rgb[SNOWMAN_SCARF_COLOURS] = {
    0x2f6fd6,   /* blue */
    0x2fa04a,   /* green */
    0xf2c230,   /* yellow */
    0xf07a22,   /* orange */
    0x8a4fd0,   /* purple */
    0xe86aa8,   /* pink */
    0x25b5b0,   /* teal */
    0x7b4a2a,   /* brown */
};

void snowmen_clear(SnowmanField *snowmen)
{
    memset(snowmen, 0, sizeof *snowmen);
}

static int clamp_int(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

bool snowmen_add(SnowmanField *snowmen, Vec2 base, bool mirrored, int look,
                 int scarf_colour, int activate_percent, int late_percent,
                 int contact_percent)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        Snowman *slot = &snowmen->items[i];
        if (!slot->active) {
            memset(slot, 0, sizeof *slot);
            slot->active = true;
            slot->base = base;
            slot->mirrored = mirrored;
            slot->look = clamp_int(look, 0, SNOWMAN_LOOKS - 1);
            slot->scarf_colour = clamp_int(scarf_colour, 0,
                                           SNOWMAN_SCARF_COLOURS - 1);
            slot->phase = SNOWMAN_CALM;
            rng_seed(&slot->rng, rng_hash((uint32_t)(base.x * 31.0f) ^
                                          ((uint32_t)(base.y * 17.0f) << 16) ^
                                          0x5EEDC0DEu));
            slot->wake_range = rng_float(&slot->rng,
                                         SNOWMAN_WAKE_RANGE * SNOWMAN_WAKE_MIN_SHARE,
                                         SNOWMAN_WAKE_RANGE);
            slot->awakens = rng_percent(&slot->rng, activate_percent);
            const bool late = rng_percent(&slot->rng, late_percent);
            const bool contact = rng_percent(&slot->rng, contact_percent);
            slot->late_riser = !slot->awakens && late;
            slot->by_contact = slot->late_riser && contact;
            return true;
        }
    }
    return false;
}

int snowmen_count(const SnowmanField *snowmen)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        count += snowmen->items[i].active ? 1 : 0;
    }
    return count;
}

/* ---- Sizes -------------------------------------------------------------- */

int snowman_height(void)
{
    return (int)floorf(penguin_height(PENGUIN_SIZES - 1) * SNOWMAN_SCALE + 0.5f);
}

int snowman_body_diameter(void)
{
    return (int)floorf((float)snowman_height() * SNOWMAN_BODY_SHARE + 0.5f);
}

int snowman_head_diameter(void)
{
    return (int)floorf((float)snowman_height() * SNOWMAN_HEAD_SHARE + 0.5f);
}

int snowman_hat_height(void)
{
    /* The brim sits 2 rows into the head, which sits 2 rows into the bottom ball. */
    return snowman_height() - snowman_body_diameter() - snowman_head_diameter() + 4;
}

float snowman_body_rx(int level)
{
    return (float)snowman_body_diameter() / 2.0f +
           0.45f * (float)clamp_int(level, 0, SNOWMAN_SQUASH_LEVELS - 1);
}

float snowman_body_ry(int level)
{
    return (float)snowman_body_diameter() / 2.0f -
           0.65f * (float)clamp_int(level, 0, SNOWMAN_SQUASH_LEVELS - 1);
}

uint32_t snowman_scarf_rgb(int colour)
{
    return k_scarf_rgb[clamp_int(colour, 0, SNOWMAN_SCARF_COLOURS - 1)];
}

/* ---- Easing and blending ------------------------------------------------ */

static float unit(float u)
{
    return clampf(u, 0.0f, 1.0f);
}

static float smooth(float u)
{
    u = unit(u);
    return u * u * (3.0f - 2.0f * u);
}

/* Overshoots, then settles: a spring. */
static float back(float u)
{
    u = unit(u) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

static float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

static Vec2 lerp2(Vec2 a, Vec2 b, float t)
{
    return (Vec2){ lerp(a.x, b.x, t), lerp(a.y, b.y, t) };
}

static void blend(const SnowmanPose *a, const SnowmanPose *b, float t,
                  SnowmanPose *out)
{
    *out = *b;
    out->lift = lerp(a->lift, b->lift, t);
    out->squash = lerp(a->squash, b->squash, t);
    out->body_dx = lerp(a->body_dx, b->body_dx, t);
    out->head_dx = lerp(a->head_dx, b->head_dx, t);
    out->head_dy = lerp(a->head_dy, b->head_dy, t);
    out->hat_dx = lerp(a->hat_dx, b->hat_dx, t);
    out->hat_dy = lerp(a->hat_dy, b->hat_dy, t);
    out->held = lerp(a->held, b->held, t);
    for (int i = 0; i < 2; i++) {
        out->hand[i] = lerp2(a->hand[i], b->hand[i], t);
    }
}

/* ---- The pose ----------------------------------------------------------- */

/* Where the shoulders sit on the round, standing ball. */
static Vec2 nominal_shoulder(int arm)
{
    const float r = (float)snowman_body_diameter() / 2.0f;
    return (Vec2){ (arm == 0 ? 1.0f : -1.0f) * (r - 1.0f), -r - 2.0f };
}

static Vec2 out_from(int arm, float dx, float dy)
{
    const Vec2 s = nominal_shoulder(arm);
    return (Vec2){ s.x + dx, s.y + dy };
}

/* Arms at rest, by look: raised, one up and one down, or hanging out. */
static void raw_calm(const Snowman *sm, float clock, SnowmanPose *p)
{
    memset(p, 0, sizeof *p);
    p->face = SNOWMAN_FACE_FRIENDLY;
    const float sway = 1.3f * sinf(clock * 1.7f + sm->base.x * 0.37f);
    switch (sm->look) {
    case 0:
        p->hand[0] = out_from(0, 8.0f, -13.0f + sway);
        p->hand[1] = out_from(1, -8.0f, -13.0f - sway);
        break;
    case 1:
        p->hand[0] = out_from(0, 8.0f, -13.0f + sway);
        p->hand[1] = out_from(1, -9.0f, 6.0f + sway);
        break;
    default:
        p->hand[0] = out_from(0, 14.0f, 3.0f + sway);
        p->hand[1] = out_from(1, -14.0f, 3.0f - sway);
        break;
    }
}

/* Between throws: crouched forward a little, twigs up and clawing. */
static void raw_glare(float clock, SnowmanPose *p)
{
    memset(p, 0, sizeof *p);
    const float shake = 0.9f * sinf(clock * 41.0f);
    p->face = SNOWMAN_FACE_EVIL;
    p->head_dx = 0.5f;
    p->hand[0] = out_from(0, 8.0f, -14.0f + shake);
    p->hand[1] = out_from(1, -8.0f, -13.0f - shake);
}

/* Jolts awake: a shudder, a leap with the arms thrown up, the hat flying. */
static void raw_wake(const Snowman *sm, float clock, float u, SnowmanPose *p)
{
    SnowmanPose rest, glare;
    raw_calm(sm, clock, &rest);
    raw_glare(clock, &glare);

    SnowmanPose peak = glare;
    peak.hand[0] = out_from(0, 3.0f, -16.0f);
    peak.hand[1] = out_from(1, -3.0f, -16.0f);

    SnowmanPose arms;
    if (u < 0.45f) {
        blend(&rest, &peak, back(u / 0.45f), &arms);
    } else {
        blend(&peak, &glare, smooth((u - 0.45f) / 0.55f), &arms);
    }
    *p = arms;

    p->face = u < 0.28f ? SNOWMAN_FACE_FRIENDLY
                        : (u < 0.82f ? SNOWMAN_FACE_ROAR : SNOWMAN_FACE_EVIL);
    if (u < 0.12f) {                                    /* the shudder, then a crouch */
        p->body_dx = ((int)(u * 70.0f) % 2 == 0) ? 0.6f : -0.6f;
        p->squash = 2.0f * smooth(u / 0.12f);
        p->head_dy = 1.0f;
    }
    const float jump = (u - 0.12f) / 0.50f;
    if (jump > 0.0f && jump < 1.0f) {
        p->lift = -6.0f * sinf(jump * PI_F);
        p->hat_dy = -10.0f * sinf(unit((u - 0.15f) / 0.55f) * PI_F);
        p->head_dy = -1.0f * sinf(jump * PI_F);
    }
    const float land = (u - 0.62f) / 0.18f;
    if (land > 0.0f && land < 1.0f) {                   /* lands heavy, hat bounces */
        p->squash = 2.0f * sinf(land * PI_F);
        p->head_dy = 1.0f + sinf(land * PI_F);
        p->hat_dy = -2.0f * sinf(land * PI_F);
    }
}

/* Crouch, dig the snow, pat it into a ball, stand with it. */
static void raw_scoop(const Snowman *sm, float clock, float u, SnowmanPose *p)
{
    (void)sm;
    SnowmanPose glare;
    raw_glare(clock, &glare);
    *p = glare;

    const float crouch = smooth(u / 0.22f);
    const float stand = 1.0f - 0.70f * smooth((u - 0.78f) / 0.22f);
    const float c = crouch * stand;
    p->squash = 3.0f * c;
    p->body_dx = 1.5f * c;
    p->head_dx = 2.5f * c;
    p->head_dy = 3.0f * c;
    p->hat_dx = 1.0f * c;
    p->face = SNOWMAN_FACE_EVIL;

    const Vec2 dig = { 15.0f, -1.0f };      /* where the hand meets the snow */
    const Vec2 pat = { 9.0f, -2.0f };
    const Vec2 chest = { 13.0f, -17.0f };
    if (u < 0.28f) {
        p->hand[0] = lerp2(glare.hand[0], dig, smooth(u / 0.28f));
    } else if (u < 0.68f) {
        const float v = (u - 0.28f) / 0.40f;
        p->hand[0] = (Vec2){ lerp(dig.x, pat.x, smooth(v)),
                             dig.y - 2.2f * fabsf(sinf(v * 3.0f * PI_F)) };
        p->held = smooth(v);
    } else {
        p->hand[0] = lerp2(pat, chest, smooth((u - 0.68f) / 0.32f));
        p->held = 1.0f;
    }
    /* The far twig swings back for balance. */
    p->hand[1] = lerp2(glare.hand[1], (Vec2){ -16.0f, -21.0f }, smooth(u / 0.3f));
}

/* Up and back with the ball by its head, coiled like a spring. */
static void raw_windup(const Snowman *sm, float clock, float u, SnowmanPose *p)
{
    SnowmanPose from, to;
    raw_scoop(sm, clock, 1.0f, &from);
    to = from;
    to.squash = 2.0f;
    to.body_dx = -1.5f;
    to.head_dx = -2.0f;
    to.head_dy = -1.0f;
    to.hat_dx = -1.0f;
    to.held = 1.0f;
    to.hand[0] = (Vec2){ 11.0f, -34.0f };
    to.hand[1] = (Vec2){ -17.0f, -27.0f };
    blend(&from, &to, smooth(u), p);
    p->face = SNOWMAN_FACE_EVIL;
    p->held = 1.0f;
    if (u > 0.6f) {                                     /* trembling with effort */
        p->hand[0].y += 0.7f * sinf(u * 160.0f);
    }
}

/* The whip: back and up, then fast out and down, the body following. */
static void raw_throw(const Snowman *sm, float clock, float u, SnowmanPose *p)
{
    SnowmanPose from, mid, end;
    raw_windup(sm, clock, 1.0f, &from);
    mid = from;
    mid.squash = 0.0f;
    mid.body_dx = 3.5f;
    mid.head_dx = 3.0f;
    mid.head_dy = 1.0f;
    mid.hat_dx = 1.5f;
    mid.hand[0] = (Vec2){ 20.0f, -26.0f };
    mid.hand[1] = (Vec2){ -18.0f, -14.0f };
    end = mid;
    end.squash = 1.0f;
    end.body_dx = 3.0f;
    end.head_dx = 2.5f;
    end.head_dy = 1.5f;
    end.hand[0] = (Vec2){ 17.0f, -6.0f };
    if (u < SNOWMAN_RELEASE_AT) {
        blend(&from, &mid, powf(u / SNOWMAN_RELEASE_AT, 1.6f), p);
    } else {
        blend(&mid, &end, smooth((u - SNOWMAN_RELEASE_AT) / (1.0f - SNOWMAN_RELEASE_AT)), p);
    }
    p->face = (u > 0.1f && u < 0.85f) ? SNOWMAN_FACE_ROAR : SNOWMAN_FACE_EVIL;
    p->held = u < SNOWMAN_RELEASE_AT ? 1.0f : 0.0f;
}

static void raw_recover(const Snowman *sm, float clock, float u, SnowmanPose *p)
{
    SnowmanPose from, glare;
    raw_throw(sm, clock, 1.0f, &from);
    raw_glare(clock, &glare);
    blend(&from, &glare, smooth(u), p);
    p->face = SNOWMAN_FACE_EVIL;
    p->held = 0.0f;
}

static float phase_length(SnowmanPhase phase, const Snowman *sm)
{
    switch (phase) {
    case SNOWMAN_WAKE:    return SNOWMAN_WAKE_TIME;
    case SNOWMAN_GLARE:   return sm->rest;
    case SNOWMAN_SCOOP:   return SNOWMAN_SCOOP_TIME;
    case SNOWMAN_WINDUP:  return SNOWMAN_WINDUP_TIME;
    case SNOWMAN_THROW:   return SNOWMAN_THROW_TIME;
    case SNOWMAN_RECOVER: return SNOWMAN_RECOVER_TIME;
    default:              return 1.0f;
    }
}

static float progress(const Snowman *sm)
{
    return unit(sm->time / maxf(phase_length(sm->phase, sm), 0.0001f));
}

/* The raw pose of a phase, before the arms are worked out. */
static void raw_pose(const Snowman *sm, float clock, SnowmanPose *p)
{
    const float u = progress(sm);
    switch (sm->phase) {
    case SNOWMAN_WAKE:    raw_wake(sm, clock, u, p); break;
    case SNOWMAN_GLARE:   raw_glare(clock, p); break;
    case SNOWMAN_SCOOP:   raw_scoop(sm, clock, u, p); break;
    case SNOWMAN_WINDUP:  raw_windup(sm, clock, u, p); break;
    case SNOWMAN_THROW:   raw_throw(sm, clock, u, p); break;
    case SNOWMAN_RECOVER: raw_recover(sm, clock, u, p); break;
    default:              raw_calm(sm, clock, p); break;
    }
}

/*
 * Two twigs, shoulder to elbow to hand. The hand is brought within reach, and
 * the elbow bends outward (away from the body), which keeps it from jumping
 * from side to side as the hand moves.
 */
static void solve_arm(Vec2 shoulder, Vec2 *hand, Vec2 *elbow, float outward)
{
    const float reach = 2.0f * SNOWMAN_ARM_LENGTH - 0.05f;
    Vec2 d = { hand->x - shoulder.x, hand->y - shoulder.y };
    float dist = sqrtf(d.x * d.x + d.y * d.y);
    if (dist > reach) {
        d.x *= reach / dist;
        d.y *= reach / dist;
        dist = reach;
    } else if (dist < 2.0f) {
        d = (Vec2){ outward * 2.0f, 0.0f };
        dist = 2.0f;
    }
    *hand = (Vec2){ shoulder.x + d.x, shoulder.y + d.y };
    const float half = dist / 2.0f;
    const float h = sqrtf(maxf(SNOWMAN_ARM_LENGTH * SNOWMAN_ARM_LENGTH -
                               half * half, 0.0f));
    const Vec2 u = { d.x / dist, d.y / dist };
    Vec2 perp = { -u.y, u.x };
    if (perp.x * outward + perp.y * 0.3f < 0.0f) {
        perp = (Vec2){ -perp.x, -perp.y };
    }
    *elbow = (Vec2){ shoulder.x + u.x * half + perp.x * h,
                     shoulder.y + u.y * half + perp.y * h };
}

static void finish(SnowmanPose *p)
{
    p->squash = clampf(p->squash, 0.0f, (float)SNOWMAN_SQUASH_LEVELS - 1.0f);
    p->squash_level = (int)(p->squash + 0.5f);
    const float rx = snowman_body_rx(p->squash_level);
    const float ry = snowman_body_ry(p->squash_level);
    const float d2 = (float)snowman_head_diameter();

    const float top = p->lift - 2.0f * ry;
    p->shoulder[0] = (Vec2){ p->body_dx + rx - 1.0f, p->lift - ry - 2.0f };
    p->shoulder[1] = (Vec2){ p->body_dx - rx + 1.0f, p->lift - ry - 2.0f };
    for (int i = 0; i < 2; i++) {
        solve_arm(p->shoulder[i], &p->hand[i], &p->elbow[i],
                  i == 0 ? 1.0f : -1.0f);
    }
    p->head = (Vec2){ p->head_dx, top + 2.0f - d2 / 2.0f + p->head_dy };
    p->hat = (Vec2){ p->head_dx + p->hat_dx,
                     p->head.y - d2 / 2.0f + 2.0f + p->hat_dy };
    p->wrap = (Vec2){ (p->body_dx + p->head_dx) / 2.0f, top + 2.5f };
    p->neck = (Vec2){ p->wrap.x - 5.0f, p->wrap.y };

    p->ball_radius = 0.5f + 4.0f * p->held;
    p->ball = (Vec2){ p->hand[0].x + 0.5f, p->hand[0].y - p->ball_radius + 1.5f };
    p->ball_size = clamp_int((int)(p->held * (float)SNOWMAN_BALL_SIZES - 0.01f), 0,
                             SNOWMAN_BALL_SIZES - 1);
}

void snowman_pose(const Snowman *snowman, float clock, SnowmanPose *pose)
{
    raw_pose(snowman, clock, pose);
    pose->eyes = snowman->eyes;
    pose->flare = (snowman->phase == SNOWMAN_WINDUP ||
                   snowman->phase == SNOWMAN_THROW) ? 1.0f
                                                    : 0.35f * snowman->eyes;
    finish(pose);
}

Vec2 snowman_world(const Snowman *snowman, Vec2 local)
{
    const float dir = snowman->mirrored ? -1.0f : 1.0f;
    return (Vec2){ snowman->base.x + dir * local.x, snowman->base.y + local.y };
}

Vec2 snowman_neck(const Snowman *snowman, const SnowmanPose *pose)
{
    return snowman_world(snowman, pose->neck);
}

/* ---- Behaviour ---------------------------------------------------------- */

bool snowman_is_awake(const Snowman *snowman)
{
    return snowman->phase != SNOWMAN_CALM;
}

/* The glow as the eyes first catch: dead, a spark, dead, then stronger. */
static float flicker_on(float u)
{
    static const float k[8] = { 0.0f, 0.0f, 0.55f, 0.0f, 0.85f, 0.2f, 1.0f, 0.7f };
    return k[clamp_int((int)(u * 8.0f), 0, 7)];
}

static void enter(Snowman *sm, SnowmanPhase phase)
{
    sm->phase = phase;
    sm->time = 0.0f;
    sm->released = false;
    if (phase == SNOWMAN_GLARE) {
        sm->rest = rng_float(&sm->rng, SNOWMAN_GLARE_MIN, SNOWMAN_GLARE_MAX);
    }
}

static void turn_toward(Snowman *sm, float dx)
{
    if (dx != 0.0f) {
        sm->mirrored = dx < 0.0f;
    }
}

/* Lets the ball go at Bernie, in an arc that lands where he will be. */
/* The row of stones it stands on, as far as they run: its balls pass through. */
static PassBand own_platform(const Snowman *sm, const TileMap *map)
{
    PassBand pass = { false, 0, 0, 0 };
    if (map == NULL) {
        return pass;
    }
    const int row = (int)floorf(sm->base.y / (float)TILE_SIZE);
    const int col = (int)floorf(sm->base.x / (float)TILE_SIZE);
    if (!tilemap_is_solid(map, col, row)) {
        return pass;
    }
    int lo = col, hi = col;
    while (lo > 0 && tilemap_is_solid(map, lo - 1, row)) {
        lo--;
    }
    while (hi < map->cols - 1 && tilemap_is_solid(map, hi + 1, row)) {
        hi++;
    }
    return (PassBand){ true, row, lo, hi };
}

static void throw_ball(Snowman *sm, const TileMap *map, ProjectilePool *foe_balls,
                       Vec2 target, Vec2 target_vel)
{
    SnowmanPose pose;
    snowman_pose(sm, 0.0f, &pose);
    const Vec2 from = snowman_world(sm, pose.ball);
    const float dist = sqrtf((target.x - from.x) * (target.x - from.x) +
                             (target.y - from.y) * (target.y - from.y));
    const float flight = clampf(dist / SNOWMAN_BALL_SPEED, SNOWMAN_BALL_TIME_MIN,
                                SNOWMAN_BALL_TIME_MAX);
    const float aim_x = target.x + target_vel.x * flight * SNOWMAN_BALL_LEAD;
    Vec2 vel = { (aim_x - from.x) / flight,
                 (target.y - from.y) / flight - 0.5f * SNOWMAN_BALL_GRAVITY * flight };
    vel.x = clampf(vel.x, -320.0f, 320.0f);
    vel.y = clampf(vel.y, -420.0f, 420.0f);
    (void)projectile_spawn_foe_ball(
        foe_balls, (Vec2){ from.x - SNOWMAN_BALL_SIZE / 2.0f,
                           from.y - SNOWMAN_BALL_SIZE / 2.0f }, vel,
        own_platform(sm, map));
}

static bool crossed(float before, float now, float at)
{
    return before < at && now >= at;
}

/* Does his box (centred on `target`) overlap the snowman's? */
static bool touching(const Snowman *sm, Vec2 target, Vec2 size)
{
    const float half_w = ((float)snowman_body_diameter() + size.x) / 2.0f;
    const float half_h = ((float)snowman_height() + size.y) / 2.0f;
    const float mid_y = sm->base.y - (float)snowman_height() / 2.0f;
    return fabsf(target.x - sm->base.x) < half_w && fabsf(target.y - mid_y) < half_h;
}

static void update_one(Snowman *sm, const TileMap *map, ProjectilePool *foe_balls,
                       Vec2 target, Vec2 target_size, Vec2 target_vel, float view_w)
{
    const float dx = target.x - sm->base.x;
    const float dist = fabsf(dx);
    const float wake_at = view_w * sm->wake_range;
    const bool near = dist <= wake_at;

    sm->events = 0;
    const float before = progress(sm);
    sm->time += TICK_DT;
    const float u = progress(sm);
    const bool done = sm->time >= phase_length(sm->phase, sm);

    switch (sm->phase) {
    case SNOWMAN_CALM:
        sm->eyes = 0.0f;
        if (near && sm->awakens) {
            turn_toward(sm, dx);
            enter(sm, SNOWMAN_WAKE);
        } else if (sm->by_contact) {
            if (touching(sm, target, target_size)) {
                turn_toward(sm, dx);
                enter(sm, SNOWMAN_WAKE);
            }
        } else if (sm->late_riser) {
            /* Nothing counts until he has crossed from one side to the other. */
            const int side = dx < 0.0f ? -1 : (dx > 0.0f ? 1 : 0);
            if (sm->side == 0) {
                sm->side = side;
            } else if (!sm->crossed && side != 0 && side != sm->side) {
                sm->crossed = true;
            }
            if (sm->crossed) {
                sm->late_timer += TICK_DT;
                if (sm->late_timer >= SNOWMAN_LATE_DELAY) {
                    turn_toward(sm, dx);
                    enter(sm, SNOWMAN_WAKE);
                }
            }
        }
        break;

    case SNOWMAN_WAKE:
        sm->eyes = flicker_on(u);
        if (crossed(before, u, 0.12f)) {
            sm->events |= SNOWMAN_EVENT_WAKE;
        }
        if (crossed(before, u, 0.62f)) {
            sm->events |= SNOWMAN_EVENT_LAND;
        }
        if (done) {
            enter(sm, SNOWMAN_GLARE);
        }
        break;

    case SNOWMAN_GLARE:
        sm->eyes = approachf(sm->eyes, 1.0f, 7.0f * TICK_DT);
        if (done) {
            turn_toward(sm, dx);
            enter(sm, SNOWMAN_SCOOP);
        }
        break;

    case SNOWMAN_SCOOP:
        sm->eyes = approachf(sm->eyes, 1.0f, 7.0f * TICK_DT);
        if (u >= 0.28f && u < 0.68f && (int)(sm->time / TICK_DT) % 4 == 0) {
            sm->events |= SNOWMAN_EVENT_SCOOP;
        }
        if (crossed(before, u, 0.68f)) {
            sm->events |= SNOWMAN_EVENT_PACKED;
        }
        if (done) {
            enter(sm, SNOWMAN_WINDUP);
        }
        break;

    case SNOWMAN_WINDUP:
        sm->eyes = approachf(sm->eyes, 1.0f, 9.0f * TICK_DT);
        if (done) {
            enter(sm, SNOWMAN_THROW);
        }
        break;

    case SNOWMAN_THROW:
        sm->eyes = 1.0f;
        if (!sm->released && u >= SNOWMAN_RELEASE_AT) {
            sm->released = true;
            throw_ball(sm, map, foe_balls, target, target_vel);
            sm->events |= SNOWMAN_EVENT_THROW;
        }
        if (done) {
            enter(sm, SNOWMAN_RECOVER);
        }
        break;

    case SNOWMAN_RECOVER:
        sm->eyes = approachf(sm->eyes, 1.0f, 7.0f * TICK_DT);
        if (done) {
            enter(sm, SNOWMAN_GLARE);
        }
        break;

    }
}

void snowmen_update(SnowmanField *snowmen, const TileMap *map,
                    ProjectilePool *foe_balls, Vec2 target, Vec2 target_size,
                    Vec2 target_vel, float view_w)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        Snowman *sm = &snowmen->items[i];
        if (!sm->active) {
            continue;
        }
        update_one(sm, map, foe_balls, target, target_size, target_vel, view_w);
    }
}
