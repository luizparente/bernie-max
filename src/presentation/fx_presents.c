/*
 * fx_presents.[ch] - Floating presents: hover, glow, smoke, and dipping under
 *   weight.
 */
#include "presentation/fx_presents.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "presentation/fx_emit.h"

#define HOVER_AMPLITUDE_PX   1.4f

#define HOVER_PERIOD_S       3.4f

#define DIP_WEIGHT_PX        2.0f    /* Bernie's weight pushes a present down this far */

#define DIP_LANDING_KICK     16.0f   /* px/s given as someone steps on */

#define DIP_STIFFNESS        300.0f  /* a little under-damped: it settles with a nudge */

#define DIP_DAMPING          15.0f

#define DIP_CALM_PER_S       4.0f

#define SMOKE_PERIOD_S       FX_PRESENT_SMOKE_PERIOD_S

#define SMOKE_RISE_PX_S      FX_PRESENT_SMOKE_RISE_PX_S

bool fx_present_floats(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row) == TILE_PRESENT &&
           !tile_type_is_solid(tilemap_get(map, col, row + 1));
}

static uint32_t cell_hash(int col, int row, uint32_t salt)
{
    return rng_hash((uint32_t)col * 7919u + (uint32_t)row * 104729u + salt);
}

/* Each present hovers on its own beat, a touch faster or slower than the next. */
static float hover_phase(int col, int row)
{
    return (float)(cell_hash(col, row, 0x40e4u) & 1023u) / 1024.0f;
}

static float hover_period(int col, int row)
{
    const float spread = (float)(cell_hash(col, row, 0x9e3u) & 255u) / 255.0f;
    return HOVER_PERIOD_S * (0.85f + 0.3f * spread);
}

static const PresentDip *find_dip(const Fx *fx, int col, int row)
{
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        if (fx->dips[i].active && fx->dips[i].col == col &&
            fx->dips[i].row == row) {
            return &fx->dips[i];
        }
    }
    return NULL;
}

float fx_present_lift(const Fx *fx, int col, int row)
{
    const float turns = fx->time / hover_period(col, row) + hover_phase(col, row);
    float hover = HOVER_AMPLITUDE_PX * sinf(turns * 6.2831853f);
    float depth = 0.0f;
    const PresentDip *dip = find_dip(fx, col, row);
    if (dip != NULL) {
        hover *= 1.0f - dip->calm;      /* the weight steadies it */
        depth = dip->depth;
    }
    return hover + depth;
}

/* The floating presents `body` stands on: columns [*first, *last] of `*row`. */
static bool underfoot(const Fx *fx, const TileMap *map, Rect body, int *first,
                      int *last, int *row)
{
    (void)fx;
    const float feet = body.y + body.h;
    const int r = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    if (fabsf(feet - (float)(r * TILE_SIZE)) > 1.0f) {
        return false;                   /* not resting on a tile's top */
    }
    *row = r;
    *first = (int)floorf(body.x / (float)TILE_SIZE);
    *last = (int)floorf((body.x + body.w - 0.01f) / (float)TILE_SIZE);
    return *last >= *first && map != NULL;
}

float fx_support_lift(const Fx *fx, const TileMap *map, Rect body)
{
    int first, last, row;
    if (!underfoot(fx, map, body, &first, &last, &row)) {
        return 0.0f;
    }
    bool found = false;
    float lift = 0.0f;
    for (int col = first; col <= last; col++) {
        if (fx_present_floats(map, col, row)) {
            const float here = fx_present_lift(fx, col, row);
            lift = found && lift > here ? lift : here;
            found = true;
        }
    }
    return lift;
}

static PresentDip *dip_for(Fx *fx, int col, int row)
{
    PresentDip *free_slot = NULL;
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        PresentDip *dip = &fx->dips[i];
        if (dip->active && dip->col == col && dip->row == row) {
            return dip;
        }
        if (!dip->active && free_slot == NULL) {
            free_slot = dip;
        }
    }
    if (free_slot != NULL) {
        *free_slot = (PresentDip){ .active = true, .col = col, .row = row };
    }
    return free_slot;
}

/* Puts `weight` px of load on every floating present `body` stands on. */
static void load_presents(Fx *fx, const Game *game, Rect body, float weight)
{
    int first, last, row;
    if (!underfoot(fx, &game->map, body, &first, &last, &row)) {
        return;
    }
    for (int col = first; col <= last; col++) {
        if (!fx_present_floats(&game->map, col, row)) {
            continue;
        }
        PresentDip *dip = dip_for(fx, col, row);
        if (dip == NULL) {
            continue;
        }
        if (!dip->loaded && !dip->was_loaded) {
            dip->vel += DIP_LANDING_KICK;   /* stepping on is a little push */
        }
        dip->loaded = true;
        dip->target = dip->target > weight ? dip->target : weight;
    }
}

void fx_observe_presents(Fx *fx, const Game *game)
{
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        fx->dips[i].was_loaded = fx->dips[i].loaded;
        fx->dips[i].loaded = false;
        fx->dips[i].target = 0.0f;
    }
    const Player *player = &game->player;
    if (player->on_ground) {
        load_presents(fx, game, body_rect(&player->body), DIP_WEIGHT_PX);
    }
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        if (penguin->active && penguin->state != PENGUIN_FLYING) {
            load_presents(fx, game, body_rect(&penguin->body),
                          DIP_WEIGHT_PX * penguin->body.size.y / PLAYER_HEIGHT);
        }
    }
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        PresentDip *dip = &fx->dips[i];
        if (!dip->active) {
            continue;
        }
        const float accel = DIP_STIFFNESS * (dip->target - dip->depth) -
                            DIP_DAMPING * dip->vel;
        dip->vel += accel * TICK_DT;
        dip->depth += dip->vel * TICK_DT;
        dip->calm += (dip->loaded ? DIP_CALM_PER_S : -DIP_CALM_PER_S) * TICK_DT;
        dip->calm = dip->calm < 0.0f ? 0.0f : (dip->calm > 1.0f ? 1.0f : dip->calm);
        const bool broken = tilemap_get(&game->map, dip->col, dip->row) != TILE_PRESENT;
        if (broken || (!dip->loaded && dip->calm <= 0.0f &&
                       fabsf(dip->depth) < 0.03f && fabsf(dip->vel) < 0.5f)) {
            dip->active = false;
        }
    }

    /* Smoke: each floating present on screen lets a wisp go now and then. */
    const int first = (int)floorf((game->camera.x - 16.0f) / (float)TILE_SIZE);
    const int last = (int)floorf((game->camera.x + (float)game->view_w + 16.0f) /
                                 (float)TILE_SIZE);
    for (int col = first < 0 ? 0 : first; col <= last && col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            if (!fx_present_floats(&game->map, col, row)) {
                continue;
            }
            const float period = SMOKE_PERIOD_S * hover_period(col, row) / HOVER_PERIOD_S;
            const float offset = hover_phase(col, row);
            const float then = (fx->time - TICK_DT) / period + offset;
            const float now = fx->time / period + offset;
            if ((int)floorf(then) == (int)floorf(now)) {
                continue;
            }
            const int variant = tile_variant(col, row, PRESENT_VARIANTS);
            fx_emit(fx, PARTICLE_SMOKE, (Tint)(TINT_BOX_0 + variant),
                 fx_vec2((float)(col * TILE_SIZE + TILE_SIZE / 2) +
                          rng_float(&fx->rng, -3.0f, 3.0f),
                      (float)(row * TILE_SIZE) + fx_present_lift(fx, col, row)),
                 fx_vec2(rng_float(&fx->rng, -2.0f, 2.0f),
                      -SMOKE_RISE_PX_S * rng_float(&fx->rng, 0.8f, 1.2f)),
                 rng_float(&fx->rng, 1.6f, 2.2f));
        }
    }
}
