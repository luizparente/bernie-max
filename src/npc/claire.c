/*
 * claire.c - Claire: her CPU's decisions (see claire.h).
 */
#include "npc/claire.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_body.h"

float claire_center_x(const Claire *claire)
{
    return claire->player.body.pos.x + claire->player.body.size.x / 2.0f;
}

float claire_feet_y(const Claire *claire)
{
    return claire->player.body.pos.y + claire->player.body.size.y;
}

void claire_init(Claire *claire, Vec2 feet, ClaireControl control)
{
    *claire = (Claire){ .present = true, .control = control };
    player_init_sized(&claire->player, feet, CLAIRE_STATURE);
}

void claire_press(Claire *claire, uint32_t held)
{
    input_update(&claire->pad, held);
}

/* Is there a wall in front of her feet or knees, `dir` the way she walks? */
static bool wall_ahead(const Claire *claire, const TileMap *map, int dir)
{
    const float x = claire_center_x(claire) + (float)dir * (claire->player.body.size.x / 2.0f + CLAIRE_LOOK_PX / 3.0f);
    const float feet = claire_feet_y(claire);
    return tilemap_is_solid(map, tile_first_overlapped(x), tile_first_overlapped(feet - 3.0f)) ||
           tilemap_is_solid(map, tile_first_overlapped(x), tile_first_overlapped(feet - claire->player.body.size.y / 2.0f));
}

/* Is there nothing to stand on a step ahead, two tiles down (a pit, or the lip of a high drop)? */
static bool gap_ahead(const Claire *claire, const TileMap *map, int dir)
{
    const float x = claire_center_x(claire) + (float)dir * (claire->player.body.size.x / 2.0f + CLAIRE_LOOK_PX);
    const int col = tile_first_overlapped(x);
    const int row = tile_first_overlapped(claire_feet_y(claire) + 1.0f);
    return !tilemap_is_support(map, col, row) && !tilemap_is_support(map, col, row + 1);
}

/* Jumps what is in her way: a wall in front of her, or a pit. */
static void hop_obstacles(Claire *claire, const TileMap *map, int dir)
{
    if (claire->player.on_ground && (wall_ahead(claire, map, dir) || gap_ahead(claire, map, dir))) {
        claire->jump_hold = CLAIRE_JUMP_HOLD_TIME;
    }
}

/* Is she out of sight: beyond a side of the screen, or fallen out of the world? */
static bool off_screen(const Claire *claire, const TileMap *map, const ClaireSenses *senses)
{
    if (senses->view_right <= senses->view_left) {
        return false;                   /* no screen is known */
    }
    const Body *body = &claire->player.body;
    return body->pos.x + body->size.x < senses->view_left || body->pos.x > senses->view_right || claire_feet_y(claire) > tilemap_pixel_height(map);
}

/* The floor she can start a run from: along the columns beyond the edge she is off, the first one with something to stand on near the height he stands at. */
static bool entry_spot(const Claire *claire, const TileMap *map, const ClaireSenses *senses, Vec2 *feet, int *side)
{
    const float middle = (senses->view_left + senses->view_right) / 2.0f;
    *side = claire_center_x(claire) < middle ? -1 : 1;
    const int feet_row = tile_first_overlapped(senses->leader_feet.y - 1.0f);
    const float width = claire->player.body.size.x;
    const float height = claire->player.body.size.y;
    for (int k = 0; k < CLAIRE_ENTRY_COLS; k++) {
        const float x = *side < 0 ? senses->view_left - CLAIRE_ENTRY_PX - (float)(k * TILE_SIZE) : senses->view_right + CLAIRE_ENTRY_PX + (float)(k * TILE_SIZE);
        const int col = tile_first_overlapped(x);
        for (int step = 0; step < 8; step++) {
            const int row = feet_row + (step % 2 == 0 ? step / 2 : -(step + 1) / 2);      /* his own height first, then the nearest above and below */
            if (row < 1 || row >= map->rows || !tilemap_is_support(map, col, row)) {
                continue;
            }
            const Rect box = { x - width / 2.0f, (float)(row * TILE_SIZE) - height, width, height };
            if (!tilemap_rect_is_blocked(map, box)) {
                *feet = (Vec2){ x, (float)(row * TILE_SIZE) };
                return true;
            }
        }
    }
    return false;
}

void claire_rejoin(Claire *claire, const TileMap *map, const ClaireSenses *senses)
{
    Vec2 start;
    int entry_side = 0;
    if (off_screen(claire, map, senses) && entry_spot(claire, map, senses, &start, &entry_side)) {
        Body *body = &claire->player.body;
        body->pos = (Vec2){ start.x - body->size.x / 2.0f, start.y - body->size.y };
        body->vel = (Vec2){ 0.0f, 0.0f };
        claire->player.on_ground = true;
        claire->player.climbing = false;
        claire->player.somersaulting = false;
        claire->player.punch_timer = 0.0f;
        claire->player.stagger_timer = 0.0f;
        claire->player.facing = entry_side < 0 ? FACING_RIGHT : FACING_LEFT;        /* running toward the screen */
        claire->player.run_scale = CLAIRE_DASH_SCALE;
        claire->dashing = true;
        claire->dash_time = 0.0f;
        claire->following = true;
        claire->stuck_timer = 0.0f;
        claire->away_timer = 0.0f;
        claire->coin_chase = 0.0f;
        claire->jump_hold = 0.0f;
        return;
    }
    claire->dashing = false;
    claire->player.run_scale = 0.0f;
    const float side[3] = { -(float)senses->leader_facing * CLAIRE_SIDE_PX, (float)senses->leader_facing * CLAIRE_SIDE_PX, 0.0f };
    Body *body = &claire->player.body;
    claire->from = (Vec2){ body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y / 2.0f };
    for (int i = 0; i < 3; i++) {
        body->pos = (Vec2){ senses->leader_feet.x + side[i] - body->size.x / 2.0f, senses->leader_feet.y - body->size.y };
        if (!tilemap_rect_is_blocked(map, body_rect(body))) {
            break;
        }
    }
    body->vel = (Vec2){ 0.0f, 0.0f };
    claire->player.on_ground = false;
    claire->player.climbing = false;
    claire->player.somersaulting = false;
    claire->player.punch_timer = 0.0f;
    claire->player.stagger_timer = 0.0f;
    claire->player.facing = senses->leader_facing < 0 ? FACING_LEFT : FACING_RIGHT;
    claire->stuck_timer = 0.0f;
    claire->away_timer = 0.0f;
    claire->coin_chase = 0.0f;
    claire->jump_hold = 0.0f;
    claire->events |= CLAIRE_EVENT_REJOIN;
}

void claire_think(Claire *claire, const TileMap *map, const ClaireSenses *senses)
{
    claire->events = 0;
    claire->held = 0;
    if (senses->leader_out) {
        return;                         /* he is down: she waits where she is */
    }
    const Player *me = &claire->player;
    const float dx = senses->leader_feet.x - claire_center_x(claire);
    const float dy = senses->leader_feet.y - claire_feet_y(claire);

    /* A run-in is over once she is near him again. */
    if (claire->dashing) {
        claire->dash_time += TICK_DT;
        if (fabsf(dx) <= CLAIRE_FOLLOW_START_PX && fabsf(dy) <= CLAIRE_LEASH_HEIGHT_PX) {
            claire->dashing = false;
            claire->player.run_scale = 0.0f;
        }
    }

    /* Left behind, or fallen out of the world: she comes back to him once he stands on something (running in from the edge of the screen, or hopping in if she is in sight).
     * Running in, she is only brought back again if it is not getting her anywhere. */
    const bool far = fabsf(dx) > CLAIRE_LEASH_PX || fabsf(dy) > CLAIRE_LEASH_HEIGHT_PX;
    claire->away_timer = far && !claire->dashing ? claire->away_timer + TICK_DT : 0.0f;
    const bool lost = claire_feet_y(claire) > tilemap_pixel_height(map) + (float)TILE_SIZE;
    const bool failing = claire->dashing && (claire->dash_time >= CLAIRE_DASH_MAX_TIME || claire->stuck_timer >= CLAIRE_STUCK_TIME);
    if ((claire->away_timer >= CLAIRE_LEASH_TIME || claire->stuck_timer >= CLAIRE_STUCK_TIME || lost || failing) && senses->leader_grounded) {
        claire_rejoin(claire, map, senses);
        return;
    }

    claire->punch_gap = maxf(claire->punch_gap - TICK_DT, 0.0f);
    claire->jump_hold = maxf(claire->jump_hold - TICK_DT, 0.0f);
    const bool busy = me->punch_timer > 0.0f;

    /* A creature in reach: face it, then punch (not while she is running in: she is coming to him). */
    if (senses->foe_dir != 0 && !claire->dashing) {
        claire->held |= senses->foe_dir < 0 ? BUTTON_LEFT : BUTTON_RIGHT;
        if ((int)me->facing == senses->foe_dir && !busy && claire->punch_gap <= 0.0f) {
            claire->held |= BUTTON_PUNCH;
            claire->punch_gap = CLAIRE_PUNCH_GAP;
        }
        claire->stuck_timer = 0.0f;
        return;
    }

    /* A coin near her: she runs and takes it (and jumps up to it if it is above her), unless she has been after one she could not reach. */
    claire->coin_rest = maxf(claire->coin_rest - TICK_DT, 0.0f);
    claire->coin_chase = senses->coin && claire->coin_rest <= 0.0f && !claire->dashing ? claire->coin_chase + TICK_DT : 0.0f;
    if (claire->coin_chase > CLAIRE_COIN_PATIENCE) {
        claire->coin_rest = CLAIRE_COIN_REST;
        claire->coin_chase = 0.0f;
    }
    if (claire->coin_chase > 0.0f) {
        const float cdx = senses->coin_at.x - claire_center_x(claire);
        const int toward = cdx < 0.0f ? -1 : 1;
        if (fabsf(cdx) > CLAIRE_COIN_GRAB_PX) {
            claire->held |= toward < 0 ? BUTTON_LEFT : BUTTON_RIGHT;
            hop_obstacles(claire, map, toward);
        }
        if (me->on_ground && senses->coin_at.y < claire_feet_y(claire) - CLAIRE_LEDGE_PX && fabsf(cdx) < CLAIRE_FOE_REACH_PX) {
            claire->jump_hold = CLAIRE_JUMP_HOLD_TIME;           /* it lies on a ledge above her: up she goes */
        }
        if (claire->jump_hold > 0.0f) {
            claire->held |= BUTTON_JUMP;
        }
        claire->stuck_timer = 0.0f;                              /* (the patience above is what ends a chase that goes nowhere) */
        return;
    }

    /* Otherwise she walks after him, and stops beside him. */
    claire->following = claire->dashing || fabsf(dx) > (claire->following ? CLAIRE_FOLLOW_STOP_PX : CLAIRE_FOLLOW_START_PX);
    if (senses->cart) {
        claire->following = fabsf(dx) >= CLAIRE_CART_GAP_PX;                   /* in her cart she runs the one way the rails go and keeps a tub's length from his (closer, she lets him pull away) */
    }
    const int dir = (dx < 0.0f && !senses->cart) ? -1 : 1;
    if (claire->following) {
        claire->held |= dir < 0 ? BUTTON_LEFT : BUTTON_RIGHT;
        const bool moving = fabsf(me->body.vel.x) > 4.0f;
        claire->stuck_timer = moving ? 0.0f : claire->stuck_timer + TICK_DT;       /* (a wall too tall to jump holds her in the air as well) */
        hop_obstacles(claire, map, dir);
    } else {
        claire->stuck_timer = 0.0f;
        if (me->on_ground && dy < -CLAIRE_LEDGE_PX) {
            claire->jump_hold = CLAIRE_JUMP_HOLD_TIME;      /* he has climbed above her, close by: up she goes */
        }
    }
    if (claire->jump_hold > 0.0f) {
        claire->held |= BUTTON_JUMP;
    }
}
