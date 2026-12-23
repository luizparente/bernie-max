/*
 * reach.[ch] - See reach.h.
 */
#include "reach.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/physics.h"

#define TOUCH_PX 4                      /* what he has passed through is remembered in cells this wide */
#define SAMPLE_TICKS 6
#define SAMPLES 420                     /* 42 s of every platform's travel */
#define FLIGHT_TICKS 130
#define SAME_PX 3.0f                    /* two positions this close are one, to land on... */
#define APART_PX 12.0f                  /* ...and to take off from, this far apart is enough */
#define STEER_AT 20                     /* the tick the stick may change */

typedef struct Explorer {
    TileMap map;
    MoverField movers;
    const Level *level;
    Vec2 at[MAX_MOVERS][SAMPLES];       /* where each platform is, through its travel (each place once) */
    int places[MAX_MOVERS];
    Rect bounds[MAX_MOVERS];            /* all of its travel */
    bool live[MAX_MOVERS];
    bool boarded[MAX_MOVERS];
    uint8_t *stood;                     /* cols x rows: he can stand with his feet on top of this tile */
    uint8_t *touched;                   /* (cols * 4) x (rows * 4) cells */
    int *queue;
    int head, tail, capacity;
} Explorer;

static int most(int a, int b)
{
    return a > b ? a : b;
}

static int least(int a, int b)
{
    return a < b ? a : b;
}

static bool stands(const Explorer *e, int col, int row)
{
    return col >= 0 && col < e->map.cols && row >= 1 && row < e->map.rows && tilemap_is_support(&e->map, col, row);
}

static bool clear_at(const Explorer *e, float x, float feet)
{
    return !tilemap_rect_is_blocked(&e->map, (Rect){ x, feet - PLAYER_HEIGHT, PLAYER_WIDTH, PLAYER_HEIGHT - 0.1f });
}

static void reach_spot(Explorer *e, int col, int row)
{
    if (stands(e, col, row) && !e->stood[row * e->map.cols + col]) {
        e->stood[row * e->map.cols + col] = 1;
        e->queue[e->tail++] = row * e->map.cols + col;
    }
}

static void reach_mover(Explorer *e, int index)
{
    if (!e->boarded[index]) {
        e->boarded[index] = true;
        e->queue[e->tail++] = -1 - index;
    }
}

static void touch(Explorer *e, const Body *body)
{
    const int cols = e->map.cols * TILE_SIZE / TOUCH_PX, rows = e->map.rows * TILE_SIZE / TOUCH_PX;
    const int c0 = most((int)(body->pos.x / TOUCH_PX), 0), c1 = least((int)((body->pos.x + body->size.x) / TOUCH_PX), cols - 1);
    const int r0 = most((int)(body->pos.y / TOUCH_PX), 0), r1 = least((int)((body->pos.y + body->size.y) / TOUCH_PX), rows - 1);
    for (int r = r0; r <= r1; r++) {
        memset(e->touched + r * cols + c0, 1, (size_t)most(c1 - c0 + 1, 0));
    }
}

/* One flight from (x, feet): the take-off, and a stick held one way and then another. Marks what it lands on. */
static void fly(Explorer *e, float x, float feet, float vx, float vy, int first, int then)
{
    Body body = { .pos = { x, feet - PLAYER_HEIGHT }, .size = { PLAYER_WIDTH, PLAYER_HEIGHT }, .vel = { vx, vy } };
    for (int t = 0; t < FLIGHT_TICKS; t++) {
        const int dir = t < STEER_AT ? first : then;
        const float target = (float)dir * PLAYER_MAX_SPEED;
        const float rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
        body.vel.x += body.vel.x < target ? fminf(rate * TICK_DT, target - body.vel.x) : -fminf(rate * TICK_DT, body.vel.x - target);
        body.vel.y = fminf(body.vel.y + GRAVITY * TICK_DT / 2.0f, PLAYER_MAX_FALL_SPEED);
        const float before = body.pos.y + body.size.y;
        const Contacts hit = physics_move(&e->map, &body, TICK_DT);
        body.vel.y = fminf(body.vel.y + GRAVITY * TICK_DT / 2.0f, PLAYER_MAX_FALL_SPEED);
        const float after = body.pos.y + body.size.y;
        touch(e, &body);
        if (body.vel.y > 0.0f) {
            for (int m = 0; m < MAX_MOVERS; m++) {
                const Rect travel = e->bounds[m];
                if (!e->live[m] || before > travel.y + travel.h + 1.0f || after < travel.y || body.pos.x + body.size.x <= travel.x || body.pos.x >= travel.x + travel.w) {
                    continue;
                }
                const float width = e->movers.items[m].width;
                for (int i = 0; i < e->places[m]; i++) {
                    const Vec2 p = e->at[m][i];
                    if (before <= p.y + 1.0f && after >= p.y && body.pos.x + body.size.x > p.x && body.pos.x < p.x + width) {
                        reach_mover(e, m);
                        return;
                    }
                }
            }
        }
        if (hit.bottom) {
            const int row = (int)((after + 0.5f) / TILE_SIZE);
            for (int col = (int)(body.pos.x / TILE_SIZE); col <= (int)((body.pos.x + body.size.x - 0.01f) / TILE_SIZE); col++) {
                reach_spot(e, col, row);
            }
            return;
        }
        if (body.pos.y > tilemap_pixel_height(&e->map)) {
            return;
        }
    }
}

/* Everything he can do from standing (or hanging) at (x, feet). */
static void from(Explorer *e, float x, float feet, float jump_scale)
{
    if (!clear_at(e, x, feet)) {
        return;
    }
    for (int up = 0; up < 2; up++) {
        for (int run = -1; run <= 1; run++) {
            for (int first = -1; first <= 1; first++) {
                for (int then = -1; then <= 1; then++) {
                    fly(e, x, feet, (float)run * PLAYER_MAX_SPEED, up ? 0.0f : -PLAYER_JUMP_SPEED * jump_scale, first, then);
                }
            }
        }
    }
}

static void stand_on_tile(Explorer *e, int col, int row)
{
    const float feet = (float)(row * TILE_SIZE);
    const float left = (float)(col * TILE_SIZE);
    Body here = { .pos = { left + 2.0f, feet - PLAYER_HEIGHT }, .size = { PLAYER_WIDTH, PLAYER_HEIGHT } };
    if (clear_at(e, here.pos.x, feet)) {
        touch(e, &here);
        for (int dir = -1; dir <= 1; dir += 2) {                        /* walking on */
            if (clear_at(e, left + 2.0f + (float)(dir * TILE_SIZE), feet)) {
                reach_spot(e, col + dir, row);
            }
        }
        WarpField all = e->level->workshop.warps;                       /* a pipe or a mail tube's mouth... */
        if (e->level->halls.present && e->level->halls.loft_in.y > 0.0f) {
            (void)warps_add(&all, e->level->halls.loft_in, e->level->halls.loft_out, true);      /* ...and the hidden mirror, once it shows */
        }
        const Warp *warps = all.items;
        for (int i = 0; i < MAX_WARPS; i++) {
            if (warps[i].active && fabsf(warps[i].in.y - feet) < 1.0f + 2.0f * TILE_SIZE && fabsf(warps[i].in.x - (left + 8.0f)) <= 16.0f) {
                const int out_row = (int)(warps[i].out.y / TILE_SIZE);
                const int out_col = (int)(warps[i].out.x / TILE_SIZE);
                for (int r = out_row - 3; r <= out_row + 1; r++) {          /* out of a mouth in the floor, or up on top of a pipe */
                    reach_spot(e, out_col - 1, r);
                    reach_spot(e, out_col, r);
                }
            }
        }
    }
    static const float k_at[3] = { -9.0f, 2.0f, 13.0f };              /* from either edge and the middle */
    for (int i = 0; i < 3; i++) {
        from(e, left + k_at[i], feet, 1.0f);
    }
    for (int dc = -1; dc <= 1; dc++) {                                  /* a ladder within reach: up it, and off at any height */
        int r = row - 1;
        while (r >= 0 && r > row - 3 && tilemap_get(&e->map, col + dc, r) != TILE_LADDER) {
            r--;
        }
        for (; r >= 0 && tilemap_get(&e->map, col + dc, r) == TILE_LADDER; r--) {
            const float x = (float)((col + dc) * TILE_SIZE) + 2.0f;
            from(e, x, (float)((r + 1) * TILE_SIZE), PLAYER_CLIMB_JUMP_SCALE);    /* (at the top his feet are at the foot of its highest tile: the ledge is level with that) */
        }
    }
}

static void ride(Explorer *e, int index)
{
    const float width = e->movers.items[index].width;
    Vec2 last = { -1000.0f, -1000.0f };
    for (int i = 0; i < e->places[index]; i++) {
        const Vec2 p = e->at[index][i];
        Body here = { .pos = { p.x, p.y - PLAYER_HEIGHT }, .size = { width, PLAYER_HEIGHT } };
        touch(e, &here);
        if (fabsf(p.x - last.x) < APART_PX && fabsf(p.y - last.y) < APART_PX) {
            continue;
        }
        last = p;
        from(e, p.x - 6.0f, p.y, 1.0f);
        from(e, p.x + width / 2.0f - PLAYER_WIDTH / 2.0f, p.y, 1.0f);
        from(e, p.x + width - 6.0f, p.y, 1.0f);
    }
}

static void remember(Explorer *e, int m)
{
    const Vec2 p = e->movers.items[m].pos;
    for (int i = 0; i < e->places[m]; i++) {
        if (fabsf(e->at[m][i].x - p.x) < SAME_PX && fabsf(e->at[m][i].y - p.y) < SAME_PX) {
            return;
        }
    }
    const float width = e->movers.items[m].width;
    Rect *travel = &e->bounds[m];
    if (e->places[m] == 0) {
        *travel = (Rect){ p.x, p.y, width, 0.0f };
    } else {
        const float right = fmaxf(travel->x + travel->w, p.x + width), bottom = fmaxf(travel->y + travel->h, p.y);
        travel->x = fminf(travel->x, p.x);
        travel->y = fminf(travel->y, p.y);
        travel->w = right - travel->x;
        travel->h = bottom - travel->y;
    }
    e->at[m][e->places[m]++] = p;
}

static void sample_movers(Explorer *e, const Level *level)
{
    e->movers = level->hotsprings.present ? level->hotsprings.movers : level->workshop.movers;
    ClockMachineField machines = level->clocktower.machines;
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        machines.items[i].halted = false;                               /* every lever thrown and every key wound */
    }
    for (int m = 0; m < MAX_MOVERS; m++) {
        e->live[m] = e->movers.items[m].active;
    }
    for (int s = 0; s < SAMPLES; s++) {
        for (int t = 0; t < SAMPLE_TICKS; t++) {
            if (level->clocktower.present) {
                clock_machines_update(&machines, &e->movers, (Vec2){ 0.0f, 0.0f }, 0.0f);
            }
            movers_update(&e->movers);
        }
        for (int m = 0; m < MAX_MOVERS; m++) {
            if (e->live[m]) {
                remember(e, m);
            }
        }
    }
}

/* What a key or a fan opens is taken as open. A bridge of light is not: nothing may hang on a puzzle. */
static void open_everything(Explorer *e)
{
    for (int row = 0; row < e->map.rows; row++) {
        for (int col = 0; col < e->map.cols; col++) {
            const TileType tile = tilemap_get(&e->map, col, row);
            if (tile == TILE_GATE || tile == TILE_CRACKED || tile == TILE_FROST_WALL) {
                tilemap_set(&e->map, col, row, TILE_EMPTY);
            }
        }
    }
}

static bool passed_through(const Explorer *e, Rect r)
{
    const int cols = e->map.cols * TILE_SIZE / TOUCH_PX, rows = e->map.rows * TILE_SIZE / TOUCH_PX;
    for (int y = most((int)(r.y / TOUCH_PX), 0); y <= least((int)((r.y + r.h - 0.01f) / TOUCH_PX), rows - 1); y++) {
        for (int x = most((int)(r.x / TOUCH_PX), 0); x <= least((int)((r.x + r.w - 0.01f) / TOUCH_PX), cols - 1); x++) {
            if (e->touched[y * cols + x]) {
                return true;
            }
        }
    }
    return false;
}

static void say(ReachReport *report, FILE *list, const char *what, int col, int row, int cols)
{
    char line[sizeof report->first];
    snprintf(line, sizeof line, "%s at col %d row %d (%d wide)", what, col, row, cols);
    if (report->first[0] == '\0') {
        memcpy(report->first, line, sizeof line);
    }
    if (list != NULL) {
        fprintf(list, "  %s\n", line);
    }
}

static void pickup(Explorer *e, ReachReport *report, FILE *list, const char *what, Rect r)
{
    if (!passed_through(e, r)) {
        report->pickups++;
        say(report, list, what, (int)(r.x / TILE_SIZE), (int)(r.y / TILE_SIZE), 1);
    }
}

/* From below, beside or above: where his fist or his head meets a present. */
static Rect present_reach(int col, int row)
{
    return (Rect){ (float)(col * TILE_SIZE) - 8.0f, (float)(row * TILE_SIZE) - 2.0f, TILE_SIZE + 16.0f, TILE_SIZE + 4.0f };
}

/* A tile meant to be stood on: a plank, a ledge of ice or light. (The tops of walls and roofs are not asked about.) */
static bool is_ledge(TileType tile)
{
    return tile == TILE_SHELF || tile == TILE_THIN_ICE || tile == TILE_HARPOON_STEP;
}

/* A present he has met is broken, which may open the way to more. True when one went. */
static bool break_met(Explorer *e)
{
    bool any = false;
    for (int row = 0; row < e->map.rows; row++) {
        for (int col = 0; col < e->map.cols; col++) {
            if (tilemap_get(&e->map, col, row) == TILE_PRESENT && passed_through(e, present_reach(col, row))) {
                tilemap_set(&e->map, col, row, TILE_EMPTY);
                any = true;
            }
        }
    }
    return any;
}

static void count_lost(Explorer *e, ReachReport *report, FILE *list)
{
    const Level *level = e->level;
    for (int row = 1; row < e->map.rows; row++) {
        for (int col = 0; col < e->map.cols;) {
            int run = 0;
            bool got = false;
            while (col + run < e->map.cols && is_ledge(tilemap_get(&e->map, col + run, row))) {
                got |= e->stood[row * e->map.cols + col + run] != 0;
                run++;
            }
            if (run > 0 && !got) {
                report->ledges++;
                say(report, list, "ledge", col, row, run);
            }
            col += most(run, 1);
        }
    }
    for (int m = 0; m < MAX_MOVERS; m++) {
        if (e->live[m] && !e->boarded[m]) {
            report->platforms++;
            say(report, list, "platform", (int)(e->at[m][0].x / TILE_SIZE), (int)(e->at[m][0].y / TILE_SIZE), (int)(e->movers.items[m].width / TILE_SIZE));
        }
    }
    for (int row = 0; row < e->map.rows; row++) {
        for (int col = 0; col < e->map.cols; col++) {
            if (tilemap_get(&e->map, col, row) == TILE_PRESENT) {       /* from below, beside or above: his fist or his head meets it */
                pickup(e, report, list, "present", present_reach(col, row));
            }
        }
    }
    for (int i = 0; i < MAX_HOT_PROPS; i++) {
        const HotProp *p = &level->hotsprings.props.items[i];
        if (level->hotsprings.present && p->active && (p->kind == HPROP_BUN || p->kind == HPROP_CHARM)) {
            pickup(e, report, list, p->kind == HPROP_BUN ? "coin" : "charm", (Rect){ p->x - 6.0f, p->floor_y - 10.0f, 12.0f, 12.0f });
        }
    }
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &level->halls.props.items[i];
        if (level->halls.present && p->active && (p->kind == QPROP_COIN || p->kind == QPROP_FAIRY)) {
            pickup(e, report, list, p->kind == QPROP_COIN ? "coin" : "fairy", (Rect){ p->x - 6.0f, p->y - 14.0f, 12.0f, 14.0f });
        }
    }
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *v = &level->villagers.items[i];
        if (v->active) {
            pickup(e, report, list, "captive", (Rect){ v->feet.x - 8.0f, v->feet.y - 18.0f, 16.0f, 18.0f });
        }
    }
}

ReachReport reach_level(const Level *level, FILE *list)
{
    ReachReport report = { 0 };
    Explorer *e = calloc(1, sizeof *e);
    if (e == NULL || !tilemap_init(&e->map, level->map.cols, level->map.rows)) {
        free(e);
        report.ledges = -1;
        return report;
    }
    memcpy(e->map.tiles, level->map.tiles, (size_t)level->map.cols * (size_t)level->map.rows * sizeof *level->map.tiles);
    e->level = level;
    const size_t tiles = (size_t)e->map.cols * (size_t)e->map.rows;
    e->stood = calloc(tiles, 1);
    e->touched = calloc(tiles * (TILE_SIZE / TOUCH_PX) * (TILE_SIZE / TOUCH_PX), 1);
    e->queue = malloc((tiles + MAX_MOVERS) * sizeof *e->queue);
    if (e->stood != NULL && e->touched != NULL && e->queue != NULL) {
        open_everything(e);
        sample_movers(e, level);
        const int spawn_col = (int)(level->spawn.x / TILE_SIZE);
        for (int row = (int)(level->spawn.y / TILE_SIZE); row < e->map.rows && e->tail == 0; row++) {
            reach_spot(e, spawn_col, row);
        }
        do {
            for (e->head = 0; e->head < e->tail; e->head++) {
                const int node = e->queue[e->head];
                if (node < 0) {
                    ride(e, -1 - node);
                } else {
                    stand_on_tile(e, node % e->map.cols, node / e->map.cols);
                }
            }
        } while (break_met(e));
        count_lost(e, &report, list);
    }
    free(e->queue);
    free(e->touched);
    free(e->stood);
    tilemap_free(&e->map);
    free(e);
    return report;
}
