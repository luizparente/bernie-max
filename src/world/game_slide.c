/*
 * game_slide.[ch] - The rule of a level of Glacier Slide (see game_slide.h).
 */
#include "world/game_slide.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/game_stage_clear.h"

#define BODY_LIFT_PX 6.0f           /* how far over the runners his body is seated */

bool game_sliding(const Game *game)
{
    return game != NULL && game->params.theme == LEVEL_THEME_SLIDE && !game->indoors && game->slide.course != NULL;
}

static float lead_for(int view_w)
{
    return maxf(SLIDE_LEAD_MIN_PX, (float)view_w * (float)SLIDE_LEAD_PERCENT / 100.0f);
}

static float camera_y_target(const Slide *slide)
{
    const Sledge *sledge = &slide->sledge;
    float y = sledge->pos.y - (float)SCREEN_H * (float)SLIDE_SCREEN_Y_PERCENT / 100.0f + sledge->vel.y / SLIDE_CAM_FOLLOW;
    if (sledge->mode == SLEDGE_FLIGHT) {
        y += (slide_ground_y(slide->course, sledge->pos.x) - sledge->pos.y) * SLIDE_CAM_PULL_BACK;      /* pulls back at the top of a flight */
    }
    return y;
}

void slide_reset(Slide *slide, int view_w)
{
    SlideCourse *course = slide->course;
    *slide = (Slide){ .course = course };
    if (course == NULL) {
        return;
    }
    sledge_init(&slide->sledge, course);
    slide->lead = lead_for(view_w);
    slide->camera = (Vec2){ slide->sledge.pos.x - slide->lead, camera_y_target(slide) };
    slide->hold_y = slide->camera.y;
    slide->surface = SURFACE_SNOW;
    slide->avalanche_front = -1.0e9f;
}

void game_slide_seat_player(Game *game)
{
    const Slide *slide = &game->slide;
    Player *player = &game->player;
    const float x = game_stage_cleared(game) ? slide->course->finish_x : slide->sledge.pos.x;
    const float y = game_stage_cleared(game) ? slide_ground_y(slide->course, x) : slide->sledge.pos.y;
    player->body.pos = (Vec2){ x - player->body.size.x / 2.0f, y - BODY_LIFT_PX - player->body.size.y };
    player->body.vel = (Vec2){ 0.0f, 0.0f };
    player->facing = FACING_RIGHT;
    player->on_ground = true;
    player->snowless = true;
}

static void push(Slide *slide, SlideEventKind kind, Vec2 at, Vec2 vel, int arg)
{
    if (slide->event_count < SLIDE_MAX_FX) {
        slide->events[slide->event_count++] = (SlideEvent){ (uint8_t)kind, arg, at, vel };
    }
}

/* ---- The avalanche: a script on his progress ------------------------------------------------------- */

/* How fast the sledge goes across the screen at x when nothing has slowed it (what the gap in seconds is measured in). */
static float reference_speed(const SlideCourse *course, float x)
{
    const float theta = slide_ground_theta(course, x);
    return sledge_terminal_speed(theta, slide_ground_surface(course, x) == SURFACE_CHUTE ? SURFACE_CHUTE : SURFACE_SNOW) * SLIDE_PX_PER_M *
           cosf(slide_display_angle(theta));
}

float slide_avalanche_front(const SlideCourse *course, float x)
{
    const float run = course->finish_x - course->avalanche_x;
    const float u = clampf((x - course->avalanche_x) / run, 0.0f, 1.0f);
    const float eased = u * u * (3.0f - 2.0f * u);
    const float speed = reference_speed(course, x);
    float gap = (SLIDE_AVALANCHE_GAP_FAR_S + (SLIDE_AVALANCHE_GAP_NEAR_S - SLIDE_AVALANCHE_GAP_FAR_S) * eased) * speed;
    /* The last ramp: the wall falls back while he rides up to it and over the crevasse, and rushes on to crash into the ramp just after he lands. */
    for (int i = 0; i < course->ramp_count; i++) {
        const SlideRamp *ramp = &course->ramps[i];
        if (!ramp->finale) {
            continue;
        }
        const float after_landing = SLIDE_AVALANCHE_CRASH_LEAD * speed;
        const float bump = (ramp->land_x - ramp->lip_x) + after_landing - gap;
        const float rise = SLIDE_AVALANCHE_RISE_M * SLIDE_PX_PER_M;
        const float decay = SLIDE_AVALANCHE_DECAY_M * SLIDE_PX_PER_M;
        float share = 0.0f;
        if (x < ramp->lip_x) {
            const float t = clampf((x - (ramp->lip_x - rise)) / rise, 0.0f, 1.0f);
            share = t * t * (3.0f - 2.0f * t);
        } else if (x <= ramp->land_x) {
            share = 1.0f;
        } else {
            const float t = clampf((x - ramp->land_x) / decay, 0.0f, 1.0f);
            share = 1.0f - t * t * (3.0f - 2.0f * t);
        }
        gap += maxf(bump, 0.0f) * share;
    }
    /* Past the pole it comes on past the camera's stand. */
    gap *= 1.0f - 1.9f * clampf((x - course->finish_x) / (SLIDE_AVALANCHE_AFTER_M * SLIDE_PX_PER_M), 0.0f, 1.0f);
    return x - gap;
}

static void update_avalanche(Game *game)
{
    Slide *slide = &game->slide;
    const SlideCourse *course = slide->course;
    const float x = slide->sledge.pos.x;
    if (x < course->avalanche_x) {
        return;
    }
    if (!slide->avalanche_on) {
        slide->avalanche_on = true;
        push(slide, SLIDE_EVENT_RUMBLE, slide->sledge.pos, (Vec2){ 0.0f, 0.0f }, 0);
    }
    slide->avalanche_dust = minf(slide->avalanche_dust + TICK_DT / SLIDE_AVALANCHE_DUST_S, 1.0f);
    slide->avalanche_front = slide_avalanche_front(course, x);
    for (int i = 0; i < course->ramp_count && !slide->crashed; i++) {
        if (course->ramps[i].finale && slide->avalanche_front >= course->ramps[i].lip_x) {
            slide->crashed = true;
            push(slide, SLIDE_EVENT_CRASH, (Vec2){ course->ramps[i].lip_x, course->ramps[i].lip_y }, (Vec2){ 0.0f, 0.0f }, 0);
        }
    }
}

/* ---- Obstacles, snowballs, coins -------------------------------------------------------------------- */

static float hit_share(SlideObstacleKind kind)
{
    switch (kind) {
    case OBSTACLE_STONE:
        return SLIDE_HIT_SPEED_STONE;
    case OBSTACLE_ROCK:
        return SLIDE_HIT_SPEED_ROCK;
    case OBSTACLE_ICE:
        return SLIDE_HIT_SPEED_ICE;
    default:
        return SLIDE_HIT_SPEED_SNOWMAN;
    }
}

static Vec2 obstacle_middle(const SlideCourse *course, const SlideObstacle *ob)
{
    return (Vec2){ ob->x, slide_ground_y(course, ob->x) - ob->h / 2.0f };
}

static void update_obstacles(Game *game, bool can_hurt)
{
    Slide *slide = &game->slide;
    SlideCourse *course = slide->course;
    Sledge *sledge = &slide->sledge;
    const float reach = (float)game->view_w + 64.0f;
    const float half = SLIDE_SLEDGE_HALF_M * SLIDE_PX_PER_M * 0.85f * cosf(slide_ground_angle(course, sledge->pos.x));
    for (int i = slide_first_obstacle_from(course, sledge->pos.x - 96.0f); i < course->obstacle_count; i++) {
        SlideObstacle *ob = &course->obstacles[i];
        if (ob->x > sledge->pos.x + reach) {
            break;
        }
        if (ob->state == OBSTACLE_BROKEN) {
            ob->age += TICK_DT;
            continue;
        }
        if (fabsf(ob->x - sledge->pos.x) >= ob->w / 2.0f + half || sledge->mode == SLEDGE_FLIGHT) {
            continue;
        }
        if (sledge_clearance_at(sledge, course, ob->x) * SLIDE_PX_PER_M >= ob->h) {
            continue;                                   /* over it: a hop (or a hop's tail) clears it */
        }
        const SlideObstacleKind kind = (SlideObstacleKind)ob->kind;
        const bool breaks = kind == OBSTACLE_ICE || kind == OBSTACLE_SNOWMAN;
        if (!can_hurt || sledge_blinking(sledge)) {
            if (breaks) {
                ob->state = OBSTACLE_BROKEN;            /* he ploughs through it while nothing can hurt him */
                push(slide, kind == OBSTACLE_ICE ? SLIDE_EVENT_ICE_SHATTER : SLIDE_EVENT_SNOWMAN_BURST, obstacle_middle(course, ob), sledge->vel, 0);
            }
            continue;
        }
        (void)sledge_hit(sledge, hit_share(kind));
        slide->hits++;
        SlideEventKind event = SLIDE_EVENT_HIT_STONE;
        if (kind == OBSTACLE_ROCK) {
            event = SLIDE_EVENT_HIT_ROCK;
        } else if (kind == OBSTACLE_ICE) {
            event = SLIDE_EVENT_ICE_SHATTER;
        } else if (kind == OBSTACLE_SNOWMAN) {
            event = SLIDE_EVENT_SNOWMAN_BURST;
        }
        if (breaks) {
            ob->state = OBSTACLE_BROKEN;
        }
        push(slide, event, obstacle_middle(course, ob), sledge->vel, 1);
    }
}

static void throw_ball(Slide *slide)
{
    for (int i = 0; i < SLIDE_MAX_BALLS; i++) {
        if (!slide->balls[i].active) {
            slide->balls[i] = (SlideBall){ true, slide->sledge.pos.x + 10.0f, slide->sledge.speed + SLIDE_BALL_SPEED_M * SLIDE_SPEED_SCALE,
                                           SLIDE_BALL_LIFT_M, SLIDE_BALL_UP_M * SLIDE_SPEED_SCALE, 0.0f };
            slide->throw_cooldown = SLIDE_BALL_COOLDOWN;
            sledge_throw(&slide->sledge);
            push(slide, SLIDE_EVENT_THROW, slide->sledge.pos, slide->sledge.vel, 0);
            return;
        }
    }
}

static void update_balls(Slide *slide)
{
    SlideCourse *course = slide->course;
    for (int i = 0; i < SLIDE_MAX_BALLS; i++) {
        SlideBall *ball = &slide->balls[i];
        if (!ball->active) {
            continue;
        }
        const float theta = slide_ground_theta(course, ball->x);
        ball->x += ball->speed * SLIDE_PX_PER_M * cosf(slide_ground_angle(course, ball->x)) * TICK_DT;
        ball->height += ball->normal_speed * TICK_DT;
        ball->normal_speed -= slide_gravity() * cosf(theta) * TICK_DT;
        ball->age += TICK_DT;
        const float lift = ball->height * SLIDE_PX_PER_M / cosf(slide_ground_angle(course, ball->x));
        const Vec2 at = { ball->x, slide_ground_y(course, ball->x) - lift };
        bool spent = false;
        for (int k = slide_first_obstacle_from(course, ball->x - 40.0f); k < course->obstacle_count && course->obstacles[k].x < ball->x + 40.0f; k++) {
            SlideObstacle *ob = &course->obstacles[k];
            if (ob->kind == OBSTACLE_SNOWMAN && ob->state == OBSTACLE_STANDING && fabsf(ob->x - ball->x) < ob->w / 2.0f + 3.0f && lift < ob->h) {
                ob->state = OBSTACLE_BROKEN;
                push(slide, SLIDE_EVENT_SNOWMAN_POPPED, obstacle_middle(course, ob), (Vec2){ ball->speed * SLIDE_PX_PER_M, 0.0f }, 0);
                spent = true;
                break;
            }
        }
        if (!spent && ball->height <= 0.0f) {
            push(slide, SLIDE_EVENT_BALL_SPLAT, at, (Vec2){ 0.0f, 0.0f }, 0);
            spent = true;
        }
        if (spent) {
            ball->active = false;
        }
    }
}

static void update_coins(Game *game)
{
    Slide *slide = &game->slide;
    SlideCourse *course = slide->course;
    const Vec2 body = { slide->sledge.pos.x, slide->sledge.pos.y - 10.0f };
    for (int i = 0; i < course->coin_count; i++) {
        SlideCoin *coin = &course->coins[i];
        if (coin->taken || fabsf(coin->x - body.x) > SLIDE_COIN_RADIUS_PX || fabsf(coin->y - body.y) > SLIDE_COIN_RADIUS_PX) {
            continue;
        }
        coin->taken = true;
        const int worth = coin->kind == COIN_GIFT ? SLIDE_GIFT_COINS : 1;
        game->money += COIN_VALUE * worth;
        slide->coins_taken += worth;
        push(slide, coin->kind == COIN_GIFT ? SLIDE_EVENT_GIFT : SLIDE_EVENT_COIN, (Vec2){ coin->x, coin->y }, (Vec2){ 0.0f, 0.0f }, worth);
    }
}

/* ---- The tick ------------------------------------------------------------------------------------------ */

static void sledge_events(Slide *slide)
{
    const Sledge *sledge = &slide->sledge;
    if (sledge->events & SLEDGE_EVENT_HOP) {
        push(slide, SLIDE_EVENT_HOP, sledge->pos, sledge->vel, 0);
    }
    if (sledge->events & SLEDGE_EVENT_LAUNCH) {
        push(slide, SLIDE_EVENT_LAUNCH, sledge->pos, sledge->vel, sledge->ramp);
    }
    if (sledge->events & SLEDGE_EVENT_LAND) {
        static const SlideEventKind k_kind[] = { [LANDING_SOFT] = SLIDE_EVENT_LAND_SOFT, [LANDING_CLEAN] = SLIDE_EVENT_LAND_CLEAN,
                                                 [LANDING_ROUGH] = SLIDE_EVENT_LAND_ROUGH, [LANDING_HARD] = SLIDE_EVENT_LAND_HARD };
        push(slide, k_kind[sledge->landing], sledge->pos, sledge->vel, (int)sledge->landing);
    }
    const SlideSurface surface = slide_ground_surface(slide->course, sledge->pos.x);
    if (surface != slide->surface && sledge->mode != SLEDGE_FLIGHT) {
        push(slide, SLIDE_EVENT_SURFACE, sledge->pos, sledge->vel, (int)surface);
        slide->surface = surface;
    }
    while (slide->next_banner < slide->course->ramp_count && sledge->pos.x >= slide->course->ramps[slide->next_banner].banner_x) {
        push(slide, SLIDE_EVENT_BANNER, (Vec2){ slide->course->ramps[slide->next_banner].banner_x, 0.0f }, (Vec2){ 0.0f, 0.0f }, slide->next_banner);
        slide->next_banner++;
    }
}

static void update_camera(Game *game)
{
    Slide *slide = &game->slide;
    const SlideCourse *course = slide->course;
    float lead = lead_for(game->view_w) + SLIDE_LEAD_AIR_PX * clampf(slide->sledge.height / 4.0f, 0.0f, 1.0f);
    if (slide->avalanche_on) {
        lead += SLIDE_AVALANCHE_LEAD_PX;
    }
    slide->lead = approachf(slide->lead, lead, 90.0f * TICK_DT);
    float x = slide->sledge.pos.x - slide->lead;
    if (game_stage_cleared(game)) {
        x = minf(x, course->finish_x - ((float)game->view_w - SLIDE_FINISH_HOLD_PX));
        slide->camera.y = slide->hold_y;
    } else {
        slide->camera.y += (camera_y_target(slide) - slide->camera.y) * minf(SLIDE_CAM_FOLLOW * TICK_DT, 1.0f);
        slide->hold_y = slide->camera.y;
    }
    slide->camera.x = x;
    game->camera.x = x;
}

void game_update_slide(Game *game, const Input *input)
{
    Slide *slide = &game->slide;
    const bool cleared = game_stage_cleared(game);
    slide->event_count = 0;
    slide->time += TICK_DT;

    const bool hop = !cleared && (input->pressed & (BUTTON_JUMP | BUTTON_UP)) != 0;
    const bool throw = !cleared && (input->held & (BUTTON_SNOW | BUTTON_FIRE | BUTTON_PUNCH)) != 0;
    slide->throw_cooldown = maxf(slide->throw_cooldown - TICK_DT, 0.0f);
    if (throw && slide->throw_cooldown <= 0.0f && slide->sledge.mode != SLEDGE_FLIGHT) {
        throw_ball(slide);
    }
    sledge_update(&slide->sledge, slide->course, hop);
    sledge_events(slide);
    update_obstacles(game, !cleared);
    update_balls(slide);
    update_coins(game);
    update_avalanche(game);
    if (!cleared && slide->sledge.pos.x >= slide->course->finish_x) {
        game_finish_stage(game);
        push(slide, SLIDE_EVENT_FINISH, slide->sledge.pos, slide->sledge.vel, 0);
    }
    update_camera(game);
    game_slide_seat_player(game);
    game->level_ticks++;
    if (cleared) {
        game->clear_ticks++;
    }
}

