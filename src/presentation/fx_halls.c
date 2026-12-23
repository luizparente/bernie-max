/*
 * fx_halls.[ch] - The Snow Queen's Halls' effects (see fx_halls.h).
 */
#include "presentation/fx_halls.h"

#include <stddef.h>

#include "core/rng.h"
#include "presentation/fx_emit.h"

#define SNOW_PER_TICK   2
#define SNOW_DRIFT      34.0f       /* px/s: the snow that falls inside at the end */
#define SNOW_LIFE       3.0f
#define COUNT3          3

static const Tint k_glass[COUNT3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
static const Tint k_porcelain[COUNT3] = { TINT_SNOW, TINT_FEATHER, TINT_MAGIC_VIOLET };
static const Tint k_rainbow[COUNT3] = { TINT_MAGIC_PINK, TINT_GOLD, TINT_ICE };
static const Tint k_light[COUNT3] = { TINT_SNOW, TINT_GOLD, TINT_MAGIC_VIOLET };

/* What one event of the palace looks like: flecks that fall and sparkles that twinkle. */
typedef struct Look {
    const Tint *tints;
    int flecks;
    int sparkles;
    float speed;
} Look;

static void show(Fx *fx, const Look *look, Vec2 at)
{
    if (look->flecks > 0) {
        fx_emit_burst(fx, PARTICLE_FLECK, look->tints, COUNT3, at, look->flecks, look->speed, 0.8f);
    }
    if (look->sparkles > 0) {
        fx_emit_burst(fx, PARTICLE_SPARKLE, look->tints, COUNT3, at, look->sparkles, look->speed * 0.6f, 0.7f);
    }
}

static void palace(Fx *fx, const Game *game)
{
    static const Look k_looks[HEV_COUNT] = {
        [HEV_PANEL_WARN] = { k_rainbow, 0, 3, 40.0f },
        [HEV_PANEL_SLAM] = { k_glass, 8, 0, 70.0f },
        [HEV_LEVER] = { k_light, 0, 6, 60.0f },
        [HEV_SOCKET] = { k_rainbow, 0, 22, 130.0f },
        [HEV_BRIDGE] = { k_rainbow, 0, 16, 90.0f },
        [HEV_SHATTER] = { k_glass, 24, 8, 140.0f },
        [HEV_COIN] = { k_light, 0, 5, 50.0f },
        [HEV_ICICLE] = { k_glass, 8, 2, 70.0f },
        [HEV_SPIKES] = { k_glass, 6, 0, 60.0f },
        [HEV_WARP] = { k_rainbow, 0, 12, 90.0f },
        [HEV_LOFT] = { k_rainbow, 0, 20, 100.0f },
        [HEV_MIRROR_BREAK] = { k_light, 26, 20, 160.0f },
    };
    for (int i = 0; i < game->halls.event_count; i++) {
        const HallsEvent *event = &game->halls.events[i];
        if (k_looks[event->what].tints != NULL) {
            show(fx, &k_looks[event->what], event->at);
        }
    }
}

static Vec2 middle_of(const Body *body)
{
    return fx_vec2(body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y / 2.0f);
}

static void court(Fx *fx, const Game *game)
{
    static const Look k_porcelain_off = { k_porcelain, 14, 5, 130.0f };
    static const Look k_crystal_off = { k_rainbow, 12, 8, 120.0f };
    static const Look k_crack = { k_glass, 10, 3, 100.0f };
    static const Look k_burst = { k_glass, 40, 14, 180.0f };
    for (int i = 0; i < MAX_COURTIERS; i++) {
        const Courtier *c = &game->halls.courtiers.items[i];
        if (c->active && (c->events & COURTIER_EVENT_STRUCK)) {
            show(fx, &k_porcelain_off, middle_of(&c->body));
        }
    }
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        const PrismSprite *s = &game->halls.prisms.items[i];
        if (s->active && (s->events & PRISM_EVENT_STRUCK)) {
            show(fx, &k_crystal_off, middle_of(&s->body));
        }
    }
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        const GlassSentinel *g = &game->halls.sentinels.items[i];
        if (!g->active) {
            continue;
        }
        if (g->events & SENTINEL_EVENT_HURT) {
            show(fx, &k_crack, middle_of(&g->body));
        }
        if (g->events & SENTINEL_EVENT_STRUCK) {
            show(fx, &k_burst, middle_of(&g->body));
        }
        if (g->events & (SENTINEL_EVENT_STEP | SENTINEL_EVENT_STAMP)) {
            const float feet = g->body.pos.y + g->body.size.y;
            fx_emit_dust(fx, fx_vec2(g->body.pos.x + g->body.size.x / 2.0f, feet), g->events & SENTINEL_EVENT_STAMP ? 12 : 3, 20.0f, 6.0f);
        }
    }
}

void fx_observe_halls(Fx *fx, const Game *game)
{
    if (!game->halls.present) {
        return;
    }
    palace(fx, game);
    court(fx, game);
    for (int i = 0; game->halls.finale && i < SNOW_PER_TICK; i++) {              /* soft snow falls inside */
        const Vec2 at = fx_vec2(game->camera.x + rng_float(&fx->rng, 0.0f, (float)game->view_w), rng_float(&fx->rng, 0.0f, 40.0f));
        fx_emit(fx, PARTICLE_SPARKLE, TINT_SNOW, at, fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f), SNOW_DRIFT), SNOW_LIFE);
    }
}
