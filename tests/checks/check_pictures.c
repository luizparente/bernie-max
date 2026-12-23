/*
 * check_pictures.c - Every creature of tests/foes.h, painted alone: it shows, it is one connected piece (no loose tooth, no detached arm), it stands on the
 * floor if it walks (its deepest frame stands on it: not sunk, and not hovering for good), and no pose reaches the edge of its painter's box (nothing is cut off). The box test sees only painters built
 * on render/shape_canvas, and of a painter that uses it several times, only the last shape.
 */
#include <stdio.h>

#include "../foes.h"
#include "checks.h"
#include "core/tuning.h"
#include "painters.h"
#include "render/shape_canvas.h"
#include "world/level_builder.h"

/* The creatures that walk: their lowest painted row is the one on the floor. */
static bool walks(int kind)
{
    switch (kind) {
    case FOE_BAT: case FOE_BURROWER: case FOE_GULL: case FOE_PARROT: case FOE_SWOOPER: case FOE_KITE: case FOE_PIRANHA: case FOE_CUCKOO: case FOE_ROLLER: case FOE_WISP: case FOE_PRISM_SPRITE: case FOE_GHOST: return false;
    default: return true;
    }
}

static void ask(int kind, const char *rule, bool ok, const char *why, const Mask *mask)
{
    char id[96];
    snprintf(id, sizeof id, "picture:%s:%s", foe_info(kind)->name, rule);
    if (!ok) {
        mask_save(mask, id);
    }
    check_rule(id, ok, why);
}

typedef struct Look {
    bool drawn, cut;
    int stray, low, high;           /* the worst stray count; the lowest rows seen, furthest down and furthest up */
} Look;

static Mask g_worst_stray, g_worst_floor, g_worst_cut;

static Look look_at(Shot *shot, int kind, Pose pose)
{
    static Mask mask;
    static const int k_idle[] = { 0, 6, 12, 18, 24, 30 }, k_after[] = { 2, 8 };
    const int *ticks = pose == POSE_IDLE ? k_idle : k_after;
    const int frames = pose == POSE_IDLE ? 6 : (pose == POSE_STRUCK ? 2 : 1);
    Look look = { .drawn = true, .low = -1000, .high = 1000 };
    int worst_off = -1;
    for (int i = 0; i < frames; i++) {
        Game game;
        pose_creature(&game, kind, pose, ticks[i]);
        shape_begin(0);                                     /* an empty shape clears the "touched the edge" flag */
        shape_end(shot->renderer, -10, -10, 0u, 0);
        creature_mask(shot, kind, &game, &mask);
        game_free(&game);
        if (mask_empty(&mask)) {
            if (i == 0) {                                    /* (later, a piranha has dropped back under the water) */
                look.drawn = false;
                g_worst_stray = mask;
            }
            continue;
        }
        if (shape_touched_edge()) {
            look.cut = true;
            g_worst_cut = mask;
        }
        const int stray = mask_stray(&mask);
        if (stray > look.stray) {
            look.stray = stray;
            g_worst_stray = mask;
        }
        const SDL_Rect bounds = mask_bounds(&mask);
        const int low = bounds.y + bounds.h - 1 - (int)FOE_FLOOR_Y;     /* -1: the row just above the floor */
        look.low = low > look.low ? low : look.low;
        look.high = low < look.high ? low : look.high;
        const int off = low > 0 ? low : 0;
        if (off > worst_off) {
            worst_off = off;
            g_worst_floor = mask;
        }
    }
    return look;
}

/* A toad sitting in the water, every frame of it facing both ways: below the pool's lip its painting stays over the water, none of it on the rock at either side. */
static void check_toad_in_its_pool(Shot *shot)
{
    static const struct { GeyserToadState state; int ticks; } k_states[] = { { TOAD_SITTING, 150 }, { TOAD_INFLATING, 42 }, { TOAD_SPITTING, 27 }, { TOAD_STRUCK, 12 } };
    static Mask mask;
    const int feet = 204, lip = BASE_SURFACE_ROW * TILE_SIZE, middle = SHOT_W / 2;
    Game game;
    pose_creature(&game, FOE_TOAD, POSE_IDLE, 0);
    game.camera.x = 0.0f;
    GeyserToad *toad = &game.hotsprings.toads.items[0];
    toad->body.pos = (Vec2){ (float)middle - toad->body.size.x / 2.0f, (float)feet - toad->body.size.y };
    int worst = 0;
    for (size_t s = 0; s < sizeof k_states / sizeof k_states[0]; s++) {
        for (int tick = 0; tick < k_states[s].ticks; tick += 3) {
            for (int facing = -1; facing <= 1; facing += 2) {
                toad->state = k_states[s].state;
                toad->timer = (float)tick / 60.0f;
                toad->facing = facing;
                creature_on_screen(shot, FOE_TOAD, &game, &mask);
                for (int y = lip; y < SHOT_H; y++) {
                    for (int x = 0; x < SHOT_W; x++) {
                        if (!mask.on[y * SHOT_W + x]) {
                            continue;
                        }
                        const int over = x < middle - TOAD_ART_HALF_PX ? middle - TOAD_ART_HALF_PX - x : x - (middle + TOAD_ART_HALF_PX - 1);
                        if (over > worst) {
                            worst = over;
                            g_worst_cut = mask;
                        }
                    }
                }
            }
        }
    }
    game_free(&game);
    char why[96];
    snprintf(why, sizeof why, "it reaches %d px over the rock beside its pool", worst);
    ask(FOE_TOAD, "in-its-pool", worst == 0, why, &g_worst_cut);
}

void check_pictures(void)
{
    static Shot shot;
    if (!shot_open(&shot)) {
        check_rule("picture:renderer", false, SDL_GetError());
        return;
    }
    for (int kind = 0; kind < FOE_ALL; kind++) {
        char why[128];
        const Look idle = look_at(&shot, kind, POSE_IDLE);
        ask(kind, "drawn", idle.drawn, "its first frame paints nothing", &g_worst_stray);
        snprintf(why, sizeof why, "%d pixel(s) come loose from the body", idle.stray);
        ask(kind, "one-piece", idle.stray == 0, why, &g_worst_stray);
        ask(kind, "box", !idle.cut, "a pose reaches the edge of the painter's box: it is cut off", &g_worst_cut);
        if (walks(kind)) {
            snprintf(why, sizeof why, "its lowest row is %+d..%+d from the floor (0 is the floor's first row, -1 stands on it)", idle.high, idle.low);
            ask(kind, "floor", idle.low == -1 || idle.low == 0, why, &g_worst_floor);   /* a hop is fine: at its deepest it stands on the floor (its ink on the first row), never in it */
        }
        const Look struck = look_at(&shot, kind, POSE_STRUCK);
        ask(kind, "box-struck", !struck.cut, "struck, it reaches the edge of the painter's box", &g_worst_cut);
        const Look frozen = look_at(&shot, kind, POSE_FROZEN);
        ask(kind, "box-frozen", !frozen.cut, "frozen, it reaches the edge of the painter's box", &g_worst_cut);
    }
    check_toad_in_its_pool(&shot);
    shot_close(&shot);
}
