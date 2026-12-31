/*
 * barney.[ch] - Barney's decisions and how he gets about (see barney.h).
 */
#include "npc/barney.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#define COIN_LIFE (COIN_STAY_TIME + COIN_BLINK_TIME)

Rect barney_rect(const Barney *barney)
{
    return (Rect){ barney->feet.x - BARNEY_WIDTH / 2.0f, barney->feet.y - BARNEY_HEIGHT, BARNEY_WIDTH, BARNEY_HEIGHT };
}

Rect barney_reach(const Barney *barney)
{
    const Rect box = barney_rect(barney);
    return (Rect){ box.x - BARNEY_REACH_PX, box.y - BARNEY_REACH_PX, box.w + 2.0f * BARNEY_REACH_PX, box.h + BARNEY_REACH_PX };
}

static DogCell cell_at(Vec2 feet)
{
    return (DogCell){ tile_first_overlapped(feet.x), tile_first_overlapped(feet.y - 1.0f) };
}

/* The cell to go to for something `half` px wide either side of `at`: the one it is in or, when its middle is over an edge, the one that holds its side up; else the floor under it. */
static bool cell_for(const TileMap *map, Vec2 at, float half, DogCell *cell)
{
    const int row = tile_first_overlapped(at.y);
    for (int i = 0; i < 3; i++) {
        const float x = at.x + (i == 0 ? 0.0f : (i == 1 ? -half : half));
        const DogCell here = { tile_first_overlapped(x), row };
        if (dog_can_stand(map, here)) {
            *cell = here;
            return true;
        }
    }
    DogCell under = { tile_first_overlapped(at.x), row };
    if (!dog_floor_below(map, &under)) {
        return false;
    }
    *cell = under;
    return true;
}

void barney_init(Barney *barney, Vec2 feet, Facing facing, bool met)
{
    *barney = (Barney){ .present = true, .met = met, .feet = feet, .facing = facing, .leader = feet };
}

static void stop(Barney *barney)
{
    barney->path.count = 0;
    barney->step = 0;
    barney->speed = 0.0f;
    barney->vel_y = 0.0f;
    barney->motion = BARNEY_GROUND;
    barney->chasing = false;
    barney->following = false;
    barney->galloping = false;
    barney->lost_time = 0.0f;
    barney->think = 0.0f;
    barney->idle = 0.0f;
}

/* On a floor beside Bernie, or where he stands himself. */
static bool stand_beside(Barney *barney, const TileMap *map, const BarneySenses *senses)
{
    const float side[3] = { -(float)senses->leader_facing * BARNEY_SIDE_PX, (float)senses->leader_facing * BARNEY_SIDE_PX, 0.0f };
    for (int i = 0; i < 3; i++) {
        const DogCell cell = cell_at((Vec2){ senses->leader_feet.x + side[i], senses->leader_feet.y });
        if (dog_can_stand(map, cell)) {
            stop(barney);
            barney->feet = dog_cell_feet(cell);
            barney->facing = senses->leader_facing < 0 ? FACING_LEFT : FACING_RIGHT;
            return true;
        }
    }
    return false;
}

void barney_place(Barney *barney, const TileMap *map, const BarneySenses *senses)
{
    if (!stand_beside(barney, map, senses)) {
        stop(barney);
        barney->feet = senses->leader_feet;
        barney->motion = BARNEY_DROP;
    }
    barney->leader = senses->leader_feet;
}

/* Back to Bernie when there is no way: in from the edge of the screen he is off, or a hop to his side. With no floor for either he waits for one. */
static void rejoin(Barney *barney, const TileMap *map, const BarneySenses *senses)
{
    Vec2 start;
    int side;
    const Rect box = barney_rect(barney);
    if (companion_off_screen(box, map, senses->view) && companion_entry_spot(box, map, senses->view, senses->leader_feet.y, &start, &side)) {
        stop(barney);
        barney->feet = start;
        barney->facing = side < 0 ? FACING_RIGHT : FACING_LEFT;
        return;
    }
    const Vec2 from = { barney->feet.x, barney->feet.y - BARNEY_HEIGHT / 2.0f };
    if (stand_beside(barney, map, senses)) {
        barney->from = from;
        barney->events |= BARNEY_EVENT_REJOIN;
    }
}

/* ---- Looking round -------------------------------------------------------- */

/* Every coin there is: where to go for it, and how long it will be there. */
static int coins_about(const TileMap *map, const CoinPool *coins, DogGoal *goals)
{
    int count = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &coins->items[i];
        const Vec2 middle = { coin->body.pos.x + coin->body.size.x / 2.0f, coin->body.pos.y + coin->body.size.y / 2.0f };
        DogCell cell;
        if (coin->active && !coin->taken && cell_for(map, middle, coin->body.size.x / 2.0f, &cell)) {
            goals[count++] = (DogGoal){ cell, COIN_LIFE - coin->age };
        }
    }
    return count;
}

/* Is he to go to Bernie? Once on his way he goes on until he is close; right behind him, where he is not seen, he steps out to a side. */
static bool wants_him(const Barney *barney)
{
    const float gap = fabsf(barney->leader.x - barney->feet.x);
    return gap > (barney->following ? BARNEY_FOLLOW_STOP_PX : BARNEY_FOLLOW_START_PX) || gap < (barney->following ? BARNEY_CLEAR_PX : BARNEY_CLEAR_PX / 2.0f) ||
           fabsf(barney->leader.y - barney->feet.y) > BARNEY_FOLLOW_ROWS_PX;
}

/* Where to go to be with Bernie: his own side of him, else the other, else where he stands. */
static DogCell place_by_him(const Barney *barney, const TileMap *map, DogCell here)
{
    const float mine = barney->feet.x < barney->leader.x ? -BARNEY_SIDE_PX : BARNEY_SIDE_PX;
    for (int i = 0; i < 2; i++) {
        const DogCell beside = cell_at((Vec2){ barney->leader.x + (i == 0 ? mine : -mine), barney->leader.y });
        if (dog_can_stand(map, beside)) {
            return beside;
        }
    }
    (void)cell_for(map, (Vec2){ barney->leader.x, barney->leader.y - 1.0f }, 0.0f, &here);
    return here;
}

static void look_round(Barney *barney, const TileMap *map, const BarneySenses *senses)
{
    barney->think = BARNEY_THINK_TIME;
    barney->path.count = 0;
    barney->step = 0;
    DogGoal goals[MAX_COINS];
    const int count = coins_about(map, senses->coins, goals);
    barney->following = wants_him(barney) && !senses->leader_out;
    const bool was_chasing = barney->chasing;
    barney->chasing = false;
    if (count == 0 && !barney->following) {
        barney->lost_time = 0.0f;
        return;
    }
    const DogCell here = cell_at(barney->feet);
    barney->chasing = dog_path_find(map, here, goals, count, place_by_him(barney, map, here), &barney->path) >= 0;
    if (barney->chasing) {
        barney->galloping = true;
        barney->lost_time = 0.0f;
        if (!was_chasing && barney->yip_gap <= 0.0f) {
            barney->yip_gap = BARNEY_YIP_GAP;
            barney->yip_time = BARNEY_YIP_TIME;
            barney->events |= BARNEY_EVENT_YIP;
        }
        return;
    }
    barney->galloping = barney->path.length >= (barney->galloping ? BARNEY_TROT_STEPS + 1 : BARNEY_GALLOP_STEPS);
    if (!barney->following) {
        barney->path.count = 0;
    }
    barney->lost_time = barney->following && !barney->path.arrives ? barney->lost_time + BARNEY_THINK_TIME : 0.0f;
}

/* ---- Getting about -------------------------------------------------------- */

static void face(Barney *barney, float dx)
{
    if (fabsf(dx) > 0.01f) {
        barney->facing = dx < 0.0f ? FACING_LEFT : FACING_RIGHT;
    }
}

/* Moves `*at` toward `to` by at most `*room` px, which it uses up; true once it is there. */
static bool move_to(float *at, float to, float *room)
{
    const float gap = to - *at;
    const float by = clampf(gap, -*room, *room);
    *at += by;
    *room -= fabsf(by);
    return fabsf(gap) <= fabsf(by);
}

static void begin_leap(Barney *barney, const DogStep *step)
{
    barney->motion = BARNEY_LEAP;
    barney->leap_from = barney->feet;
    barney->leap_to = dog_cell_feet(step->to);
    barney->leap_rise = step->rise;
    barney->leap_time = 0.0f;
    barney->events |= BARNEY_EVENT_LEAP;
}

/* Along the way he has found, as far as this tick takes him. */
static void go_on(Barney *barney, const TileMap *map)
{
    const float pace = barney->galloping ? BARNEY_RUN_SPEED : BARNEY_TROT_SPEED;
    barney->speed = minf(barney->speed + BARNEY_ACCEL * TICK_DT, pace);
    float room = barney->speed * TICK_DT;
    const float had = room;
    while (room > 0.0f && barney->step < barney->path.count) {
        const DogStep *step = &barney->path.steps[barney->step];
        if (!dog_can_stand(map, step->to)) {
            barney->path.count = 0;                     /* (a gate has come down, a floor has gone: look again) */
            barney->think = 0.0f;
            break;
        }
        const Vec2 to = dog_cell_feet(step->to);
        const float middle = step->move == DOG_WALK ? to.x : dog_cell_feet(cell_at(barney->feet)).x;
        face(barney, middle - barney->feet.x);
        if (!move_to(&barney->feet.x, middle, &room)) {
            break;
        }
        if (step->move == DOG_LEAP) {
            begin_leap(barney, step);
            break;
        }
        barney->motion = step->move == DOG_CLIMB ? BARNEY_CLIMB : BARNEY_GROUND;
        if (step->move == DOG_CLIMB) {
            room = minf(room, BARNEY_CLIMB_SPEED * TICK_DT);
            if (!move_to(&barney->feet.y, to.y, &room)) {
                break;
            }
        }
        barney->step++;
    }
    barney->ran += had - room;
    if (barney->chasing && barney->step >= barney->path.count) {
        barney->think = 0.0f;                           /* it is his: straight on to the next */
    }
}

static void in_the_leap(Barney *barney)
{
    barney->leap_time += TICK_DT;
    const Vec2 was = barney->feet;
    barney->feet = dog_leap_at(barney->leap_from, barney->leap_to, barney->leap_rise, barney->leap_time);
    barney->vel_y = (barney->feet.y - was.y) / TICK_DT;
    face(barney, barney->leap_to.x - barney->leap_from.x);
    if (barney->leap_time >= dog_leap_time(barney->leap_from, barney->leap_to, barney->leap_rise)) {
        barney->feet = barney->leap_to;
        barney->motion = BARNEY_GROUND;
        barney->vel_y = 0.0f;
        barney->step++;
        barney->events |= BARNEY_EVENT_LAND;
    }
}

/* Down to the first floor his feet come to; out of the world, he is lost. */
static void drop(Barney *barney, const TileMap *map)
{
    const float was = barney->feet.y;
    barney->vel_y += GRAVITY * TICK_DT;
    barney->feet.y += barney->vel_y * TICK_DT;
    const int col = tile_first_overlapped(barney->feet.x);
    for (int row = tile_first_overlapped(was - 1.0f); (float)((row + 1) * TILE_SIZE) <= barney->feet.y && row < map->rows; row++) {
        if (dog_can_stand(map, (DogCell){ col, row })) {
            stop(barney);
            barney->feet.y = (float)((row + 1) * TILE_SIZE);
            barney->events |= BARNEY_EVENT_LAND;
            return;
        }
    }
    const float out = tilemap_pixel_height(map) + (float)TILE_SIZE;
    if (barney->feet.y > out) {
        barney->feet.y = out + 1.0f;
        barney->lost_time = BARNEY_LOST_TIME;
    }
}

void barney_update(Barney *barney, const TileMap *map, const BarneySenses *senses)
{
    barney->events = 0;
    barney->yip_gap = maxf(barney->yip_gap - TICK_DT, 0.0f);
    barney->yip_time = maxf(barney->yip_time - TICK_DT, 0.0f);
    if (senses->leader_grounded && !senses->leader_out) {
        barney->leader = senses->leader_feet;
        if (barney->lost_time >= BARNEY_LOST_TIME) {
            barney->lost_time = 0.0f;
            rejoin(barney, map, senses);
            return;
        }
    }
    if (barney->motion == BARNEY_LEAP) {
        in_the_leap(barney);
        return;
    }
    if (barney->motion == BARNEY_DROP) {
        drop(barney, map);
        return;
    }
    const DogCell here = cell_at(barney->feet);
    if (!dog_can_stand(map, here)) {
        if (tilemap_is_solid(map, here.col, here.row)) {
            barney->lost_time = BARNEY_LOST_TIME;       /* (a gate has come down on him) */
        } else {
            stop(barney);
            barney->motion = BARNEY_DROP;
        }
        return;
    }
    barney->think -= TICK_DT;
    if (barney->think <= 0.0f && barney->motion == BARNEY_GROUND) {
        look_round(barney, map, senses);
    }
    if (barney->following && !barney->chasing && !wants_him(barney) && barney->motion == BARNEY_GROUND) {
        barney->following = false;                      /* near enough */
        barney->path.count = 0;
    }
    if (barney->yip_time > 0.0f && barney->motion == BARNEY_GROUND) {
        barney->speed = 0.0f;                           /* a yip first, and off he goes */
        barney->idle = 0.0f;
        return;
    }
    if (barney->step < barney->path.count) {
        go_on(barney, map);
        barney->idle = 0.0f;
        return;
    }
    barney->motion = BARNEY_GROUND;
    barney->speed = 0.0f;
    barney->idle += TICK_DT;
    if (!barney->chasing) {
        face(barney, senses->leader_feet.x - barney->feet.x);
    }
}

void barney_wait(Barney *barney, float leader_x)
{
    barney->events = 0;
    barney->free_time += TICK_DT;
    face(barney, leader_x - barney->feet.x);
}

void barney_take_seat(Barney *barney, Vec2 seat, float hop_height, float u)
{
    barney->events = 0;
    if (barney->motion != BARNEY_SEAT) {
        stop(barney);
        barney->motion = BARNEY_SEAT;
        barney->leap_from = barney->feet;
    }
    u = clampf(u, 0.0f, 1.0f);
    const Vec2 was = barney->feet;
    barney->feet = (Vec2){ barney->leap_from.x + (seat.x - barney->leap_from.x) * u,
                           barney->leap_from.y + (seat.y - barney->leap_from.y) * u - 4.0f * hop_height * u * (1.0f - u) };
    barney->vel_y = u > 0.0f && u < 1.0f ? (barney->feet.y - was.y) / TICK_DT : 0.0f;
    barney->facing = FACING_RIGHT;
}
