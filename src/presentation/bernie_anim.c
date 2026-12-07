#include "presentation/bernie_anim.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"

/* ---- Tuning ------------------------------------------------------------- */

#define WALK_FRAME_PX       5.0f    /* distance walked per frame of the gait */

/* Vertical speed (px/s) that separates the frames of a jump. */
#define JUMP_FAST_RISE     -150.0f
#define JUMP_SLOW_RISE      -45.0f
#define JUMP_SLOW_FALL        45.0f
#define JUMP_FAST_FALL       150.0f

#define LAND_MIN_SPEED       150.0f  /* slower touchdowns do not squash him */
#define LAND_RUNNING_SPEED    40.0f  /* a squash would hide a run: skip it */
#define LAND_DEEP_TICKS         3    /* deepest squash... */
#define LAND_TICKS              8    /* ...and until he is upright again */

#define SKID_MIN_SPEED        35.0f  /* braking against at least this */
#define SETTLE_TICKS            5

#define BREATH_PERIOD_S       1.0f   /* in, then out, each this long */
#define BLINK_MIN_S           2.4f
#define BLINK_MAX_S           5.0f
#define BLINK_TICKS             7
#define TAP_AFTER_S           5.0f   /* bored: taps a foot... */
#define TAP_CYCLE_S           6.5f   /* ...in bursts of this period */
#define TAP_BURST_S           1.5f
#define TAP_BEAT_S            0.30f

#define SHIVER_AFTER_S        7.0f   /* standing about this long in the cold... */
#define SHIVER_CYCLE_S        9.0f   /* ...he shivers, again and again, */
#define SHIVER_BURST_S        0.70f  /* for this long each time */
#define SHIVER_BEAT_TICKS       3    /* and the shake flips this often */

/* ---- The cowlick: a spring on the crown ---------------------------------- */

#define TUFT_TRAIL_PER_SPEED  0.034f /* px of lean per px/s: it streams out behind */
#define TUFT_WIND_PX          9.0f   /* px of lean per px/tick^2 of wind */
#define TUFT_LEAN_MAX         3.0f
#define TUFT_STIFFNESS        0.20f  /* the spring pulling the lean to its target */
#define TUFT_KEEP             0.80f  /* share of the lean's speed kept each tick */
#define TUFT_LIFT_STIFFNESS   0.24f
#define TUFT_LIFT_KEEP        0.76f
#define TUFT_FALL_SPEED       170.0f /* falling this fast it stands right up */
#define TUFT_STEP_KICK       -0.45f  /* each footfall presses it down a little */
#define TUFT_LAND_KICK       -1.30f  /* a landing slaps it flat, then it bounces back */

/* ---- Scarf: a short chain, dragged through the air ---------------------- */

#define SCARF_FLUTTER         0.10f   /* px/tick^2 of ripple at full speed */
#define NECK_SIDE_RATE        0.28f   /* how fast the scarf swings round */
#define SCARF_RESET_DISTANCE  40.0f   /* farther than this: he was teleported */
#define CLIMB_NECK_X          1.0f    /* the knot's place on his back, px right of the spine */
#define CLIMB_BLEND_RATE      0.30f   /* how fast the tie point moves to or from his back */
#define CLIMB_SWAY            0.20f   /* px/tick^2 the tail is swung by each hand and foot */

/* ---- Frame choice ------------------------------------------------------- */

/* The gait, in the order it is walked (it starts on a passing pose). */
static const PlayerFrame k_gait[PF_WALK_FRAMES] = {
    PF_WALK_0, PF_WALK_1, PF_WALK_2, PF_WALK_3,
    PF_WALK_4, PF_WALK_5, PF_WALK_6, PF_WALK_7 };

/* The duck shuffle and the punching shuffles keep the engine's 4-step beat. */
static const PlayerFrame k_duck_walk[4] = {
    PF_DUCK_WALK_0, PF_DUCK, PF_DUCK_WALK_1, PF_DUCK };
static const PlayerFrame k_punch_walk[4] = {
    PF_PUNCH_WALK_0, PF_PUNCH, PF_PUNCH_WALK_1, PF_PUNCH };
static const PlayerFrame k_punch_duck_walk[4] = {
    PF_PUNCH_DUCK_WALK_0, PF_PUNCH_DUCK, PF_PUNCH_DUCK_WALK_1, PF_PUNCH_DUCK };

int bernie_walk_index(float distance)
{
    const int step = (int)(distance / WALK_FRAME_PX);
    return step < 0 ? 0 : step % PF_WALK_FRAMES;
}

PlayerFrame bernie_walk_frame(float distance)
{
    return k_gait[bernie_walk_index(distance)];
}

static bool is_passing(int index)
{
    return index % 4 == 0;
}

/* Standing about: breathing, blinking and, in time, tapping a foot. */
static PlayerFrame idle_frame(const BernieAnim *anim)
{
    const bool breath_out = ((int)(anim->idle_time / BREATH_PERIOD_S) & 1) != 0;
    const bool blink = anim->blink_left > 0;

    if (anim->idle_time >= TAP_AFTER_S) {
        const float t = fmodf(anim->idle_time - TAP_AFTER_S, TAP_CYCLE_S);
        if (t < TAP_BURST_S && fmodf(t, TAP_BEAT_S) < TAP_BEAT_S * 0.45f) {
            return PF_IDLE_TAP;
        }
    }
    if (blink) {
        return breath_out ? PF_IDLE_BLINK_1 : PF_IDLE_BLINK_0;
    }
    return breath_out ? PF_IDLE_1 : PF_IDLE_0;
}

static PlayerFrame air_frame(const Player *player)
{
    const float vy = player->body.vel.y;

    if (vy < JUMP_FAST_RISE) {
        return PF_JUMP_RISE_0;
    }
    if (vy < JUMP_SLOW_RISE) {
        return PF_JUMP_RISE_1;
    }
    if (vy <= JUMP_SLOW_FALL) {
        return PF_JUMP_APEX;
    }
    return vy <= JUMP_FAST_FALL ? PF_JUMP_FALL_0 : PF_JUMP_FALL_1;
}

static PlayerFrame land_frame(const BernieAnim *anim)
{
    return anim->land_ticks <= LAND_DEEP_TICKS ? PF_LAND_0 : PF_LAND_1;
}

static bool is_skidding(const Player *player)
{
    return player->on_ground && !player->ducking &&
           player->body.vel.x * (float)player->facing < -SKID_MIN_SPEED;
}

/* How far round a somersault he is, in eighths of a turn. */
static int somersault_step(const BernieAnim *anim)
{
    const int step = (int)(anim->spin_time / PLAYER_SOMERSAULT_PERIOD *
                           (float)PF_SOMERSAULT_FRAMES);
    return step % PF_SOMERSAULT_FRAMES;
}

static bool is_climb_frame(PlayerFrame frame)
{
    return frame >= PF_CLIMB_0 && frame <= PF_CLIMB_3;
}

static PlayerFrame choose_frame(BernieAnim *anim, const Player *player)
{
    switch (player_pose(player)) {
    case PLAYER_POSE_WALK: {
        if (is_skidding(player)) {
            return PF_SKID;
        }
        const int index = bernie_walk_index(player->walk_distance);
        anim->walk_index = index;
        return k_gait[index];
    }
    case PLAYER_POSE_IDLE:
        if (anim->settle_ticks > 0) {
            return anim->settle_frame;
        }
        if (anim->land_ticks > 0 && anim->land_ticks <= LAND_TICKS) {
            return land_frame(anim);
        }
        return idle_frame(anim);
    case PLAYER_POSE_JUMP:
        return air_frame(player);
    case PLAYER_POSE_UPPERCUT:
        return PF_UPPERCUT;
    case PLAYER_POSE_SOMERSAULT:
        return PF_SOMERSAULT_0 + somersault_step(anim);
    case PLAYER_POSE_DUCK:
        return PF_DUCK;
    case PLAYER_POSE_DUCK_WALK:
        return k_duck_walk[player_walk_step(player)];
    case PLAYER_POSE_PUNCH:
        return PF_PUNCH;
    case PLAYER_POSE_PUNCH_WALK:
        return k_punch_walk[player_walk_step(player)];
    case PLAYER_POSE_PUNCH_AIR:
        return PF_PUNCH_AIR;
    case PLAYER_POSE_PUNCH_DUCK:
        return PF_PUNCH_DUCK;
    case PLAYER_POSE_PUNCH_DUCK_WALK:
        return k_punch_duck_walk[player_walk_step(player)];
    case PLAYER_POSE_SNOW_BEND:
        return PF_SNOW_BEND;
    case PLAYER_POSE_SNOW_SCOOP:
        return PF_SNOW_SCOOP;
    case PLAYER_POSE_SNOW_WIND:
        return PF_SNOW_WIND;
    case PLAYER_POSE_SNOW_SWING:
        return PF_SNOW_SWING;
    case PLAYER_POSE_SNOW_THROW:
        return PF_SNOW_THROW;
    case PLAYER_POSE_CANE_WIND:
        return PF_CANE_WIND;
    case PLAYER_POSE_CANE_SWING:
        return PF_CANE_SWING;
    case PLAYER_POSE_BOOM_COIL:
        return PF_BOOM_COIL;
    case PLAYER_POSE_BOOM_WIND:
        return PF_BOOM_WIND;
    case PLAYER_POSE_BOOM_SNAP:
        return PF_BOOM_SNAP;
    case PLAYER_POSE_BOOM_FOLLOW:
        return PF_BOOM_FOLLOW;
    case PLAYER_POSE_BOOM_CATCH:
        return PF_BOOM_CATCH;
    case PLAYER_POSE_CANE_WIND_AIR:
        return PF_CANE_AIR_WIND;
    case PLAYER_POSE_CANE_SWING_AIR:
        return PF_CANE_AIR_SWING;
    case PLAYER_POSE_THROW_AIR:
        return PF_THROW_AIR;
    case PLAYER_POSE_BOOM_WIND_AIR:
        return PF_BOOM_AIR_WIND;
    case PLAYER_POSE_BOOM_SNAP_AIR:
        return PF_BOOM_AIR_SNAP;
    case PLAYER_POSE_BOOM_FOLLOW_AIR:
        return PF_BOOM_AIR_FOLLOW;
    case PLAYER_POSE_CLIMB:
        return PF_CLIMB_0 + player_climb_step(player);
    }
    return PF_IDLE_0;
}

/* ---- Where the scarf is tied -------------------------------------------- */

/*
 * The collar sits in a different place in each frame: lower when he crouches
 * or squashes, a pixel forward when he leans into a stride. Offsets are from
 * the middle of his feet; x counts toward the way he faces (so the scarf, tied
 * behind his neck, is negative), y counts up.
 */
static Vec2 neck_offset(PlayerFrame frame)
{
    switch (frame) {
    case PF_IDLE_1:
    case PF_IDLE_BLINK_1:
        return (Vec2){ -4.5f, 10.5f };
    case PF_WALK_1:
    case PF_WALK_2:
    case PF_WALK_5:
    case PF_WALK_6:
        return (Vec2){ -3.5f, 11.5f };
    case PF_WALK_3:
    case PF_WALK_7:
        return (Vec2){ -3.5f, 10.5f };
    case PF_LAND_0:
        return (Vec2){ -4.5f, 8.5f };
    case PF_LAND_1:
        return (Vec2){ -4.5f, 9.5f };
    case PF_DUCK:
    case PF_DUCK_WALK_0:
    case PF_DUCK_WALK_1:
    case PF_PUNCH_DUCK:
    case PF_PUNCH_DUCK_WALK_0:
    case PF_PUNCH_DUCK_WALK_1:
        return (Vec2){ -4.5f, 5.5f };
    case PF_CLIMB_0:
    case PF_CLIMB_2:
        return (Vec2){ CLIMB_NECK_X, 10.0f };
    case PF_CLIMB_1:
    case PF_CLIMB_3:
        return (Vec2){ CLIMB_NECK_X, 9.0f };
    case PF_BOOM_COIL:
        return (Vec2){ -4.5f, 9.5f };
    case PF_BOOM_WIND:
    case PF_BOOM_AIR_WIND:
        return (Vec2){ -5.5f, 10.5f };
    case PF_BOOM_SNAP:
    case PF_BOOM_AIR_SNAP:
        return (Vec2){ -3.5f, 11.5f };
    case PF_BOOM_FOLLOW:
    case PF_BOOM_AIR_FOLLOW:
        return (Vec2){ -3.5f, 10.5f };
    case PF_SNOW_BEND:
        return (Vec2){ -3.5f, 10.5f };
    case PF_SNOW_SCOOP:
        return (Vec2){ -2.5f, 9.5f };
    default:
        return (Vec2){ -4.5f, 11.5f };
    }
}

HeldCane bernie_held_cane(PlayerFrame frame, bool sword, Vec2 *grip)
{
    if (frame == PF_CANE_WIND || frame == PF_CANE_AIR_WIND) {
        *grip = (Vec2){ -5.5f, 13.0f };
        return HELD_BACK;
    }
    if (frame == PF_CANE_SWING || frame == PF_CANE_AIR_SWING) {
        *grip = (Vec2){ 7.0f, 12.0f };
        return HELD_SWING;
    }
    if (frame == PF_THROW_AIR) {
        return HELD_NONE;                   /* the cane has left his hand */
    }
    const bool tucked = frame >= PF_SOMERSAULT_0 &&
                        frame < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES;
    const bool snow = frame >= PF_SNOW_BEND && frame <= PF_SNOW_THROW;
    const bool climbing = frame >= PF_CLIMB_0 && frame <= PF_CLIMB_3;
    if (!sword || tucked || snow || climbing) {      /* both hands are on the ladder */
        return HELD_NONE;
    }

    const bool punching = frame >= PF_PUNCH && frame <= PF_PUNCH_DUCK_WALK_1;
    if (punching) {
        /* From the middle of the fist, which is where the engine's box is. */
        const bool ducked = frame >= PF_PUNCH_DUCK;
        const float top = ducked ? PLAYER_FIST_TOP_DUCK : PLAYER_FIST_TOP_STAND;
        *grip = (Vec2){ PLAYER_WIDTH / 2.0f - 1.0f, top - PLAYER_FIST_HEIGHT / 2.0f };
        return HELD_SLASH;
    }
    *grip = (Vec2){ 6.0f, fmaxf(neck_offset(frame).y - 4.5f, 3.0f) };
    return HELD_CARRY;
}

HeldBoomerang bernie_held_boomerang(PlayerFrame frame, Vec2 *grip)
{
    switch (frame) {
    case PF_BOOM_COIL:
        *grip = (Vec2){ -12.0f, 5.0f };
        return HELD_BOOM_COIL;
    case PF_BOOM_WIND:
    case PF_BOOM_AIR_WIND:
        *grip = (Vec2){ -14.0f, 19.0f };
        return HELD_BOOM_CHARGE;
    case PF_BOOM_CATCH:
        *grip = (Vec2){ 7.0f, 13.5f };
        return HELD_BOOM_CARRY;
    case PF_BOOM_SNAP:
    case PF_BOOM_FOLLOW:
    case PF_BOOM_AIR_SNAP:
    case PF_BOOM_AIR_FOLLOW:
    case PF_CANE_AIR_WIND:
    case PF_CANE_AIR_SWING:
    case PF_THROW_AIR:
        return HELD_BOOM_NONE;              /* it has left his hand (or is a cane's) */
    default:
        break;
    }
    const bool tucked = frame >= PF_SOMERSAULT_0 &&
                        frame < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES;
    const bool climbing = frame >= PF_CLIMB_0 && frame <= PF_CLIMB_3;
    const bool snow = frame >= PF_SNOW_BEND && frame <= PF_CANE_SWING;
    const bool punching = frame >= PF_PUNCH && frame <= PF_PUNCH_DUCK_WALK_1;
    if (tucked || climbing || snow || punching) {
        return HELD_BOOM_NONE;
    }
    const bool ducked = frame >= PF_DUCK && frame <= PF_DUCK_WALK_1;
    *grip = (Vec2){ 6.5f, ducked ? 5.0f : 7.5f };       /* a little over his body */
    return HELD_BOOM_CARRY;
}

SwordStrike sword_strike(float seconds)
{
    /* Time, angle, and the hand's shift. Quick on the way in, slow on the way
     * out: the cut takes about four ticks, the rest is anticipation and
     * follow-through, which is what makes a cut feel heavy. */
    static const struct { float t, degrees, x, y; } k_key[] = {
        { 0.000f,  -50.0f,  0.0f,  0.0f },
        { 0.014f, -135.0f, -3.0f,  4.0f },      /* snaps back and up */
        { 0.032f, -150.0f, -4.0f,  5.0f },      /* a held breath */
        { 0.050f, -100.0f, -1.0f,  3.0f },      /* the cut begins */
        { 0.066f,  -40.0f,  3.0f,  1.0f },
        { SWORD_STRIKE_IMPACT, 5.0f, 4.0f, 0.0f },    /* through the fist box */
        { 0.100f,   18.0f,  5.0f,  2.0f },      /* the hook clears the snow */
        { 0.160f,   20.0f,  4.0f,  3.0f },      /* the follow-through */
        { 0.230f,    0.0f,  2.0f,  0.0f },
        { 0.300f,  -50.0f,  0.0f,  0.0f },      /* back to rest */
    };
    enum { KEYS = (int)(sizeof k_key / sizeof k_key[0]) };

    if (seconds <= k_key[0].t) {
        return (SwordStrike){ k_key[0].degrees, { k_key[0].x, k_key[0].y } };
    }
    for (int i = 1; i < KEYS; i++) {
        if (seconds <= k_key[i].t) {
            const float u = (seconds - k_key[i - 1].t) /
                            (k_key[i].t - k_key[i - 1].t);
            return (SwordStrike){
                k_key[i - 1].degrees + (k_key[i].degrees - k_key[i - 1].degrees) * u,
                { k_key[i - 1].x + (k_key[i].x - k_key[i - 1].x) * u,
                  k_key[i - 1].y + (k_key[i].y - k_key[i - 1].y) * u }
            };
        }
    }
    return (SwordStrike){ k_key[KEYS - 1].degrees,
                          { k_key[KEYS - 1].x, k_key[KEYS - 1].y } };
}

static float round_px(float v)
{
    return floorf(v + 0.5f);
}

/* The tie point of the scarf on the turning ball, as an offset from his feet
 * (x toward the way he faces, y up). */
static Vec2 somersault_neck_offset(PlayerFrame frame)
{
    const float angle = (float)(frame - PF_SOMERSAULT_0) * (3.14159265f / 4.0f);
    const float c = cosf(angle);
    const float s = sinf(angle);
    const float x = SOMERSAULT_NECK_X * c - SOMERSAULT_NECK_Y * s;
    const float y = SOMERSAULT_NECK_X * s + SOMERSAULT_NECK_Y * c;   /* down */
    return (Vec2){ x, (float)SOMERSAULT_PIVOT_Y - y };
}

static Vec2 neck_position(const BernieAnim *anim, const Player *player)
{
    const Vec2 off = (anim->frame >= PF_SOMERSAULT_0 &&
                      anim->frame < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES)
        ? somersault_neck_offset(anim->frame)
        : neck_offset(anim->frame);
    const float cx = round_px(player->body.pos.x + player->body.size.x / 2.0f);
    const float feet = round_px(player->body.pos.y + player->body.size.y);

    /* On a ladder his back is to us and the knot is just right of his spine,
     * whichever way he last faced; getting on and off it the tie point slides
     * between there and his neck over a few ticks instead of jumping. neck_side
     * swings from +1 (facing right) to -1, so the tie point crosses over his
     * back over a few ticks instead of jumping when he turns, too. */
    const bool climbing = is_climb_frame(anim->frame);
    const Vec2 side = climbing ? (Vec2){ -4.5f, 10.5f } : off;
    const Vec2 back = climbing ? off : (Vec2){ CLIMB_NECK_X, off.y };
    const float side_x = cx + side.x * anim->neck_side;
    const float back_x = cx + back.x;
    const float b = anim->climb_blend;
    return (Vec2){ side_x + (back_x - side_x) * b + (float)anim->shake_x,
                   feet - (side.y + (back.y - side.y) * b) };
}

static void hang_scarf(BernieAnim *anim)
{
    scarf_hang(anim->scarf, SCARF_NODES, anim->neck);
}

static void update_scarf(BernieAnim *anim, const Player *player)
{
    const float speed = sqrtf(player->body.vel.x * player->body.vel.x +
                              player->body.vel.y * player->body.vel.y);
    const float flutter = SCARF_FLUTTER * fminf(speed / PLAYER_MAX_SPEED, 1.5f) +
                          anim->ripple;

    /* The tie point first: everything else hangs from it. */
    const float target = (float)player->facing;
    anim->neck_side += (target - anim->neck_side) * NECK_SIDE_RATE;
    anim->climb_blend += ((is_climb_frame(anim->frame) ? 1.0f : 0.0f) -
                          anim->climb_blend) * CLIMB_BLEND_RATE;
    anim->neck = neck_position(anim, player);

    const float dx = anim->neck.x - anim->scarf[0].pos.x;
    const float dy = anim->neck.y - anim->scarf[0].pos.y;
    if (!anim->ready || dx * dx + dy * dy >
                            SCARF_RESET_DISTANCE * SCARF_RESET_DISTANCE) {
        anim->ready = true;
        hang_scarf(anim);
    }

    /* Climbing swings the tail from side to side, in time with the hands: once
     * round the four-frame cycle is one swing each way. */
    float sway = 0.0f;
    if (is_climb_frame(anim->frame)) {
        const float moved = fminf(fabsf(player->climb_distance - anim->climb_seen), 1.0f);
        sway = CLIMB_SWAY * moved *
               sinf(player->climb_distance / (PLAYER_CLIMB_STEP_PX * 4.0f) * 6.2831853f);
    }
    anim->climb_seen = player->climb_distance;

    scarf_step(anim->scarf, SCARF_NODES, anim->neck, flutter, anim->time,
               sway + anim->wind);
}

static bool is_tucked(PlayerFrame frame)
{
    return frame >= PF_SOMERSAULT_0 && frame < PF_SOMERSAULT_0 + PF_SOMERSAULT_FRAMES;
}

static bool is_footfall(PlayerFrame frame)
{
    return frame == PF_WALK_3 || frame == PF_WALK_7;
}

/* One tick of the cowlick: it streams back from his speed and the wind, flattens
 * when he rises, stands up when he falls, and is slapped by a landing. */
static void update_tuft(BernieAnim *anim, const Player *player, bool landed)
{
    float lean_target = -player->body.vel.x * TUFT_TRAIL_PER_SPEED +
                        anim->wind * TUFT_WIND_PX;
    lean_target = fmaxf(-TUFT_LEAN_MAX, fminf(TUFT_LEAN_MAX, lean_target));
    anim->tuft_lean_vel = anim->tuft_lean_vel * TUFT_KEEP +
                          (lean_target - anim->tuft_lean) * TUFT_STIFFNESS;
    anim->tuft_lean += anim->tuft_lean_vel;

    float lift_target = 0.0f;
    if (!player->on_ground) {
        const float vy = player->body.vel.y;
        lift_target = vy > 0.0f ? fminf(vy / TUFT_FALL_SPEED, 1.0f)
                                : fmaxf(vy / TUFT_FALL_SPEED, -1.0f);
    }
    if (landed) {
        anim->tuft_lift_vel += TUFT_LAND_KICK;
    }
    if (is_footfall(anim->frame) && !is_footfall(anim->tuft_frame)) {
        anim->tuft_lift_vel += TUFT_STEP_KICK;
    }
    anim->tuft_frame = anim->frame;
    anim->tuft_lift_vel = anim->tuft_lift_vel * TUFT_LIFT_KEEP +
                          (lift_target - anim->tuft_lift) * TUFT_LIFT_STIFFNESS;
    anim->tuft_lift += anim->tuft_lift_vel;
    anim->tuft_lift = fmaxf(-1.5f, fminf(1.5f, anim->tuft_lift));
}

Tuft bernie_tuft(const BernieAnim *anim)
{
    Tuft tuft = { 0, { 0, 0, 0, 0 } };
    if (is_tucked(anim->frame)) {
        return tuft;
    }
    int rows = 2 + (int)floorf(anim->tuft_lift + 0.5f);
    rows = rows < 2 ? 2 : (rows > TUFT_MAX_ROWS ? TUFT_MAX_ROWS : rows);
    tuft.rows = rows;
    const float lean = fmaxf(-TUFT_LEAN_MAX, fminf(TUFT_LEAN_MAX, anim->tuft_lean));
    for (int i = 1; i < rows; i++) {
        /* The tip swings furthest; the base is rooted. */
        const float share = (float)i / (float)(rows - 1);
        tuft.dx[i] = (int)floorf(lean * share * share + 0.5f);
    }
    return tuft;
}

/* The shiver of someone left standing in the cold. */
static void update_shiver(BernieAnim *anim)
{
    anim->shake_x = 0;
    if (anim->idle_time < SHIVER_AFTER_S) {
        return;
    }
    const float t = fmodf(anim->idle_time - SHIVER_AFTER_S, SHIVER_CYCLE_S);
    if (t < SHIVER_BURST_S) {
        const int beat = (int)(t / (TICK_DT * (float)SHIVER_BEAT_TICKS));
        anim->shake_x = (beat & 1) ? 1 : -1;
    }
}

/* ---- Public API --------------------------------------------------------- */

void bernie_anim_init(BernieAnim *anim, uint32_t seed)
{
    memset(anim, 0, sizeof *anim);
    rng_seed(&anim->rng, seed ^ 0xb3e41eu);
    anim->frame = PF_IDLE_0;
    anim->neck_side = 1.0f;
    anim->was_on_ground = true;
    anim->blink_timer = rng_float(&anim->rng, BLINK_MIN_S, BLINK_MAX_S);
}

static void update_memory(BernieAnim *anim, const Player *player)
{
    const bool still = player_pose(player) == PLAYER_POSE_IDLE;

    anim->time += TICK_DT;
    anim->spin_time = player_pose(player) == PLAYER_POSE_SOMERSAULT
        ? anim->spin_time + TICK_DT
        : 0.0f;

    /* A landing: remember how hard, and start the squash. */
    if (!anim->was_on_ground && player->on_ground &&
        anim->last_vy > LAND_MIN_SPEED &&
        fabsf(player->body.vel.x) < LAND_RUNNING_SPEED) {
        anim->land_ticks = 1;
    } else if (anim->land_ticks > 0) {
        anim->land_ticks++;
        if (anim->land_ticks > LAND_TICKS || !still) {
            anim->land_ticks = 0;
        }
    }
    if (!player->on_ground) {
        anim->last_vy = player->body.vel.y;
    }
    anim->was_on_ground = player->on_ground;

    /* Standing about, and the blinks and taps that come of it. */
    if (still && anim->land_ticks == 0) {
        anim->idle_time += TICK_DT;
    } else {
        anim->idle_time = 0.0f;
    }
    if (anim->blink_left > 0) {
        anim->blink_left--;
    } else {
        anim->blink_timer -= TICK_DT;
        if (anim->blink_timer <= 0.0f) {
            anim->blink_left = BLINK_TICKS;
            /* Now and then a quick double blink. */
            anim->blink_timer = rng_percent(&anim->rng, 20)
                ? 0.22f
                : rng_float(&anim->rng, BLINK_MIN_S, BLINK_MAX_S);
        }
    }

    /* Easing out of a stride: finish on the nearest passing pose. */
    const PlayerPose pose = player_pose(player);
    if (pose == PLAYER_POSE_WALK && !is_skidding(player)) {
        anim->settle_ticks = 0;
    } else if (pose == PLAYER_POSE_IDLE && anim->settle_ticks > 0) {
        anim->settle_ticks--;
    }
}

void bernie_anim_update(BernieAnim *anim, const Player *player)
{
    const PlayerFrame before = anim->frame;
    const bool was_walking = before >= PF_WALK_0 && before <= PF_WALK_7;

    const bool airborne = !anim->was_on_ground;
    update_memory(anim, player);
    const bool landed = airborne && player->on_ground && anim->last_vy > LAND_MIN_SPEED;

    if (was_walking && player_pose(player) == PLAYER_POSE_IDLE &&
        anim->settle_ticks == 0 && !is_passing(anim->walk_index)) {
        /* He has just stopped mid-stride: ease through the next passing pose. */
        anim->settle_ticks = SETTLE_TICKS;
        anim->settle_frame = k_gait[((anim->walk_index + 3) / 4 * 4) %
                                    PF_WALK_FRAMES];
    }

    anim->frame = choose_frame(anim, player);
    update_shiver(anim);
    update_scarf(anim, player);
    update_tuft(anim, player, landed);
}
