/*
 * tank.[ch] - The Sugar Plum Baron's Cannon Tank (see tank.h).
 */
#include "npc/tank.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

#define TANK_STREAM 0x7A9C0B05u
#define MUZZLE_UP   (TANK_HEIGHT - 6.0f)        /* the barrel's mouth above its feet */
#define MUZZLE_OUT  (TANK_WIDTH / 2.0f + 6.0f)  /* ...and out from its middle */
#define DEG2RAD     0.0174533f
#define STEP_PX     12.0f                       /* a clank of the tracks every this many px of travel */

int tank_phase(const Tank *tank)
{
    const int taken = TANK_HP - tank->hp;
    const int phase = 1 + taken / TANK_HITS_PER_PHASE;
    return phase > 3 ? 3 : phase;
}

static float centre_x(const Tank *tank)
{
    return tank->pos.x + TANK_WIDTH / 2.0f;
}

static float feet_y(const Tank *tank)
{
    return tank->pos.y + TANK_HEIGHT;
}

static void set_centre(Tank *tank, float x)
{
    tank->pos.x = clampf(x, tank->lo, tank->hi) - TANK_WIDTH / 2.0f;
}

bool tank_place(Tank *tank, const TileMap *map, uint32_t seed, int arena_first, int from_end_cols)
{
    memset(tank, 0, sizeof *tank);
    const int col = map->cols - from_end_cols;
    int row = 0;
    while (row < map->rows && tilemap_get(map, col, row) != TILE_GROUND) {
        row++;
    }
    if (col <= arena_first || row >= map->rows) {
        return false;
    }
    tank->present = true;
    tank->mode = TANK_ASLEEP;
    tank->facing = -1;
    tank->hp = TANK_HP;
    tank->lo = (float)((arena_first + TANK_MARGIN_COLS) * TILE_SIZE) + TANK_WIDTH / 2.0f;
    tank->hi = (float)((map->cols - TANK_MARGIN_COLS) * TILE_SIZE) - TANK_WIDTH / 2.0f;
    tank->pos = (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE - TANK_WIDTH / 2.0f, (float)(row * TILE_SIZE) - TANK_HEIGHT };
    rng_seed(&tank->rng, rng_hash(seed ^ TANK_STREAM));
    return true;
}

Rect tank_rect(const Tank *tank)
{
    return (Rect){ tank->pos.x, tank->pos.y, TANK_WIDTH, TANK_HEIGHT };
}

Rect tank_core_rect(const Tank *tank)
{
    /* The hatch sits on its back, the side away from the cannon, standing a little proud of the roof. */
    const float x = centre_x(tank) - (float)tank->facing * 8.0f - TANK_CORE_WIDTH / 2.0f;
    return (Rect){ x, tank->pos.y - 6.0f, TANK_CORE_WIDTH, TANK_CORE_HEIGHT };
}

Rect tank_shell_rect(const TankShell *shell)
{
    return (Rect){ shell->pos.x - TANK_SHELL_SIZE / 2.0f, shell->pos.y - TANK_SHELL_SIZE / 2.0f, TANK_SHELL_SIZE, TANK_SHELL_SIZE };
}

Rect tank_burst_rect(const TankShell *shell)
{
    return (Rect){ shell->pos.x - TANK_SHELL_BURST_WIDTH / 2.0f, shell->pos.y - TANK_SHELL_BURST_HEIGHT, TANK_SHELL_BURST_WIDTH, TANK_SHELL_BURST_HEIGHT };
}

bool tank_exposed(const Tank *tank)
{
    return tank->mode == TANK_VENTING;
}

bool tank_defeated(const Tank *tank)
{
    return tank->mode == TANK_WRECKED;
}

int tank_shells_flying(const Tank *tank)
{
    int count = 0;
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        count += tank->shells[i].active && !tank->shells[i].bursting ? 1 : 0;
    }
    return count;
}

void tank_wake(Tank *tank)
{
    if (tank->present && tank->mode == TANK_ASLEEP) {
        tank->mode = TANK_LOBBING;
        tank->timer = 0.0f;
        tank->gap = TANK_WAKE_TIME;
        tank->volley_left = TANK_VOLLEY_BASE + 1;
        tank->events |= TANK_EVENT_WOKE;
    }
}

/* ---- Shells ------------------------------------------------------------------------------ */

static void fire_shell(Tank *tank, Vec2 vel)
{
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        TankShell *shell = &tank->shells[i];
        if (!shell->active) {
            *shell = (TankShell){ .active = true,
                                  .pos = { centre_x(tank) + (float)tank->facing * MUZZLE_OUT, feet_y(tank) - MUZZLE_UP },
                                  .vel = vel };
            tank->events |= TANK_EVENT_LOB;
            return;
        }
    }
}

/* A lobbed shell that comes down on `target_x` on the floor after TANK_LOB_FLIGHT. */
static void lob_at(Tank *tank, float target_x)
{
    const float landing = target_x + rng_float(&tank->rng, -TANK_LOB_SCATTER_PX, TANK_LOB_SCATTER_PX);
    const float from_x = centre_x(tank) + (float)tank->facing * MUZZLE_OUT;
    const float from_y = feet_y(tank) - MUZZLE_UP;
    const float t = TANK_LOB_FLIGHT;
    fire_shell(tank, (Vec2){ (landing - from_x) / t, (feet_y(tank) - from_y - 0.5f * TANK_SHELL_GRAVITY * t * t) / t });
}

static float lob_gap(int phase)
{
    return phase == 1 ? TANK_LOB_GAP_P1 : (phase == 2 ? TANK_LOB_GAP_P2 : TANK_LOB_GAP_P3);
}

static void update_shell(TankShell *shell, const TileMap *map)
{
    shell->events = 0;
    shell->age += TICK_DT;
    if (shell->bursting) {
        shell->active = shell->age < TANK_SHELL_BURST_TIME;
        return;
    }
    shell->vel.y += TANK_SHELL_GRAVITY * TICK_DT;
    shell->pos.x += shell->vel.x * TICK_DT;
    shell->pos.y += shell->vel.y * TICK_DT;
    if (tilemap_rect_is_blocked(map, tank_shell_rect(shell))) {
        shell->bursting = true;                         /* it bursts where it met the street, a wall or the roof */
        shell->age = 0.0f;
        shell->events |= TANK_SHELL_EVENT_BURST;
    } else if (shell->age > 4.0f) {
        shell->active = false;
    }
}

/* ---- The pattern ------------------------------------------------------------------------- */

static void enter(Tank *tank, TankMode mode)
{
    tank->mode = mode;
    tank->timer = 0.0f;
}

static void face(Tank *tank, float target_x)
{
    tank->facing = target_x < centre_x(tank) ? -1 : 1;
}

/* The next attack, by phase and round. */
static void begin_attack(Tank *tank, float target_x)
{
    const int phase = tank_phase(tank);
    face(tank, target_x);
    const bool charge = phase >= 2 && tank->round % 2 == 1;
    tank->round++;
    if (charge) {
        tank->charge_dir = tank->facing;
        enter(tank, TANK_BACKING);
    } else if (phase == 3) {
        enter(tank, TANK_SWEEPING);
        tank->gap = 0.3f;
    } else {
        enter(tank, TANK_LOBBING);
        tank->gap = 0.5f;
        tank->volley_left = TANK_VOLLEY_BASE + phase;
    }
}

static void open_core(Tank *tank)
{
    enter(tank, TANK_VENTING);
    tank->gap = TANK_P3_VENT_LOB_GAP;
    tank->events |= TANK_EVENT_VENT;
}

static void step_sound(Tank *tank, float before)
{
    if (floorf(before / STEP_PX) != floorf(tank->pos.x / STEP_PX)) {
        tank->events |= TANK_EVENT_STEP;
    }
}

static void update_fight(Tank *tank, float target_x)
{
    tank->timer += TICK_DT;
    const float before = tank->pos.x;
    switch (tank->mode) {
    case TANK_LOBBING:
        face(tank, target_x);
        tank->gap -= TICK_DT;
        if (tank->gap <= 0.0f && tank->volley_left > 0) {
            lob_at(tank, target_x);
            tank->volley_left--;
            tank->gap = lob_gap(tank_phase(tank));
        } else if (tank->volley_left == 0 && tank->gap <= 0.0f) {
            open_core(tank);
        }
        break;
    case TANK_SWEEPING: {
        tank->gap -= TICK_DT;
        if (tank->gap <= 0.0f && tank->timer < TANK_SWEEP_TIME) {
            const float t = clampf(tank->timer / TANK_SWEEP_TIME, 0.0f, 1.0f);
            const float angle = (TANK_SWEEP_FROM_DEG + (TANK_SWEEP_TO_DEG - TANK_SWEEP_FROM_DEG) * t) * DEG2RAD;
            fire_shell(tank, (Vec2){ (float)tank->facing * cosf(angle) * TANK_SWEEP_SPEED, -sinf(angle) * TANK_SWEEP_SPEED });
            tank->gap = TANK_SWEEP_GAP;
        } else if (tank->timer >= TANK_SWEEP_TIME + 0.4f) {
            open_core(tank);
        }
        break;
    }
    case TANK_BACKING:
        set_centre(tank, centre_x(tank) - (float)tank->charge_dir * TANK_BACKUP_SPEED * TICK_DT);
        step_sound(tank, before);
        if (tank->timer >= TANK_BACKUP_TIME) {
            enter(tank, TANK_CHARGING);
            tank->events |= TANK_EVENT_CHARGE;
        }
        break;
    case TANK_CHARGING:
        tank->facing = tank->charge_dir;
        set_centre(tank, centre_x(tank) + (float)tank->charge_dir * TANK_CHARGE_SPEED * TICK_DT);
        step_sound(tank, before);
        if ((tank->charge_dir < 0 && centre_x(tank) <= tank->lo) || (tank->charge_dir > 0 && centre_x(tank) >= tank->hi)) {
            tank->events |= TANK_EVENT_CRASH;
            open_core(tank);
        }
        break;
    case TANK_VENTING:
        if (tank_phase(tank) == 3) {
            tank->gap -= TICK_DT;
            if (tank->gap <= 0.0f) {
                face(tank, target_x);
                lob_at(tank, target_x);
                tank->gap = TANK_P3_VENT_LOB_GAP;
            }
        }
        if (tank->timer >= TANK_EXPOSED_TIME) {
            enter(tank, TANK_RECOVERING);
        }
        break;
    case TANK_RECOVERING:
    default: {                      /* (update_fight is only called in the fighting modes: ASLEEP, DYING and WRECKED never get here) */
        const float away = centre_x(tank) < target_x ? -1.0f : 1.0f;        /* it backs off from him, then turns to the next attack */
        set_centre(tank, centre_x(tank) + away * TANK_WALK_SPEED * TICK_DT);
        step_sound(tank, before);
        if (tank->timer >= TANK_RECOVER_TIME) {
            begin_attack(tank, target_x);
        }
        break;
    }
    }
}

void tank_update(Tank *tank, const TileMap *map, float target_x)
{
    tank->events = 0;
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        if (tank->shells[i].active) {
            update_shell(&tank->shells[i], map);
        }
    }
    if (!tank->present || tank->mode == TANK_ASLEEP || tank->mode == TANK_WRECKED) {
        return;                                 /* (a wreck is the tank as it died: nothing about it changes) */
    }
    tank->flash = maxf(tank->flash - TICK_DT, 0.0f);
    if (tank->mode == TANK_DYING) {
        tank->timer += TICK_DT;
        if (tank->timer >= TANK_DEATH_TIME) {
            tank->mode = TANK_WRECKED;
            tank->events |= TANK_EVENT_WRECKED;
        }
        return;
    }
    bool thawed = false;
    if (freeze_tick(&tank->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        tank->events |= TANK_EVENT_THAWED;
    }
    update_fight(tank, target_x);
}

/* ---- Blows and touch --------------------------------------------------------------------- */

int tank_strike(Tank *tank, Rect area)
{
    const bool fighting = tank->present && tank->mode != TANK_ASLEEP && tank->mode != TANK_DYING && tank->mode != TANK_WRECKED;
    if (!fighting) {
        return 0;
    }
    if (tank_exposed(tank) && tank->flash <= 0.0f && rect_overlaps(tank_core_rect(tank), area)) {
        const int before = tank_phase(tank);
        tank->hp--;
        tank->flash = TANK_HIT_FLASH;
        tank->frozen = 0.0f;
        tank->events |= TANK_EVENT_HIT;
        if (tank->hp <= 0) {
            enter(tank, TANK_DYING);
            tank->events |= TANK_EVENT_BOOM;
        } else {
            enter(tank, TANK_RECOVERING);
            tank->events |= tank_phase(tank) != before ? TANK_EVENT_PHASE : 0u;
        }
        return 2;
    }
    if (rect_overlaps(tank_rect(tank), area) || rect_overlaps(tank_core_rect(tank), area)) {       /* armour, or the lid of the shut core */
        tank->events |= TANK_EVENT_CLANG;
        return 1;
    }
    return 0;
}

bool tank_freeze(Tank *tank, Rect area)
{
    const bool fighting = tank->present && tank->mode != TANK_ASLEEP && tank->mode != TANK_DYING && tank->mode != TANK_WRECKED;
    if (fighting && rect_overlaps(tank_rect(tank), area) && freeze_start(&tank->frozen)) {
        tank->events |= TANK_EVENT_FROZEN;
        return true;
    }
    return false;
}

bool tank_touching(const Tank *tank, Rect body)
{
    const bool fighting = tank->present && tank->mode != TANK_ASLEEP && tank->mode != TANK_DYING && tank->mode != TANK_WRECKED;
    return fighting && tank->frozen <= 0.0f && rect_overlaps(tank_rect(tank), body);
}

bool tank_shell_touching(const Tank *tank, Rect body)
{
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        const TankShell *shell = &tank->shells[i];
        if (shell->active && rect_overlaps(shell->bursting ? tank_burst_rect(shell) : tank_shell_rect(shell), body)) {
            return true;
        }
    }
    return false;
}
