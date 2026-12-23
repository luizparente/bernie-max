/*
 * clock_machines.c - See clock_machines.h.
 */
#include "world/clock_machines.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

#define TAU_F 6.2831853f

void clock_machines_clear(ClockMachineField *machines)
{
    if (machines != NULL) {
        memset(machines, 0, sizeof *machines);
    }
}

bool clock_machines_add(ClockMachineField *machines, ClockMachine machine)
{
    if (machines == NULL || machine.kind < 0 || machine.kind >= CMACH_KIND_COUNT) {
        return false;
    }
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        if (!machines->items[i].active) {
            machine.active = true;
            machines->items[i] = machine;
            return true;
        }
    }
    return false;
}

bool clock_in_ring(Rect box, Vec2 centre, float radius)
{
    const float dx = clampf(centre.x, box.x, box.x + box.w) - centre.x;
    const float dy = clampf(centre.y, box.y, box.y + box.h) - centre.y;
    return radius > 0.0f && dx * dx + dy * dy <= radius * radius;
}

float clock_gear_turn(const ClockMachine *gear)
{
    if (gear->rocks) {
        return CLOCK_GEAR_SWAY * sinf(gear->clock * CLOCK_GEAR_SWAY_RATE * (gear->dir < 0 ? -1.0f : 1.0f) + gear->phase * TAU_F);
    }
    return (gear->dir < 0 ? -1.0f : 1.0f) * gear->clock * CLOCK_GEAR_RIM_SPEED / gear->size + gear->phase * TAU_F;
}

float clock_pendulum_angle(const ClockMachine *pendulum, float back)
{
    return CLOCK_PENDULUM_SWING * sinf(TAU_F * ((pendulum->clock - back) / CLOCK_PENDULUM_PERIOD + pendulum->phase));
}

Vec2 clock_pendulum_bob(const ClockMachine *pendulum)
{
    const float a = clock_pendulum_angle(pendulum, 0.0f);
    return (Vec2){ pendulum->x + sinf(a) * pendulum->size, pendulum->y + cosf(a) * pendulum->size };
}

float clock_hand_angle(const ClockMachine *hand)
{
    return hand->phase * TAU_F + hand->clock * (hand->dir != 0 ? CLOCK_HAND_SWEEP / 3.0f : CLOCK_HAND_SWEEP);
}

static float beat_of(const ClockMachine *machine, float beat)
{
    return fmodf(machine->clock + machine->phase * beat, beat);
}

int clock_pawl_state(const ClockMachine *pawl)
{
    const float t = beat_of(pawl, CLOCK_PAWL_BEAT);
    return t < CLOCK_PAWL_WARN_AT ? 0 : (t < CLOCK_PAWL_SNAP_AT ? 1 : 2);
}

float clock_weight_drop(const ClockMachine *weight)
{
    const float t = beat_of(weight, CLOCK_WEIGHT_BEAT);
    if (t < CLOCK_WEIGHT_HAUL) {
        return 1.0f - t / CLOCK_WEIGHT_HAUL;
    }
    const float u = (t - CLOCK_WEIGHT_HAUL) / (CLOCK_WEIGHT_BEAT - CLOCK_WEIGHT_HAUL);
    return u * u;
}

Vec2 clock_deck(const ClockMachine *platform)
{
    switch (platform->kind) {
    case CMACH_RAIL:
        return (Vec2){ platform->x + sinf(platform->clock * CLOCK_RAIL_RATE + platform->phase * TAU_F) * CLOCK_RAIL_RUN - platform->size / 2.0f, platform->y };
    case CMACH_LIFT:
        return (Vec2){ platform->x - platform->size / 2.0f, platform->y + sinf(platform->clock * CLOCK_LIFT_RATE + platform->phase * TAU_F) * CLOCK_LIFT_RISE };
    default:
        return (Vec2){ platform->x + sinf(platform->clock * CLOCK_RACK_RATE + platform->phase * TAU_F) * CLOCK_RACK_SLIDE, platform->y };
    }
}

static float gear_ledge_half(const ClockMachine *gear)
{
    return gear->size * CLOCK_GEAR_LEDGE_SHARE + CLOCK_GEAR_LEDGE_EXTRA;
}

int clock_machine_footholds(const ClockMachine *machine, Rect out[CLOCK_HAND_STEPS])
{
    switch (machine->kind) {
    case CMACH_GEAR: {
        if (machine->bare) {
            return 0;
        }
        const float turn = clock_gear_turn(machine);
        const float out_at = machine->size + CLOCK_GEAR_LEDGE_UP;
        const float half = gear_ledge_half(machine);
        out[0] = (Rect){ machine->x + sinf(turn) * out_at - half, machine->y - cosf(turn) * out_at, 2.0f * half, MOVER_THICK };
        return 1;
    }
    case CMACH_PENDULUM: {
        if (machine->dir == 0) {
            return 0;
        }
        const Vec2 bob = clock_pendulum_bob(machine);
        out[0] = (Rect){ bob.x - CLOCK_PENDULUM_BOB - 2.0f, bob.y - CLOCK_PENDULUM_BOB - 4.0f, 2.0f * CLOCK_PENDULUM_BOB + 4.0f, MOVER_THICK };
        return 1;
    }
    case CMACH_RAIL:
    case CMACH_LIFT:
    case CMACH_RACK: {
        const Vec2 deck = clock_deck(machine);
        out[0] = (Rect){ deck.x, deck.y, machine->size, MOVER_THICK };
        return 1;
    }
    case CMACH_HAND: {
        const float a = clock_hand_angle(machine);
        for (int k = 0; k < CLOCK_HAND_STEPS; k++) {
            const float along = machine->size * (CLOCK_HAND_STEP_FIRST + CLOCK_HAND_STEP_APART * (float)k);
            out[k] = (Rect){ machine->x + sinf(a) * along - CLOCK_HAND_STEP_PX / 2.0f, machine->y - cosf(a) * along - 4.0f, CLOCK_HAND_STEP_PX, MOVER_THICK };
        }
        return CLOCK_HAND_STEPS;
    }
    default:
        return 0;
    }
}

/* The box the footholds of `machine` ever visit: what the generator keeps clear of tiles (movers_clear_paths). */
static Rect travel_of(const ClockMachine *machine)
{
    float x0 = machine->x;
    float x1 = machine->x;
    float y0 = machine->y;
    float y1 = machine->y;
    switch (machine->kind) {
    case CMACH_GEAR: {
        const float out_at = machine->size + CLOCK_GEAR_LEDGE_UP;
        const float half = gear_ledge_half(machine);
        const float swing = machine->rocks ? sinf(CLOCK_GEAR_SWAY) * out_at : out_at;
        x0 -= swing + half;
        x1 += swing + half;
        y0 -= out_at;
        y1 = machine->y + (machine->rocks ? -cosf(CLOCK_GEAR_SWAY) : 1.0f) * out_at;
        break;
    }
    case CMACH_PENDULUM: {
        const float reach = sinf(CLOCK_PENDULUM_SWING) * machine->size + CLOCK_PENDULUM_BOB + 2.0f;
        x0 -= reach;
        x1 += reach;
        y0 += cosf(CLOCK_PENDULUM_SWING) * machine->size - CLOCK_PENDULUM_BOB - 4.0f;
        y1 += machine->size - CLOCK_PENDULUM_BOB - 4.0f;
        break;
    }
    case CMACH_RAIL:
        x0 -= CLOCK_RAIL_RUN + machine->size / 2.0f;
        x1 += CLOCK_RAIL_RUN + machine->size / 2.0f;
        break;
    case CMACH_LIFT:
        x0 -= machine->size / 2.0f;
        x1 += machine->size / 2.0f;
        y0 -= CLOCK_LIFT_RISE;
        y1 += CLOCK_LIFT_RISE;
        break;
    case CMACH_RACK:
        x0 -= CLOCK_RACK_SLIDE;
        x1 += machine->size + CLOCK_RACK_SLIDE;
        break;
    default: {                  /* a hand's: the whole circle of its farthest foothold */
        const float along = machine->size * (CLOCK_HAND_STEP_FIRST + CLOCK_HAND_STEP_APART * (float)(CLOCK_HAND_STEPS - 1));
        x0 -= along + CLOCK_HAND_STEP_PX / 2.0f;
        x1 += along + CLOCK_HAND_STEP_PX / 2.0f;
        y0 -= along + 4.0f;
        y1 += along - 4.0f;
        break;
    }
    }
    return (Rect){ x0, y0, x1 - x0, y1 - y0 };
}

void clock_machines_attach(ClockMachineField *machines, MoverField *movers)
{
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        ClockMachine *machine = &machines->items[i];
        Rect at[CLOCK_HAND_STEPS];
        const int count = machine->active ? clock_machine_footholds(machine, at) : 0;
        machine->footholds = 0;
        for (int k = 0; k < count; k++) {
            const Rect travel = travel_of(machine);
            if (!movers_add(movers, MOVER_DRIVEN, (Vec2){ travel.x, travel.y }, (Vec2){ travel.x + travel.w - at[k].w, travel.y + travel.h }, at[k].w, 0.0f)) {
                break;
            }
            const int slot = movers_count(movers) - 1;      /* (the movers are only ever added to, so the last one is this) */
            machine->mover = k == 0 ? slot : machine->mover;
            movers->items[slot].pos = (Vec2){ at[k].x, at[k].y };
            machine->footholds++;
        }
    }
}

static void note_events(ClockMachine *machine, float before)
{
    ClockMachine was = *machine;
    was.clock = before;
    if (machine->kind == CMACH_PENDULUM) {
        machine->events |= (clock_pendulum_angle(&was, 0.0f) < 0.0f) != (clock_pendulum_angle(machine, 0.0f) < 0.0f) ? CMACH_EVENT_TICK : 0;
    } else if (machine->kind == CMACH_PAWL) {
        const int now = clock_pawl_state(machine);
        if (now != clock_pawl_state(&was)) {
            machine->events |= now == 1 ? CMACH_EVENT_WARN : (now == 2 ? CMACH_EVENT_SNAP : 0);
        }
    } else if (machine->kind == CMACH_WEIGHT) {
        const float then = beat_of(&was, CLOCK_WEIGHT_BEAT);
        const float now = beat_of(machine, CLOCK_WEIGHT_BEAT);
        machine->events |= then < CLOCK_WEIGHT_HAUL && now >= CLOCK_WEIGHT_HAUL ? CMACH_EVENT_DROP : 0;
        machine->events |= now < then ? CMACH_EVENT_THUD : 0;
    }
}

static Rect weight_box(const ClockMachine *weight)
{
    const float y = weight->y + CLOCK_WEIGHT_HANG + clock_weight_drop(weight) * weight->size;
    return (Rect){ weight->x - 8.0f, y - 9.0f, 16.0f, 21.0f };
}

static Rect pawl_box(const ClockMachine *pawl)
{
    return (Rect){ pawl->x - 6.0f, pawl->y - 18.0f, 24.0f, 18.0f };
}

/* Is the ring on any part of it that moves? (A drum of spikes never moves: time is nothing to it, and it pricks as ever.) */
static bool caught(const ClockMachine *machine, Vec2 at, float radius)
{
    Rect ledge[CLOCK_HAND_STEPS];
    const int count = clock_machine_footholds(machine, ledge);
    for (int k = 0; k < count; k++) {
        if (clock_in_ring(ledge[k], at, radius)) {
            return true;
        }
    }
    switch (machine->kind) {
    case CMACH_GEAR:
        return radius > 0.0f && clock_in_ring((Rect){ machine->x, machine->y, 0.0f, 0.0f }, at, radius + machine->size);
    case CMACH_PENDULUM: {
        const Vec2 bob = clock_pendulum_bob(machine);
        return clock_in_ring((Rect){ bob.x - CLOCK_PENDULUM_BOB, bob.y - CLOCK_PENDULUM_BOB, 2.0f * CLOCK_PENDULUM_BOB, 2.0f * CLOCK_PENDULUM_BOB }, at, radius);
    }
    case CMACH_WEIGHT:
        return clock_in_ring(weight_box(machine), at, radius);
    case CMACH_PAWL:
        return clock_in_ring(pawl_box(machine), at, radius);
    default:
        return false;
    }
}

void clock_machines_update(ClockMachineField *machines, MoverField *movers, Vec2 stop_at, float stop_radius)
{
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        ClockMachine *machine = &machines->items[i];
        machine->events = 0;
        if (!machine->active) {
            continue;
        }
        Rect at[CLOCK_HAND_STEPS];
        const int count = clock_machine_footholds(machine, at);
        machine->stopped = caught(machine, stop_at, stop_radius);
        if (!machine->halted && !machine->stopped) {
            const float before = machine->clock;
            machine->clock += TICK_DT;
            note_events(machine, before);
        }
        (void)clock_machine_footholds(machine, at);
        for (int k = 0; k < machine->footholds && k < count; k++) {
            Mover *mover = &movers->items[machine->mover + k];
            mover->delta = (Vec2){ at[k].x - mover->pos.x, at[k].y - mover->pos.y };
            mover->pos = (Vec2){ at[k].x, at[k].y };
        }
    }
}

/* Does the rect touch the disc? */
static bool touches_disc(Rect body, float cx, float cy, float radius)
{
    const float x = clampf(cx, body.x, body.x + body.w) - cx;
    const float y = clampf(cy, body.y, body.y + body.h) - cy;
    return x * x + y * y < radius * radius;
}

bool clock_machine_hurts(const ClockMachine *machine, Rect body)
{
    if (machine->stopped) {             /* stopped in time it does nothing to him, as a halted wheel or a frozen creature does nothing */
        return false;
    }
    switch (machine->kind) {
    case CMACH_PENDULUM: {
        const Vec2 bob = clock_pendulum_bob(machine);
        return machine->dir == 0 && touches_disc(body, bob.x, bob.y, CLOCK_PENDULUM_BOB - 1.0f);
    }
    case CMACH_GEAR: {          /* the teeth of a floor wheel or a pit's; a high one is behind him, on the wall. Someone on its ledge (or above it) is clear of them */
        if (machine->harmless || machine->halted || (!machine->bare && !machine->rocks)) {
            return false;
        }
        Rect ledge[CLOCK_HAND_STEPS];
        if (clock_machine_footholds(machine, ledge) > 0 && body.y + body.h <= ledge[0].y + 3.0f && body.x + body.w > ledge[0].x && body.x < ledge[0].x + ledge[0].w) {
            return false;
        }
        return touches_disc(body, machine->x, machine->y, machine->size - 1.5f);
    }
    case CMACH_PAWL:
        return clock_pawl_state(machine) == 2 && rect_overlaps(body, pawl_box(machine));
    case CMACH_WEIGHT:
        return rect_overlaps(body, weight_box(machine));
    case CMACH_SPIKES:
        return machine->y <= (float)(SCREEN_H - TILE_SIZE) && rect_overlaps(body, (Rect){ machine->x - machine->size / 2.0f, machine->y - CLOCK_SPIKE_HEIGHT, machine->size, CLOCK_SPIKE_HEIGHT });
    default:
        return false;
    }
}
