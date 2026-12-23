/*
 * game_fan.[ch] - The Silver Crane Fan's gust, in any stage he carries it to (see game_fan.h).
 */
#include "world/game_fan.h"
#include "world/game_ward.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#include "player/player_lantern.h"
#include "world/game_hot_scenery.h"

static Rect reach_of(const Game *game)
{
    const FanGust *gust = &game->hotsprings.gust;
    const float tall = gust->charged ? FAN_WIDE_TALL_PX : FAN_TALL_PX;
    float far = FAN_REACH_PX;
    if (gust->charged) {                                         /* across the whole screen ahead */
        far = gust->dir > 0 ? game->camera.x + (float)game->view_w - gust->pos.x : gust->pos.x - game->camera.x;
        far = maxf(far, FAN_REACH_PX);
    }
    return (Rect){ gust->dir > 0 ? gust->pos.x - 8.0f : gust->pos.x - far, gust->pos.y - tall / 2.0f, far + 8.0f, tall };
}

bool game_fan_blow(const Game *game, Rect *box, int *dir)
{
    if (!game->hotsprings.gust.active || !game->hotsprings.gust.striking) {
        return false;
    }
    *box = reach_of(game);
    *dir = game->hotsprings.gust.dir;
    return true;
}

/* A charged gust opens a view across the whole screen; a tapped one blows away what it passes through. */
static void clear_fog(Game *game, Rect reach)
{
    Hotsprings *hot = &game->hotsprings;
    for (int i = 0; i < MAX_HOT_FOGS; i++) {
        const Rect *bank = &hot->pools.fogs[i];
        const Rect view = { game->camera.x, -100.0f, (float)game->view_w, 600.0f };
        if (bank->w > 0.0f && rect_overlaps(*bank, hot->gust.charged ? view : reach)) {
            hot->fog_clear[i] = hot->gust.charged ? FAN_FOG_CLEAR_WIDE_TIME : FAN_FOG_CLEAR_TIME;
        }
    }
}

static void blow_things_about(Game *game, Rect reach)
{
    Hotsprings *hot = &game->hotsprings;
    const int dir = hot->gust.dir;
    clear_fog(game, reach);
    (void)game_ward_area(game, reach, false);                   /* every stage's shots are blown out of the air (the toads' water is blown back, below) */
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *vent = &hot->vents.items[i];
        if (vent->active && rect_overlaps((Rect){ vent->base.x - 7.0f, vent->base.y - 48.0f, 14.0f, 48.0f }, reach)) {
            vent->shut = maxf(vent->shut, FAN_VENT_CALM_TIME);
        }
    }
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {                   /* a glob of scalding water is blown back */
        ToadGlob *glob = &hot->toads.globs[i];
        if (glob->active && rect_overlaps((Rect){ glob->pos.x - 4.0f, glob->pos.y - 4.0f, 8.0f, 8.0f }, reach)) {
            glob->vel.x = (float)dir * maxf(fabsf(glob->vel.x), 120.0f);
        }
    }
    if (hot->curtain.present) {
        const Rect curtain = { (float)(hot->curtain.col * TILE_SIZE), (float)(hot->curtain.top_row * TILE_SIZE), (float)TILE_SIZE,
                               (float)((hot->curtain.bottom_row - hot->curtain.top_row + 1) * TILE_SIZE) };
        if (rect_overlaps(curtain, reach)) {
            hot_barrier_open(hot, &hot->curtain);
        }
    }
}

/* While it blows, a floating log runs faster the gust's way (and slower against it). */
static void shove_logs(Game *game, Rect reach)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        Mover *log = &game->hotsprings.movers.items[i];
        if (!log->active || log->kind != MOVER_CATWALK || !rect_overlaps((Rect){ log->pos.x, log->pos.y - 8.0f, log->width, 16.0f }, reach)) {
            continue;
        }
        const bool with_it = log->delta.x * (float)game->hotsprings.gust.dir > 0.0f;
        log->phase += (with_it ? 2.0f : -0.6f) * TICK_DT;
        if (log->phase < 0.0f) {
            log->phase += log->period;
        }
    }
}

void game_update_fan(Game *game)
{
    Player *player = &game->player;
    FanGust *gust = &game->hotsprings.gust;
    game->hotsprings.events = 0;
    for (int i = 0; i < MAX_HOT_FOGS; i++) {
        game->hotsprings.fog_clear[i] = maxf(game->hotsprings.fog_clear[i] - TICK_DT, 0.0f);
    }
    if (player->gliding && !game->hotsprings.was_gliding) {
        game->hotsprings.events |= HOT_EVENT_GLIDE;
    }
    game->hotsprings.was_gliding = player->gliding;
    if (player->fan_gust) {
        player->fan_gust = false;
        *gust = (FanGust){ .active = true, .charged = player->cannon_swirl, .pos = player_lantern_hand(player), .dir = (int)player->facing };
        game->hotsprings.events |= gust->charged ? HOT_EVENT_GUST_WIDE : HOT_EVENT_GUST;
    } else if (gust->active) {
        const float before = gust->age;
        gust->age += TICK_DT;
        gust->striking = before < FAN_STRIKE_DELAY && gust->age >= FAN_STRIKE_DELAY;
        gust->active = gust->age < (gust->charged ? FAN_CHARGED_TIME : FAN_GUST_TIME);
        if (gust->striking) {
            blow_things_about(game, reach_of(game));
        }
        shove_logs(game, reach_of(game));
    }
}
