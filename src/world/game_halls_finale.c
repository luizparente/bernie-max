/*
 * game_halls_finale.[ch] - See game_halls_finale.h.
 */
#include "world/game_halls_finale.h"

#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/game_stage_clear.h"

#define SHATTERED HALLS_MIRROR_BROKEN

static bool is_glass(HallsPropKind kind)
{
    return kind == QPROP_MIRROR || kind == QPROP_MIRROR_DOOR || kind == QPROP_MIRROR_LEDGE;
}

/* The nearest unbroken mirror on the screen, from the left. */
static HallsProp *next_mirror(Game *game)
{
    HallsProp *found = NULL;
    const float left = game->camera.x - 40.0f, right = game->camera.x + (float)game->view_w + 40.0f;
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &game->halls.props.items[i];
        if (p->active && is_glass(p->kind) && p->state != SHATTERED && p->x >= left && p->x <= right && (found == NULL || p->x < found->x)) {
            found = p;
        }
    }
    return found;
}

static void begin(Game *game)
{
    Halls *halls = &game->halls;
    halls->finale = true;
    halls->finale_time = 0.0f;
    courtiers_curtain(&halls->courtiers);
    const float floor = (float)(game->goal_row * TILE_SIZE);
    halls_event(halls, HEV_FINALE, (Vec2){ (float)(game->goal_col * TILE_SIZE), floor });
}

void game_update_halls_finale(Game *game)
{
    Halls *halls = &game->halls;
    if (!game_stage_cleared(game)) {
        return;
    }
    if (!halls->finale) {
        begin(game);
    }
    halls->finale_time += TICK_DT;
    if (halls->finale_time >= (float)(halls->broken + 1) * HALLS_SHATTER_GAP_TIME) {
        HallsProp *glass = next_mirror(game);
        if (glass != NULL) {
            glass->state = SHATTERED;
            glass->age = 0.0f;
            halls->broken++;
            halls_event(halls, HEV_MIRROR_BREAK, (Vec2){ glass->x, glass->y - glass->h / 2.0f });
        }
    }
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *p = &halls->props.items[i];
        if (p->active && is_glass(p->kind) && p->state == SHATTERED) {
            p->age += TICK_DT;
        }
    }
}
