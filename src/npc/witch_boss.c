/*
 * witch_boss.c - See witch_boss.h.
 */
#include "npc/witch_boss.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

#define SIDE_MARGIN_PX 34.0f        /* how near the ground's ends she goes */
#define TAU_F 6.2831853f

typedef enum Trick { TRICK_HEX, TRICK_SWOOP, TRICK_SKULLS, TRICK_SUMMON, TRICK_DIZZY } Trick;

#define LIST_LEN 8

/* Each round's tricks, ended by her dizzy spell; the last fight (summons) has its own. */
static const Trick k_tricks[2][FINAL_ROUNDS][LIST_LEN] = {
    {
        { TRICK_HEX, TRICK_HEX, TRICK_SWOOP, TRICK_SKULLS, TRICK_DIZZY },
        { TRICK_HEX, TRICK_SWOOP, TRICK_SKULLS, TRICK_SWOOP, TRICK_DIZZY },
        { TRICK_SKULLS, TRICK_HEX, TRICK_SWOOP, TRICK_HEX, TRICK_SWOOP, TRICK_DIZZY },
        { TRICK_SKULLS, TRICK_HEX, TRICK_SWOOP, TRICK_DIZZY },
    },
    {
        { TRICK_SUMMON, TRICK_HEX, TRICK_SWOOP, TRICK_HEX, TRICK_DIZZY },
        { TRICK_SUMMON, TRICK_SKULLS, TRICK_HEX, TRICK_SWOOP, TRICK_DIZZY },
        { TRICK_HEX, TRICK_SUMMON, TRICK_SWOOP, TRICK_SKULLS, TRICK_SWOOP, TRICK_DIZZY },
        { TRICK_SUMMON, TRICK_HEX, TRICK_SKULLS, TRICK_SWOOP, TRICK_SUMMON, TRICK_HEX, TRICK_SWOOP, TRICK_DIZZY },
    },
};

static float speed_of(const WitchBoss *b)
{
    return 1.0f + BOSS_ROUND_SPEEDUP * (float)b->round;
}

static float ease(float u)
{
    u = clampf(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

static void begin(WitchBoss *b, BossMove move)
{
    b->move = move;
    b->t = 0.0f;
    b->from = b->pos;
}

static float middle_of_ground(const WitchBoss *b)
{
    return (b->left + b->right) / 2.0f;
}

static float hover_y(const WitchBoss *b)
{
    return b->floor_y - BOSS_HOVER_HEIGHT;
}

static void clear_shots(WitchBoss *b)
{
    memset(b->hexes, 0, sizeof b->hexes);
    memset(b->skulls, 0, sizeof b->skulls);
}

void witch_boss_init(WitchBoss *boss, uint32_t seed, float left, float right, float floor_y, int rounds, bool can_summon)
{
    memset(boss, 0, sizeof *boss);
    boss->left = left;
    boss->right = right;
    boss->floor_y = floor_y;
    boss->rounds = rounds < 1 ? 1 : (rounds > FINAL_ROUNDS ? FINAL_ROUNDS : rounds);
    boss->can_summon = can_summon;
    boss->facing = -1;
    rng_seed(&boss->rng, seed);
}

void witch_boss_enter(WitchBoss *boss)
{
    boss->pos = (Vec2){ boss->right + 70.0f, boss->floor_y - 160.0f };
    begin(boss, BOSS_ENTER);
    boss->to = (Vec2){ middle_of_ground(boss) + 60.0f, hover_y(boss) };
    boss->facing = -1;
    boss->events |= BOSS_EVENT_ENTER | BOSS_EVENT_LAUGH;
}

void witch_boss_fight(WitchBoss *boss)
{
    boss->round = 0;
    boss->step = 0;
    boss->hits = 0;
    begin(boss, BOSS_HOVER);
}

void witch_boss_fall(WitchBoss *boss)
{
    clear_shots(boss);
    boss->frozen = 0.0f;
    begin(boss, BOSS_FALL);
    boss->to = (Vec2){ clampf(boss->pos.x, boss->left + 60.0f, boss->right - 60.0f), boss->floor_y };
}

void witch_boss_flee(WitchBoss *boss)
{
    begin(boss, BOSS_FLEE);
    boss->to = (Vec2){ boss->right + 130.0f, boss->floor_y - 260.0f };
    boss->facing = 1;
    boss->events |= BOSS_EVENT_FLEE | BOSS_EVENT_LAUGH;
}

bool witch_boss_fighting(const WitchBoss *boss)
{
    return boss->move >= BOSS_HOVER && boss->move <= BOSS_RISE;
}

bool witch_boss_defeated(const WitchBoss *boss)
{
    return boss->move >= BOSS_GLARE;
}

bool witch_boss_present(const WitchBoss *boss)
{
    return boss->move != BOSS_ABSENT && boss->move != BOSS_GONE;
}

bool witch_boss_open(const WitchBoss *boss)
{
    return boss->move == BOSS_DIZZY || boss->move == BOSS_HURT;
}

int witch_boss_hits_left(const WitchBoss *boss)
{
    return witch_boss_defeated(boss) ? 0 : (boss->rounds - boss->round) * BOSS_ROUND_HITS - boss->hits;
}

Rect witch_boss_rect(const WitchBoss *boss)
{
    return (Rect){ boss->pos.x - 20.0f, boss->pos.y - 30.0f, 40.0f, 42.0f };
}

Rect witch_boss_swoop_rect(const WitchBoss *boss)
{
    const float bottom = boss->pos.y + BOSS_SWOOP_SEAT - BOSS_SWOOP_CLEAR;
    return (Rect){ boss->pos.x - 22.0f, bottom - 16.0f, 44.0f, 16.0f };
}

Rect witch_boss_hex_rect(const Hex *hex)
{
    return (Rect){ hex->pos.x - HEX_SIZE / 2.0f, hex->pos.y - HEX_SIZE / 2.0f, HEX_SIZE, HEX_SIZE };
}

Rect witch_boss_skull_rect(const BossSkull *skull)
{
    return (Rect){ skull->x - SKULL_SIZE / 2.0f, skull->y - SKULL_SIZE / 2.0f, SKULL_SIZE, SKULL_SIZE };
}

/* ---- Her tricks ---------------------------------------------------------------------- */

static void hurl(WitchBoss *b, float him_x)
{
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        Hex *h = &b->hexes[i];
        if (h->active) {
            continue;
        }
        const Vec2 wand = { b->pos.x + (float)b->facing * 26.0f, b->pos.y - 14.0f };
        const float land_x = him_x - (float)b->facing * 30.0f;          /* it comes down short of him, with room to see it roll */
        const float dx = land_x - wand.x, dy = b->floor_y - HEX_FLOOR_UP - wand.y, far_off = maxf(hypotf(dx, dy), 1.0f);
        const float speed = HEX_SPEED * speed_of(b);
        *h = (Hex){ .active = true, .pos = wand, .vel = { dx / far_off * speed, dy / far_off * speed } };
        b->events |= BOSS_EVENT_HEX;
        return;
    }
}

static void call_skulls(WitchBoss *b, float him_x)
{
    const int count = 3 + (b->round > 1 ? 1 : 0) + (b->round > 2 ? 1 : 0);
    for (int i = 0; i < count && i < MAX_BOSS_SKULLS; i++) {
        /* The first is aimed where he stands, the rest to either side of it, so that standing still is never safe and there is always a way out. */
        const float spread = i == 0 ? 0.0f : (float)((i + 1) / 2) * ((i & 1) != 0 ? 34.0f : -34.0f) + (float)rng_range(&b->rng, -6, 6);
        b->skulls[i] = (BossSkull){ .active = true, .x = clampf(him_x + spread, b->left + 8.0f, b->right - 8.0f), .y = SKULL_TOP_Y,
                                    .warn = SKULL_WARN_TIME + SKULL_GAP_TIME * (float)i };
    }
}

static void next_trick(WitchBoss *b, float him_x)
{
    const Trick trick = k_tricks[b->can_summon ? 1 : 0][b->round][b->step];
    b->facing = him_x < b->pos.x ? -1 : 1;
    switch (trick) {
    case TRICK_HEX:
        begin(b, BOSS_CAST);
        b->volley = 1 + (b->round > 0 ? 1 : 0) + (b->round > 1 ? 1 : 0);
        b->events |= BOSS_EVENT_CAST;
        break;
    case TRICK_SWOOP: {
        begin(b, BOSS_AIM);
        const bool from_right = him_x < middle_of_ground(b);
        b->to = (Vec2){ from_right ? b->right - SIDE_MARGIN_PX : b->left + SIDE_MARGIN_PX, b->floor_y - 80.0f };
        b->facing = from_right ? -1 : 1;
        break;
    }
    case TRICK_SKULLS:
        begin(b, BOSS_SHAKE);
        call_skulls(b, him_x);
        b->events |= BOSS_EVENT_SHAKE;
        break;
    case TRICK_SUMMON:
        begin(b, BOSS_SUMMON);
        b->events |= BOSS_EVENT_CAST;
        break;
    default:
        begin(b, BOSS_SINKING);
        b->to = (Vec2){ clampf(b->pos.x, b->left + 70.0f, b->right - 70.0f), b->floor_y - BOSS_DIZZY_SEAT };
        b->dizzy_left = BOSS_DIZZY_TIME;
        break;
    }
}

/* The trick is done: on to the next (the dizzy spell, when it runs out, begins the list again). */
static void done_trick(WitchBoss *b)
{
    b->step++;
    begin(b, BOSS_HOVER);
}

static void glide(WitchBoss *b, float share)
{
    const float u = ease(share);
    b->pos = (Vec2){ b->from.x + (b->to.x - b->from.x) * u, b->from.y + (b->to.y - b->from.y) * u };
}

static void win_round(WitchBoss *b)
{
    b->round++;
    b->step = 0;
    b->hits = 0;
    if (b->round >= b->rounds) {
        b->round = b->rounds - 1;
        clear_shots(b);
        begin(b, BOSS_GLARE);
        b->to = (Vec2){ b->pos.x, b->floor_y - 60.0f };
        b->events |= BOSS_EVENT_DEFEATED;
        return;
    }
    begin(b, BOSS_RISE);
    b->to = (Vec2){ middle_of_ground(b) + 50.0f, hover_y(b) };
    b->events |= BOSS_EVENT_ROUND_WON | BOSS_EVENT_LAUGH;
}

static void perform(WitchBoss *b, Rect him)
{
    const float him_x = him.x + him.w / 2.0f;
    const float speed = speed_of(b);
    switch (b->move) {
    case BOSS_ENTER:
        glide(b, b->t / FINALE_ARRIVE_TIME);
        break;
    case BOSS_HOVER: {
        /* She drifts back and forth over the ground, watching him. */
        const float home = middle_of_ground(b) + sinf(b->clock * 0.7f) * BOSS_HOVER_SWAY;
        b->pos.x += clampf(home - b->pos.x, -60.0f * TICK_DT, 60.0f * TICK_DT);
        b->pos.y += clampf(hover_y(b) + sinf(b->clock * 2.3f) * 4.0f - b->pos.y, -90.0f * TICK_DT, 90.0f * TICK_DT);
        b->facing = him_x < b->pos.x ? -1 : 1;
        if (b->t >= BOSS_REST_TIME / speed) {
            next_trick(b, him_x);
        }
        break;
    }
    case BOSS_CAST:
        b->facing = him_x < b->pos.x ? -1 : 1;
        if (b->t >= BOSS_CAST_TIME / speed) {
            begin(b, BOSS_HURL);
            hurl(b, him_x);
        }
        break;
    case BOSS_HURL:
        if (b->t >= BOSS_HURL_TIME / speed) {
            if (--b->volley > 0) {
                b->facing = him_x < b->pos.x ? -1 : 1;
                begin(b, BOSS_HURL);
                hurl(b, him_x);
            } else {
                done_trick(b);
            }
        }
        break;
    case BOSS_AIM:
        glide(b, b->t / (BOSS_AIM_TIME / speed));
        if (b->t >= BOSS_AIM_TIME / speed) {
            begin(b, BOSS_SWOOP);
            b->to = (Vec2){ b->facing < 0 ? b->left + SIDE_MARGIN_PX : b->right - SIDE_MARGIN_PX, b->floor_y - 80.0f };
            b->events |= BOSS_EVENT_SWOOP;
        }
        break;
    case BOSS_SWOOP: {
        const float u = b->t / (BOSS_SWOOP_TIME / speed);
        const float low = b->floor_y - BOSS_SWOOP_SEAT;
        const float dive = u < 0.25f ? ease(u * 4.0f) : (u > 0.75f ? ease((1.0f - u) * 4.0f) : 1.0f);
        b->pos.x = b->from.x + (b->to.x - b->from.x) * clampf(u, 0.0f, 1.0f);
        b->pos.y = b->from.y + (low - b->from.y) * dive;
        if (u >= 1.0f) {
            done_trick(b);
        }
        break;
    }
    case BOSS_SHAKE:
        if (b->t >= SKULL_WARN_TIME + 0.4f) {
            done_trick(b);
        }
        break;
    case BOSS_SUMMON:
        if (b->t >= BOSS_SUMMON_TIME) {
            b->events |= BOSS_EVENT_SUMMON;
            done_trick(b);
        }
        break;
    case BOSS_SINKING:
        glide(b, b->t / BOSS_DIZZY_FALL_TIME);
        if (b->t >= BOSS_DIZZY_FALL_TIME) {
            begin(b, BOSS_DIZZY);
            b->events |= BOSS_EVENT_DIZZY;
        }
        break;
    case BOSS_DIZZY:
        b->dizzy_left -= TICK_DT;
        b->pos.y = b->floor_y - BOSS_DIZZY_SEAT + sinf(b->clock * 3.0f) * 2.0f;
        if (b->dizzy_left <= 0.0f) {
            b->step = 0;                    /* she shakes it off: the round's tricks again, the hits kept */
            begin(b, BOSS_HOVER);
            b->events |= BOSS_EVENT_LAUGH;
        }
        break;
    case BOSS_HURT:
        if (b->t >= BOSS_HURT_TIME) {
            if (b->hits >= BOSS_ROUND_HITS) {
                win_round(b);
            } else {
                begin(b, BOSS_DIZZY);
            }
        }
        break;
    case BOSS_RISE:
        glide(b, b->t / (BOSS_RISE_TIME * 0.6f));
        if (b->t >= BOSS_RISE_TIME) {
            begin(b, BOSS_HOVER);
        }
        break;
    case BOSS_GLARE:
        glide(b, b->t / 0.8f);
        b->facing = him_x < b->pos.x ? -1 : 1;
        break;
    case BOSS_FALL:
        glide(b, b->t / BOSS_FALL_TIME);
        if (b->t >= BOSS_FALL_TIME) {
            begin(b, BOSS_FALLEN);
            b->events |= BOSS_EVENT_FELL;
        }
        break;
    case BOSS_FALLEN:
        b->facing = him_x < b->pos.x ? -1 : 1;
        break;
    default: {                                      /* BOSS_FLEE: absent and gone never get here */
        const float u = clampf(b->t / FINALE_LEAVE_TIME, 0.0f, 1.0f);
        b->pos.x = b->from.x + (b->to.x - b->from.x) * u * u;
        b->pos.y = b->from.y + (b->to.y - b->from.y) * u * u - sinf(u * TAU_F) * 14.0f;
        if (u >= 1.0f) {
            begin(b, BOSS_GONE);
        }
        break;
    }
    }
}

static void move_shots(WitchBoss *b)
{
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        Hex *h = &b->hexes[i];
        if (!h->active) {
            continue;
        }
        h->age += TICK_DT;
        h->pos.x += h->vel.x * TICK_DT;
        h->pos.y += h->vel.y * TICK_DT;
        const float floor_at = b->floor_y - HEX_FLOOR_UP;
        if (!h->rolling && h->pos.y >= floor_at) {
            h->rolling = true;
            h->pos.y = floor_at;
            h->vel = (Vec2){ h->vel.x < 0.0f ? -HEX_SPEED * speed_of(b) : HEX_SPEED * speed_of(b), 0.0f };
        }
        if (h->pos.x < b->left - 8.0f || h->pos.x > b->right + 8.0f) {
            h->active = false;
            b->events |= BOSS_EVENT_HEX_BURST;
        }
    }
    for (int i = 0; i < MAX_BOSS_SKULLS; i++) {
        BossSkull *s = &b->skulls[i];
        if (!s->active) {
            continue;
        }
        if (s->warn > 0.0f) {
            s->warn -= TICK_DT;
            b->events |= s->warn <= 0.0f ? BOSS_EVENT_SKULL_FALL : 0;
            continue;
        }
        s->vy += SKULL_GRAVITY * TICK_DT;
        s->y += s->vy * TICK_DT;
        if (s->y + SKULL_SIZE / 2.0f >= b->floor_y) {
            s->y = b->floor_y - SKULL_SIZE / 2.0f;
            s->active = false;
            b->events |= BOSS_EVENT_SKULL_BREAK;
        }
    }
}

void witch_boss_update(WitchBoss *boss, Rect him)
{
    boss->events = 0;
    if (!witch_boss_present(boss)) {
        return;
    }
    boss->ward -= TICK_DT;
    bool thawed = false;
    if (freeze_tick(&boss->frozen, &thawed)) {
        move_shots(boss);                       /* what she has already thrown goes on */
        return;
    }
    boss->events |= thawed ? BOSS_EVENT_THAWED : 0u;
    boss->clock += TICK_DT;
    boss->t += TICK_DT;
    perform(boss, him);
    move_shots(boss);
}

/* May a blow or a shove pass between them? */
static bool engaged(const WitchBoss *b)
{
    return witch_boss_fighting(b) && b->move != BOSS_HURT && b->move != BOSS_RISE;
}

int witch_boss_strike(WitchBoss *boss, Rect area)
{
    if (!engaged(boss) || !rect_overlaps(area, witch_boss_rect(boss))) {
        return 0;
    }
    if (boss->move != BOSS_DIZZY) {
        if (boss->ward <= 0.0f) {
            boss->events |= BOSS_EVENT_SHIELD;
            boss->ward = BOSS_WARD_RING_TIME;
        }
        return 1;
    }
    boss->hits++;
    boss->frozen = 0.0f;
    begin(boss, BOSS_HURT);
    boss->events |= BOSS_EVENT_HIT;
    return 1;
}

int witch_boss_freeze(WitchBoss *boss, Rect area)
{
    if (!engaged(boss) || !rect_overlaps(area, witch_boss_rect(boss))) {
        return 0;
    }
    if (boss->move == BOSS_DIZZY) {
        return witch_boss_strike(boss, area);       /* the cold blade counts too */
    }
    if (!freeze_start(&boss->frozen)) {
        return 0;
    }
    boss->events |= BOSS_EVENT_FROZEN;
    return 1;
}

bool witch_boss_catches(WitchBoss *boss, Rect him, float *from_x)
{
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        Hex *h = &boss->hexes[i];
        if (h->active && rect_overlaps(him, witch_boss_hex_rect(h))) {
            h->active = false;
            *from_x = h->pos.x - h->vel.x;
            boss->events |= BOSS_EVENT_HEX_BURST;
            return true;
        }
    }
    for (int i = 0; i < MAX_BOSS_SKULLS; i++) {
        BossSkull *s = &boss->skulls[i];
        if (s->active && s->warn <= 0.0f && rect_overlaps(him, witch_boss_skull_rect(s))) {
            s->active = false;
            *from_x = s->x;
            boss->events |= BOSS_EVENT_SKULL_BREAK;
            return true;
        }
    }
    if (boss->frozen > 0.0f || !engaged(boss) || boss->move == BOSS_DIZZY) {
        return false;                               /* dizzy, or held: she can be walked up to */
    }
    const Rect area = boss->move == BOSS_SWOOP ? witch_boss_swoop_rect(boss) : witch_boss_rect(boss);
    if (!rect_overlaps(him, area)) {
        return false;
    }
    *from_x = boss->pos.x;
    return true;
}
