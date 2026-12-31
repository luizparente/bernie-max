/*
 * test_barney_draw.c - Barney painted in the running game: always in front of Bernie, of Claire and of what Bernie holds (the user, 2026-12-31), in his cell until he is out of it, not
 * seen in the plane's sky, and under the water when he falls in.
 */
#include <string.h>

#include "core/config.h"
#include "render/draw_barney.h"
#include "render/render.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/stage.h"

#define W 480
#define H 224
#define BLANK 0x123456u

typedef struct Screen {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    Fx fx;
} Screen;

static Screen g_screen;
static Game g_game;
static Uint32 g_alone[W * H];

static void open_stage(const char *key)
{
    const StageList stages = stage_list();
    CHECK(game_init_stage(&g_game, W, stage_at(&stages, stage_find(&stages, key)), 7u));
    carry_apply(&g_game, &(Carry){ .claire = true, .barney = true });
}

static const Uint32 *pixels(void)
{
    return g_screen.surface->pixels;
}

/* Him alone on a blank screen where he stands in the game; how many pixels he has. */
static int paint_him_alone(float time)
{
    SDL_SetRenderDrawColor(g_screen.renderer, 0x12, 0x34, 0x56, 255);
    SDL_RenderClear(g_screen.renderer);
    draw_barney(g_screen.renderer, &g_screen.sheet, &g_game, -(int)g_game.camera.x, time);
    memcpy(g_alone, pixels(), sizeof g_alone);
    int count = 0;
    for (int i = 0; i < W * H; i++) {
        count += (g_alone[i] & 0xffffffu) != BLANK ? 1 : 0;
    }
    return count;
}

/* How many of his pixels the screen shows as they are. */
static int his_pixels_shown(void)
{
    int count = 0;
    for (int i = 0; i < W * H; i++) {
        count += (g_alone[i] & 0xffffffu) != BLANK && ((g_alone[i] ^ pixels()[i]) & 0xffffffu) == 0 ? 1 : 0;
    }
    return count;
}

/* The same tick with the two of them on his spot, and with neither there: every pixel of his is the same in both. */
static void test_he_is_in_front_of_bernie_and_claire_and_what_bernie_holds(void)
{
    static const char *const k_stages[2] = { "snow-fort", "snow-queens-halls" };
    static Uint32 without[W * H];
    for (int s = 0; s < 2; s++) {
        open_stage(k_stages[s]);
        fx_init(&g_screen.fx, W, 3u);
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 30; i++) {
            game_update(&g_game, &input);
            fx_update(&g_screen.fx, &g_game);
        }
        g_game.player.sword_hits = 3;
        Body *him = &g_game.player.body;
        g_game.barney.feet = (Vec2){ him->pos.x + him->size.x / 2.0f, him->pos.y + him->size.y };
        g_game.claire.player.body.pos = (Vec2){ him->pos.x, him->pos.y + him->size.y - g_game.claire.player.body.size.y };
        const int all = paint_him_alone(g_screen.fx.time);
        CHECK(all > 150);
        him->pos.x += 120.0f;
        g_game.claire.present = false;
        render_world(g_screen.renderer, &g_screen.sheet, &g_game, &g_screen.fx);
        memcpy(without, pixels(), sizeof without);
        him->pos.x -= 120.0f;
        g_game.claire.present = true;
        render_world(g_screen.renderer, &g_screen.sheet, &g_game, &g_screen.fx);
        int same = 0;
        for (int i = 0; i < W * H; i++) {
            same += (g_alone[i] & 0xffffffu) != BLANK && ((without[i] ^ pixels()[i]) & 0xffffffu) == 0 ? 1 : 0;
        }
        CHECK(same == all);
        game_free(&g_game);
    }
}

static void test_he_is_not_in_the_sky(void)
{
    open_stage("aurora-ridge");
    CHECK(g_game.barney.present && paint_him_alone(0.0f) == 0);
    game_free(&g_game);
}

static void test_falling_he_goes_under_the_water(void)
{
    open_stage("glimmer-lake");
    fx_init(&g_screen.fx, W, 3u);
    int col = 20;
    while (col < g_game.map.cols - 40 && tilemap_is_solid(&g_game.map, col, g_game.map.rows - 1)) {
        col++;
    }
    g_game.camera.x = (float)(col * TILE_SIZE - 100);
    g_game.barney.motion = BARNEY_DROP;
    g_game.barney.vel_y = 100.0f;
    g_game.barney.feet = (Vec2){ ((float)col + 1.0f) * (float)TILE_SIZE, (float)H };
    const int all = paint_him_alone(0.0f);
    render_world(g_screen.renderer, &g_screen.sheet, &g_game, &g_screen.fx);
    CHECK(all > 150 && his_pixels_shown() < all / 2);
    game_free(&g_game);
}

void test_barney_drawn(void)
{
    memset(&g_screen, 0, sizeof g_screen);
    g_screen.surface = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    g_screen.renderer = SDL_CreateSoftwareRenderer(g_screen.surface);
    CHECK(g_screen.renderer != NULL && sprites_create(&g_screen.sheet, g_screen.renderer, W));
    test_he_is_in_front_of_bernie_and_claire_and_what_bernie_holds();
    test_he_is_not_in_the_sky();
    test_falling_he_goes_under_the_water();
    sprites_destroy(&g_screen.sheet);
    SDL_DestroyRenderer(g_screen.renderer);
    SDL_FreeSurface(g_screen.surface);
}
