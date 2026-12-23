/*
 * test_foot_snow.c - What stands on the floor in front of the creatures hides their feet (the user, 2026-12-23: a gumdrop's feet showed under a spring and under the spikes): the frame is the same with the creature
 * there or not in the floor's rows under each thing, the ground painted again is the stage's own in every stage, and Bernie's shadow is kept.
 */
#include <stdint.h>
#include <string.h>

#include "core/config.h"
#include "presentation/fx.h"
#include "render/draw_foot_snow.h"
#include "render/draw_tiles.h"
#include "render/render.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/stage.h"

#define WIDE 398
#define ROWS 4

static SDL_Surface *g_target;
static SDL_Renderer *g_renderer;
static SpriteSheet g_sheet;
static Game g_game;
static Fx g_fx;

static Uint32 pixel(int x, int y)
{
    return ((const Uint32 *)g_target->pixels)[y * (g_target->pitch / 4) + x] & 0xffffffu;
}

static void floor_strip(Vec2 feet, int left, int right, Uint32 *out)
{
    const int origin = -(int)(g_game.camera.x + 0.5f);
    for (int dy = 0; dy < ROWS; dy++) {
        for (int dx = left; dx < right; dx++) {
            *out++ = pixel(origin + (int)feet.x + dx, (int)feet.y + dy);
        }
    }
}

/* The floor under a thing, with a gumdrop walking behind it and without one: the same pixels. */
static void hides_the_feet(Vec2 feet, int left, int right, float behind)
{
    Uint32 with[ROWS * 40];
    Uint32 without[ROWS * 40];
    Grunt *grunt = &g_game.grunts.items[0];
    for (int i = 0; i < MAX_GRUNTS; i++) {
        g_game.grunts.items[i].active = false;
    }
    g_game.camera.x = feet.x - 100.0f;
    render_game(g_renderer, &g_sheet, &g_game, &g_fx, false);
    floor_strip(feet, left, right, without);
    grunt->active = true;
    grunt->state = GRUNT_WALKING;
    grunt->walk_distance = 0.0f;
    grunt->body.pos.x = feet.x + behind - grunt->body.size.x / 2.0f;
    grunt->body.pos.y = feet.y - grunt->body.size.y;
    render_game(g_renderer, &g_sheet, &g_game, &g_fx, false);
    floor_strip(feet, left, right, with);
    CHECK(memcmp(with, without, (size_t)(ROWS * (right - left)) * sizeof with[0]) == 0);
}

static void under_everything_that_stands_in_the_village(const StageList *list)
{
    CHECK(game_init_stage(&g_game, WIDE, stage_at(list, stage_find(list, "gingerbread-village")), 7));
    CHECK(g_game.springs.items[0].active && g_game.spikes.items[0].active && g_game.villagers.items[0].active && g_game.grunts.items[0].body.size.x > 0.0f);
    hides_the_feet(g_game.springs.items[0].feet, -6, 7, -4.0f);
    hides_the_feet(g_game.spikes.items[0].feet, 0, TILE_SIZE, 8.0f);
    hides_the_feet(g_game.villagers.items[0].feet, -7, 8, 3.0f);
    g_game.canes.items[0] = (Cane){ .active = true, .base = g_game.villagers.items[0].feet };      /* (a planted cane, where the captive stood) */
    g_game.villagers.items[0].active = false;
    hides_the_feet(g_game.canes.items[0].base, -2, 3, 0.0f);
}

/* In every stage the cover is the stage's own ground: painting it over the bare ground changes nothing (but the odd glint it winks out). */
static void the_stage_own_ground(const StageList *list)
{
    static Uint32 bare[WIDE * SCREEN_H];
    for (int s = 0; s < list->count; s++) {
        CHECK(game_init_stage(&g_game, WIDE, stage_at(list, s), 7));
        g_game.spikes.items[0] = (Spike){ .active = true, .tiles = 2, .feet = { 0.0f, 0.0f } };
        for (int row = 1; row < g_game.map.rows; row++) {
            if (tilemap_get(&g_game.map, 3, row) == TILE_GROUND) {
                g_game.spikes.items[0].feet = (Vec2){ 3.0f * TILE_SIZE, (float)(row * TILE_SIZE) };
                break;
            }
        }
        SDL_SetRenderDrawColor(g_renderer, 255, 0, 255, 255);
        SDL_RenderClear(g_renderer);
        draw_tiles(g_renderer, &g_sheet, &g_fx, &g_game.map, 0, WIDE, 0.0f, g_game.params.theme);
        memcpy(bare, g_target->pixels, sizeof bare);
        draw_foot_snow(g_renderer, &g_sheet, &g_game, 0, WIDE, false);
        int changed = 0;
        for (int i = 0; i < WIDE * SCREEN_H; i++) {
            const int x = i % WIDE;
            const int y = i / WIDE;
            const Vec2 at = g_game.spikes.items[0].feet;
            const bool under = x >= (int)at.x - 1 && x < (int)at.x + 2 * TILE_SIZE + 1 && y >= (int)at.y && y < (int)at.y + ROWS;
            changed += under && pixel(x, y) != (bare[i] & 0xffffffu) ? 1 : 0;
        }
        CHECK(changed <= 4);
    }
}

/* The ground painted again does not take his shadow with it; and what is off the screen is left alone. */
static void his_shadow_stays(const StageList *list)
{
    CHECK(game_init_stage(&g_game, WIDE, stage_at(list, stage_find(list, "gingerbread-village")), 7));
    const Vec2 at = g_game.spikes.items[0].feet;
    g_game.player.body.pos.x = at.x + 4.0f;
    g_game.player.body.pos.y = at.y - g_game.player.body.size.y;
    const int origin = 100 - (int)at.x;
    SDL_SetRenderDrawColor(g_renderer, 255, 0, 255, 255);
    SDL_RenderClear(g_renderer);
    draw_foot_snow(g_renderer, &g_sheet, &g_game, origin, WIDE, false);
    Uint32 bare[ROWS * TILE_SIZE];
    for (int i = 0; i < ROWS * TILE_SIZE; i++) {
        bare[i] = pixel(100 + i % TILE_SIZE, (int)at.y + i / TILE_SIZE);
    }
    draw_foot_snow(g_renderer, &g_sheet, &g_game, origin, WIDE, true);
    int darker = 0;
    for (int i = 0; i < ROWS * TILE_SIZE; i++) {
        darker += pixel(100 + i % TILE_SIZE, (int)at.y + i / TILE_SIZE) != bare[i] ? 1 : 0;
    }
    CHECK(darker > 0);
    SDL_SetRenderDrawColor(g_renderer, 255, 0, 255, 255);
    SDL_RenderClear(g_renderer);
    draw_foot_snow(g_renderer, &g_sheet, &g_game, -100000, WIDE, false);
    CHECK(pixel(100, (int)at.y) == 0xff00ffu);
}

void test_no_feet_show_under_what_stands(void)
{
    g_target = SDL_CreateRGBSurfaceWithFormat(0, WIDE, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888);
    g_renderer = SDL_CreateSoftwareRenderer(g_target);
    CHECK(sprites_create(&g_sheet, g_renderer, WIDE));
    fx_init(&g_fx, WIDE, 1u);
    const StageList list = stage_list();
    under_everything_that_stands_in_the_village(&list);
    the_stage_own_ground(&list);
    his_shadow_stays(&list);
    sprites_destroy(&g_sheet);
    SDL_DestroyRenderer(g_renderer);
    SDL_FreeSurface(g_target);
}
