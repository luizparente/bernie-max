/*
 * test_reach.c - Nothing is too high (reach.h): every ledge, moving platform, coin and captive of the last three stages is had with a single jump, no puzzle solved, and every ladder there is
 * climbed to its top and stepped off with the real controls.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "reach.h"
#include "test.h"
#include "world/game.h"

#define VIEW_W 320
#define SEEDS 2

static const LevelTheme k_themes[] = { LEVEL_THEME_CLOCKTOWER, LEVEL_THEME_HOTSPRINGS, LEVEL_THEME_HALLS };
#define THEMES ((int)(sizeof k_themes / sizeof k_themes[0]))

static void test_every_ledge_coin_and_captive_is_within_reach(void)
{
    for (int i = 0; i < THEMES; i++) {
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            const LevelParams params = level_params_for_theme(k_themes[i], 0.5f);
            static Level level;
            CHECK(level_generate(&level, &params, seed * 977u));
            const ReachReport report = reach_level(&level, stderr);
            CHECK(report.ledges == 0);
            CHECK(report.platforms == 0);
            CHECK(report.pickups == 0);
            level_free(&level);
        }
    }
}

static void hold(Game *game, uint32_t buttons, int ticks)
{
    static Input input;
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

/* Stands him at the ladder's foot, climbs, and steps off to the side the ledge is on. */
static bool climbs(Game *game, int col, int top, int foot)
{
    const float ledge = (float)((top + 1) * TILE_SIZE);                     /* a ladder stands a tile above its ledge */
    const int side = tilemap_is_support(&game->map, col + 1, top + 1) ? 1 : -1;
    game->player.body.pos = (Vec2){ (float)(col * TILE_SIZE) + 2.0f, (float)(foot * TILE_SIZE) - game->player.body.size.y };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    hold(game, 0, 2);
    hold(game, BUTTON_UP, 240);
    hold(game, 0, 10);
    hold(game, side > 0 ? BUTTON_RIGHT : BUTTON_LEFT, 14);
    hold(game, 0, 40);
    return game->player.on_ground && fabsf(game->player.body.pos.y + game->player.body.size.y - ledge) < 1.0f;
}

static void test_every_ladder_is_climbed_with_the_real_controls(void)
{
    int ladders = 0;
    for (int i = 0; i < THEMES; i++) {
        const LevelParams params = level_params_for_theme(k_themes[i], 0.5f);
        static Game game;
        CHECK(game_init(&game, VIEW_W, 977u, &params));
        for (int col = 1; col < game.map.cols - 1; col++) {
            for (int row = 1; row < game.map.rows; row++) {
                if (tilemap_get(&game.map, col, row) != TILE_LADDER || tilemap_get(&game.map, col, row - 1) == TILE_LADDER) {
                    continue;
                }
                int foot = row;
                while (tilemap_get(&game.map, col, foot) == TILE_LADDER) {
                    foot++;
                }
                if (!tilemap_is_support(&game.map, col, foot)) {
                    continue;                                   /* (a ladder that hangs over water or a drop: caught on the way, not climbed from its foot) */
                }
                static Game fresh;                              /* a game of its own for each ladder, with nobody about */
                CHECK(game_init(&fresh, VIEW_W, 977u, &params));
                memset(&fresh.hotsprings.macaques, 0, sizeof fresh.hotsprings.macaques);
                memset(&fresh.hotsprings.wisps, 0, sizeof fresh.hotsprings.wisps);
                memset(&fresh.clocktower.beetles, 0, sizeof fresh.clocktower.beetles);
                const bool up = climbs(&fresh, col, row, foot);
                if (!up) {
                    fprintf(stderr, "  ladder at col %d, rows %d-%d, theme %d: left at x %.0f feet %.0f\n", col, row, foot - 1, (int)k_themes[i], (double)fresh.player.body.pos.x,
                            (double)(fresh.player.body.pos.y + fresh.player.body.size.y));
                }
                game_free(&fresh);
                CHECK(up);
                ladders++;
            }
        }
        game_free(&game);
    }
    CHECK(ladders > 6);
}

void test_reach(void)
{
    test_every_ledge_coin_and_captive_is_within_reach();
    test_every_ladder_is_climbed_with_the_real_controls();
}
