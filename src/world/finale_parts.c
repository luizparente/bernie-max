/*
 * finale_parts.c - See finale_parts.h.
 */
#include "world/finale_parts.h"

#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "world/game_barney.h"
#include "world/game_claire.h"
#include "world/game_sleigh_ride.h"
#include "world/level_finale.h"

#define HOLE_STEPS_COLS 10          /* this short of the Halls' doors */

typedef enum PartId {
    PART_DARK_HOLE,
    PART_SECRET_CHAMBER,
    PART_WITCH_FIGHT,
    PART_WITCH_SHOWDOWN,
    PART_SLEIGH_RIDE,
    PART_THE_END,
    PART_COUNT
} PartId;

static const struct {
    const char *key, *stage;
} k_parts[PART_COUNT] = {
    [PART_DARK_HOLE] = { "dark-hole", "snow-queens-halls" },      [PART_SECRET_CHAMBER] = { "secret-chamber", "catacombs" },
    [PART_WITCH_FIGHT] = { "witch-fight", "catacombs" },          [PART_WITCH_SHOWDOWN] = { "witch-showdown", "cold-cemetery" },
    [PART_SLEIGH_RIDE] = { "sleigh-ride", "cold-cemetery" },      [PART_THE_END] = { "the-end", "cold-cemetery" },
};

static int find(const char *part)
{
    for (int i = 0; part != NULL && i < PART_COUNT; i++) {
        if (strcmp(k_parts[i].key, part) == 0) {
            return i;
        }
    }
    return -1;
}

const char *finale_part_stage_key(const char *part)
{
    const int at = find(part);
    return at < 0 ? NULL : k_parts[at].stage;
}

/* Stands him (and his sister beside him) on the floor `floor_y` at column `col`. */
static void stand_at(Game *game, int col, float floor_y)
{
    Body *body = &game->player.body;
    body->pos = (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE - body->size.x / 2.0f, floor_y - body->size.y };
    body->vel = (Vec2){ 0.0f, 0.0f };
    game->player.dropping_in = false;
    game->player.invulnerable_timer = 0.0f;
    game->safe_feet = (Vec2){ body->pos.x + body->size.x / 2.0f, floor_y };
    game->safe_row = (int)(floor_y / (float)TILE_SIZE);
    camera_snap(&game->camera, game->safe_feet.x, game->view_w, game->map.cols * TILE_SIZE);
    if (game->claire.present) {
        game_bring_claire(game);
    }
    if (game->barney.present) {
        game_bring_barney(game);
    }
}

/* On the flat ground of one of the ending's own levels at or before column `col`. */
static void put_at(Game *game, int col)
{
    float floor_y = game->spawn.y;
    while (col > 2 && !level_finale_flat(&game->map, col, 2, &floor_y)) {
        col--;
    }
    stand_at(game, col, floor_y);
}

void finale_part_apply(Game *game, const char *part)
{
    Finale *f = &game->finale;
    switch (find(part)) {
    case PART_DARK_HOLE:
        stand_at(game, game->goal_col - HOLE_STEPS_COLS, (float)(game->goal_row * TILE_SIZE));        /* (the Halls' last floor is flat) */
        game_bring_claire(game);                                                                      /* (a test run has no save to carry her in) */
        break;
    case PART_SECRET_CHAMBER:
        put_at(game, f->chamber_col - 3);
        break;
    case PART_WITCH_FIGHT:
        put_at(game, f->chamber_col + 6);
        f->locked = true;
        f->camera_floor = game->camera.x;
        witch_boss_enter(&f->witch);
        f->witch.pos = (Vec2){ f->witch.to.x, f->witch.to.y };
        witch_boss_fight(&f->witch);
        f->santa_act = SANTA_ACT_STAND;
        finale_go(f, FIN_FIGHT);
        break;
    case PART_WITCH_SHOWDOWN:
        put_at(game, f->chamber_col - 3);
        break;
    case PART_SLEIGH_RIDE:
        game_sleigh_ride_begin(game);
        break;
    case PART_THE_END:
        game_sleigh_ride_begin(game);
        f->events |= FINEV_THE_END;
        finale_go(f, FIN_THE_END);
        break;
    default:
        break;
    }
}
