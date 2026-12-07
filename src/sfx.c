#include "sfx.h"

#include <math.h>
#include <string.h>

#include "boomerang.h"
#include "config.h"
#include "mathutil.h"
#include "snowman.h"
#include "tuning.h"

/* Sounds panned hard to a side still keep a little of the other speaker. */
#define SFX_PAN_WIDTH 0.7f

/* The breaking sounds vary this much in pitch (+/-), so a run of them is not
 * the same sound over and over; the others stay as they were composed. */
#define SFX_BREAK_PITCH_SPREAD 0.06f
#define SFX_PUNCH_PITCH_SPREAD 0.03f
#define SFX_THROW_PITCH_SPREAD 0.04f
#define SFX_ENEMY_PITCH_SPREAD 0.04f
#define SFX_SCOOP_PITCH_SPREAD 0.08f
#define SFX_IMPACT_PITCH_SPREAD 0.08f

/* A snowman digs in every few ticks for a while; a gap this long between digs
 * means a new scoop, which is when the scrape sounds (once). */
#define SFX_SCOOP_GAP_TICKS 8

/* Taking something is a bright chime and hardly varies, so it reads as one cue. */
#define SFX_PICKUP_PITCH_SPREAD 0.02f

/* The boomerang's spin is heard at this share of full gain, and a little
 * quieter again when it is far from him (its farthest turn is one range away). */
#define SFX_WHIRR_GAIN 0.75f
#define SFX_WHIRR_FAR_DIP 0.35f

/* Doppler: how much higher or lower the spin is heard at the boomerang's top
 * speed (about 280 px/s) coming straight at him or going straight away. */
#define SFX_WHIRR_DOPPLER 0.10f
#define SFX_WHIRR_TOP_SPEED 280.0f

/* A shattered block's first piece is seen once, in the tick it appears. */
#define SFX_NEW_DEBRIS_AGE (1.5f * TICK_DT)

static float player_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

void sfx_init(Sfx *sfx, uint32_t seed)
{
    *sfx = (Sfx){ .rng = { 0 }, .boom_distance = -1.0f };
    sfx->loop = (SoundLoop){ SOUND_BOOMERANG_WHIRR, 0.0f, 0.0f, 1.0f };
    rng_seed(&sfx->rng, seed);
    memset(sfx->enemy_state, -1, sizeof sfx->enemy_state);
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        sfx->scoop_idle[i] = SFX_SCOOP_GAP_TICKS + 1;
    }
}

void sfx_place(const Game *game, float x, float *gain, float *pan)
{
    const float half = (float)game->view_w / 2.0f;
    const float offset = (x - (game->camera.x + half)) / half;   /* -1 .. 1 on screen */

    *pan = clampf(offset, -1.0f, 1.0f) * SFX_PAN_WIDTH;
    *gain = 1.0f - clampf((fabsf(offset) - 1.0f) * half / (float)game->view_w,
                          0.0f, 1.0f);
}

/* Adds a sound heard from world position `x`; a full list drops the newest. */
static void emit(Sfx *sfx, const Game *game, SoundId sound, float x,
                 float pitch_spread)
{
    if (sfx->count >= SFX_MAX_EVENTS) {
        return;
    }
    SoundEvent *event = &sfx->events[sfx->count];
    event->sound = sound;
    event->pitch = 1.0f + rng_float(&sfx->rng, -pitch_spread, pitch_spread);
    sfx_place(game, x, &event->gain, &event->pan);
    if (event->gain > 0.0f) {
        sfx->count++;
    }
}

/*
 * The golden boomerang: the throw sounds as the cycle starts (its charge is
 * the wind-up), the catch as it lands; in between its spin is a loop that
 * follows it: panned and attenuated like any sound at its place, dipping a
 * little when it is far off, and bent in pitch by whether it is coming or going.
 */
static void observe_boomerang(Sfx *sfx, const Game *game)
{
    const Player *player = &game->player;
    const Boomerang *boom = &player->boomerang;

    if (player->boom_active && !sfx->was_boom_active) {
        emit(sfx, game, SOUND_BOOMERANG_THROW, player_x(game), SFX_THROW_PITCH_SPREAD);
    }
    sfx->was_boom_active = player->boom_active;

    if (boom->events & BOOMERANG_EVENT_CAUGHT) {
        emit(sfx, game, SOUND_BOOMERANG_CATCH, boom->pos.x, SFX_THROW_PITCH_SPREAD);
    }

    if (!boom->flying) {
        sfx->loop.gain = 0.0f;
        sfx->loop.pitch = 1.0f;
        sfx->boom_distance = -1.0f;
        return;
    }
    const float dx = boom->pos.x - player_x(game);
    const float dy = boom->pos.y - (player->body.pos.y + player->body.size.y / 2.0f);
    const float distance = sqrtf(dx * dx + dy * dy);
    const float speed = sfx->boom_distance < 0.0f
        ? 0.0f : (distance - sfx->boom_distance) / TICK_DT;     /* + going away */
    sfx->boom_distance = distance;

    float gain;
    sfx_place(game, boom->pos.x, &gain, &sfx->loop.pan);
    const float far = clampf(distance / BOOMERANG_RANGE, 0.0f, 1.0f);
    sfx->loop.gain = gain * SFX_WHIRR_GAIN * (1.0f - SFX_WHIRR_FAR_DIP * far);
    sfx->loop.pitch = 1.0f - clampf(speed / SFX_WHIRR_TOP_SPEED, -1.0f, 1.0f) *
                                 SFX_WHIRR_DOPPLER;
}

static void observe_player(Sfx *sfx, const Game *game)
{
    const Player *player = &game->player;
    const bool punching = player->punch_timer > 0.0f;

    /* The somersault is a second press in the air and clears `jumping`, so
     * only a real take-off from the ground or a ladder counts. */
    if (player->jumping && !sfx->was_jumping) {
        emit(sfx, game, SOUND_JUMP, player_x(game), 0.0f);
    }
    if (punching && !sfx->was_punching) {
        emit(sfx, game, SOUND_PUNCH, player_x(game), SFX_PUNCH_PITCH_SPREAD);
    }
    sfx->was_jumping = player->jumping;
    sfx->was_punching = punching;

    /* His hand goes into the snow when the scoop pose begins (a cane cycle
     * grabs a cane instead: that is the pickup chime). */
    const bool scooping = player->snow_active && !player->cane_throw &&
                          player->snow_time >= PLAYER_SNOW_BEND_END;
    if (scooping && !sfx->was_scooping) {
        emit(sfx, game, SOUND_SNOW_SCOOP, player_x(game), SFX_SCOOP_PITCH_SPREAD);
    }
    sfx->was_scooping = scooping;

    /* A snowball or cane leaves his hand in the tick `snow_thrown` turns true;
     * going by him rather than by the projectile, a missile that bursts the
     * instant it is thrown (against a wall) is still heard leaving. */
    const bool released = player->snow_active && player->snow_thrown;
    if (released && !sfx->was_released) {
        emit(sfx, game, player->cane_throw ? SOUND_CANE_THROW : SOUND_SNOWBALL_THROW,
             player_x(game), SFX_THROW_PITCH_SPREAD);
    }
    sfx->was_released = released;

    /* The grace period after a shove starts only when a shove lands. */
    const bool hurt = player->invulnerable_timer > 0.0f;
    if (hurt && !sfx->was_hurt) {
        emit(sfx, game, SOUND_HURT, player_x(game), 0.0f);
    }
    sfx->was_hurt = hurt;
}

/*
 * Anything Bernie takes gets the same chime. A new kind of item adds its own
 * "was there, now taken" check here, next to the canes'.
 *
 * A planted cane that leaves the field was taken (a shattered cane is the
 * thrown or wielded one, never a planted one), but only while the same level
 * is being played: a new level has different canes in the same slots.
 */
static void observe_pickups(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game->canes.items[i];
        if (sfx->cane_standing[i] && !cane->active) {
            emit(sfx, game, SOUND_PICKUP, cane->base.x, SFX_PICKUP_PITCH_SPREAD);
        }
        sfx->cane_standing[i] = cane->active;
    }
    const BoomerangPickup *item = &game->boomerang_item;
    if (sfx->boom_standing && !item->active) {
        emit(sfx, game, SOUND_PICKUP, item->base.x, SFX_PICKUP_PITCH_SPREAD);
    }
    sfx->boom_standing = item->active;
}

/*
 * Every shattered block or cane makes exactly one piece at grid cell (0, 0)
 * (see debris.h), so that piece, caught in the tick it appears, says what and
 * where it broke.
 */
static void observe_debris(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *piece = &game->debris.items[i];
        if (!piece->active || piece->age > SFX_NEW_DEBRIS_AGE ||
            piece->piece_col != 0 || piece->piece_row != 0) {
            continue;
        }
        if (piece->source == DEBRIS_FROM_CANE) {
            emit(sfx, game, SOUND_CANE_BREAK, piece->pos.x,
                 SFX_BREAK_PITCH_SPREAD);
        } else if (piece->tile == TILE_PRESENT) {
            emit(sfx, game, SOUND_PRESENT_BREAK, piece->pos.x,
                 SFX_BREAK_PITCH_SPREAD);
        }
    }
}

static int8_t enemy_state_of(const Enemy *enemy)
{
    return enemy->active ? (int8_t)enemy->state : (int8_t)-1;
}

/*
 * A penguin that goes up into the air was struck just now. Where it came from
 * says which blow: from walking, the first (it tumbles and returns); from
 * dazed, the finishing one (it is banished). One that was not there a tick ago
 * is a new level, not a hit.
 */
static void observe_enemies(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        const int8_t now = enemy_state_of(enemy);
        const int8_t before = sfx->enemy_state[i];
        if (now == ENEMY_FLYING && before >= 0 && before != ENEMY_FLYING) {
            const float x = enemy->body.pos.x + enemy->body.size.x / 2.0f;
            emit(sfx, game, before == ENEMY_DAZED ? SOUND_ENEMY_BANISH : SOUND_ENEMY_HIT,
                 x, SFX_ENEMY_PITCH_SPREAD);
        }
        sfx->enemy_state[i] = now;
    }
}

/*
 * A ball that goes from flying to bursting has hit something. Unless it simply
 * flew out its lifetime in the air: that poof is not an impact.
 */
static void observe_balls(Sfx *sfx, const Game *game, const ProjectilePool *pool,
                          int first)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *ball = &pool->items[i];
        const int slot = first + i;
        const bool expired = sfx->ball_age[slot] + 1.5f * TICK_DT >= SNOWBALL_LIFETIME;
        if (sfx->ball_state[slot] == PROJECTILE_FLYING &&
            ball->state == PROJECTILE_BURST && !expired) {
            emit(sfx, game, SOUND_SNOWBALL_HIT,
                 ball->body.pos.x + ball->body.size.x / 2.0f,
                 SFX_IMPACT_PITCH_SPREAD);
        }
        sfx->ball_state[slot] = ball->state;
        sfx->ball_age[slot] = ball->state == PROJECTILE_FLYING ? ball->timer : 0.0f;
    }
}

static void observe_snowmen(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *snowman = &game->snowmen.items[i];
        if (!snowman->active) {
            continue;
        }
        if (snowman->events & SNOWMAN_EVENT_WAKE) {
            emit(sfx, game, SOUND_SNOWMAN_AWAKE, snowman->base.x, 0.0f);
        }
        if (snowman->events & SNOWMAN_EVENT_SCOOP) {
            if (sfx->scoop_idle[i] > SFX_SCOOP_GAP_TICKS) {
                emit(sfx, game, SOUND_SNOW_SCOOP, snowman->base.x,
                     SFX_SCOOP_PITCH_SPREAD);
            }
            sfx->scoop_idle[i] = 0;
        } else if (sfx->scoop_idle[i] <= SFX_SCOOP_GAP_TICKS) {
            sfx->scoop_idle[i]++;
        }
        if (snowman->events & SNOWMAN_EVENT_THROW) {
            emit(sfx, game, SOUND_SNOWBALL_THROW, snowman->base.x,
                 SFX_THROW_PITCH_SPREAD);
        }
    }
}

/* A death or a new level is a cut: what changed in it is not something that happened. */
static void follow_level(Sfx *sfx, const Game *game)
{
    if (game->deaths == sfx->last_deaths &&
        game->levels_completed == sfx->last_levels) {
        return;
    }
    sfx->last_deaths = game->deaths;
    sfx->last_levels = game->levels_completed;
    for (int i = 0; i < MAX_CANES; i++) {
        sfx->cane_standing[i] = game->canes.items[i].active;
    }
    sfx->boom_standing = game->boomerang_item.active;
    sfx->was_boom_active = game->player.boom_active;
    sfx->boom_distance = -1.0f;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        sfx->enemy_state[i] = enemy_state_of(&game->enemies.items[i]);
    }
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        sfx->scoop_idle[i] = SFX_SCOOP_GAP_TICKS + 1;
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        sfx->ball_state[i] = game->projectiles.items[i].state;
        sfx->ball_state[MAX_PROJECTILES + i] = game->foe_balls.items[i].state;
    }
}

/*
 * The countdown after a fall bleeps as each number appears (the 5 at once). It
 * is the screen's, not a place in the world's: always in the middle, full volume.
 */
static void observe_countdown(Sfx *sfx, const Game *game)
{
    const int number = game_respawn_seconds(game);
    if (number > 0 && number != sfx->last_countdown) {
        emit(sfx, game, SOUND_COUNTDOWN,
             game->camera.x + (float)game->view_w / 2.0f, 0.0f);
    }
    sfx->last_countdown = number;
}

/*
 * Each coin taken blings, as Sonic's rings do: heard in alternate ears, left,
 * right, left, so a handful gathered at a run sound like a handful (several in
 * one tick take turns too). They come from where he is: a coin is taken by
 * touching it.
 */
#define SFX_COIN_SPREAD 0.35f           /* how far to either side of him each is heard */
#define SFX_COIN_MAX_PER_TICK 4

static void observe_coins(Sfx *sfx, const Game *game)
{
    const int taken = (game->money - sfx->last_money) / (COIN_VALUE > 0 ? COIN_VALUE : 1);
    sfx->last_money = game->money;
    for (int i = 0; i < taken && i < SFX_COIN_MAX_PER_TICK; i++) {
        const int before = sfx->count;
        emit(sfx, game, SOUND_COIN, player_x(game), 0.0f);
        if (sfx->count > before) {
            SoundEvent *event = &sfx->events[before];
            sfx->coin_side = sfx->coin_side == 0 ? -1 : -sfx->coin_side;
            event->pan = clampf(event->pan + (float)sfx->coin_side * SFX_COIN_SPREAD,
                                -1.0f, 1.0f);
        }
    }
}

void sfx_update(Sfx *sfx, const Game *game)
{
    sfx->count = 0;
    follow_level(sfx, game);
    observe_pickups(sfx, game);
    observe_player(sfx, game);
    observe_countdown(sfx, game);
    observe_coins(sfx, game);
    observe_boomerang(sfx, game);
    observe_debris(sfx, game);
    observe_enemies(sfx, game);
    observe_balls(sfx, game, &game->projectiles, 0);
    observe_balls(sfx, game, &game->foe_balls, MAX_PROJECTILES);
    observe_snowmen(sfx, game);
}
