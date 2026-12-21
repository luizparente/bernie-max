/*
 * check_pictures.c - Every creature of tests/foes.h, painted alone: it shows, it is one connected piece (no loose tooth, no detached arm), it stands on the
 * floor if it walks (its deepest frame stands on it: not sunk, and not hovering for good), and no pose reaches the edge of its painter's box (nothing is cut off). The box test sees only painters built
 * on render/shape_canvas, and of a painter that uses it several times, only the last shape.
 */
#include <stdio.h>

#include "../foes.h"
#include "checks.h"
#include "painters.h"
#include "render/shape_canvas.h"

/* The creatures that walk: their lowest painted row is the one on the floor. */
static bool walks(int kind)
{
    switch (kind) {
    case FOE_BAT: case FOE_BURROWER: case FOE_GULL: case FOE_PARROT: case FOE_SWOOPER: case FOE_KITE: case FOE_PIRANHA: case FOE_ROLLER: return false;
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
    shot_close(&shot);
}
