/*
 * test_outfit_draw.c - Bernie dressed (render/outfit_dye.h, sprites_dress): every picture of him follows what he
 * wears, in every stage and room, nobody else's does, and a dressing that fails leaves him as he was.
 */
#include <SDL.h>
#include <string.h>

#include "core/config.h"
#include "platform/platform.h"
#include "presentation/fx.h"
#include "render/paint.h"
#include "render/render.h"
#include "render/render_worldmap.h"
#include "render/sprite_art.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "world/game.h"
#include "world/house.h"
#include "world/stage.h"
#include "world/worlds.h"

static const Outfit k_other = { { 2, 6, 3 } };      /* a blue shirt, red pants, a yellow scarf */

/* What a sprite looks like, as a number. */
static uint32_t sprite_hash(const SpriteSheet *sheet, int id)
{
    uint32_t hash = 2166136261u;
    const SDL_Rect r = sheet->rects[id];
    for (int y = r.y; y < r.y + r.h; y++) {
        for (int x = r.x; x < r.x + r.w; x++) {
            uint32_t rgb = 0;
            int alpha = 0;
            (void)paint_get(sheet->atlas_art, x, y, &rgb, &alpha);
            hash = (hash ^ (rgb + (uint32_t)alpha * 31u)) * 16777619u;
        }
    }
    return hash;
}

/* The dye knows the clothes by their colours: his own garments' have to be the ones his art is drawn in. */
static void test_his_own_clothes_are_the_ones_he_is_drawn_in(void)
{
    static const char *const k_glyphs[OUTFIT_PIECES] = { "Nnmq", "TtU", "R" };
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; k_glyphs[piece][i] != '\0'; i++) {
            uint32_t rgb = 0;
            CHECK(palette_lookup(k_glyphs[piece][i], &rgb));
            CHECK(rgb == outfit_garment(piece, 0)->tones[i]);
        }
    }
}

static void test_every_picture_of_him_changes_and_nobody_elses(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    static uint32_t before[SPRITE_COUNT];
    for (int id = 0; id < SPRITE_COUNT; id++) {
        before[id] = sprite_hash(sheet, id);
    }
    CHECK(sprites_dress(sheet, renderer, &k_other));
    CHECK(outfit_same(&sheet->outfit, &k_other));
    const int riders = SPRITE_SEATED_0 + SEATED_LOOKS * SEATED_TILTS;       /* his; Claire's come after */
    for (int id = 0; id < SPRITE_COUNT; id++) {
        const bool his = id < PF_COUNT || (id >= SPRITE_SEATED_0 && id < riders);
        CHECK((sprite_hash(sheet, id) != before[id]) == his);
    }
    const Outfit own = outfit_default();
    CHECK(sprites_dress(sheet, renderer, &own));
    for (int id = 0; id < SPRITE_COUNT; id++) {
        CHECK(sprite_hash(sheet, id) == before[id]);                        /* and back, pixel for pixel */
    }
}

/* One frame of a game as it starts. */
static uint32_t frame_of(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx)
{
    static uint32_t pixels[1024 * SCREEN_H];
    const SDL_Rect all = { 0, 0, sheet->view_w, SCREEN_H };
    (void)SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    (void)SDL_RenderClear(renderer);            /* (the cemetery's pits let the last frame show through) */
    render_game(renderer, sheet, game, fx, false);
    CHECK(SDL_RenderReadPixels(renderer, &all, SDL_PIXELFORMAT_ARGB8888, pixels, sheet->view_w * 4) == 0);
    uint32_t hash = 2166136261u;
    for (int i = 0; i < sheet->view_w * SCREEN_H; i++) {
        hash = (hash ^ pixels[i]) * 16777619u;
    }
    return hash;
}

static void check_worn_in(SpriteSheet *sheet, SDL_Renderer *renderer, Game *game)
{
    Fx fx;
    fx_init(&fx, sheet->view_w, 5);
    const Input idle = { 0, 0, 0 };
    for (int i = 0; i < 90; i++) {
        game_update(game, &idle);
        fx_update(&fx, game);
    }
    const Outfit own = outfit_default();
    CHECK(sprites_dress(sheet, renderer, &own));
    const uint32_t in_his_own = frame_of(renderer, sheet, game, &fx);
    CHECK(frame_of(renderer, sheet, game, &fx) == in_his_own);              /* (the same moment is the same picture) */
    CHECK(sprites_dress(sheet, renderer, &k_other));
    CHECK(frame_of(renderer, sheet, game, &fx) != in_his_own);
}

static void test_he_wears_it_in_every_stage_and_room(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    const StageList stages = stage_list();
    int built = 0;
    for (int i = 0; i < stages.count; i++) {
        Game game;
        if (!stages.stages[i].coming_soon && game_init_stage(&game, sheet->view_w, &stages.stages[i], 5)) {
            check_worn_in(sheet, renderer, &game);
            game_free(&game);
            built++;
        }
    }
    CHECK(built >= 16);
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        Game game;
        CHECK(game_init_room(&game, sheet->view_w, (HouseRoom)room));
        check_worn_in(sheet, renderer, &game);
        game_free(&game);
    }
}

/* Each call that can fail, failing: no half-dressed Bernie, and what he had on is still there. */
static void test_a_dressing_that_fails_changes_nothing(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    const Outfit own = outfit_default();
    CHECK(sprites_dress(sheet, renderer, &own));
    const struct { Fault fault; long nth; } k_faults[] = { { FAULT_SURFACE, 0 }, { FAULT_TEXTURE_FROM_SURFACE, 0 }, { FAULT_TEXTURE_FROM_SURFACE, 1 } };
    for (int i = 0; i < 3; i++) {
        SDL_Texture *const atlas = sheet->atlas;
        SDL_Texture *const wardrobe = sheet->wardrobe;
        fault_reset();
        fault_arm(k_faults[i].fault, k_faults[i].nth);
        CHECK(!sprites_dress(sheet, renderer, &k_other));
        CHECK(fault_fired(k_faults[i].fault));
        CHECK(sheet->atlas == atlas && sheet->wardrobe == wardrobe && outfit_same(&sheet->outfit, &own));
    }
    fault_reset();

    WorldMapArt art;
    CHECK(worldmap_art_create(&art, renderer, world_get(0), sheet->view_w));
    SDL_Texture *const bernie = art.bernie;
    static const Fault k_map_faults[] = { FAULT_SURFACE, FAULT_MINI_PAINT, FAULT_TEXTURE_FROM_SURFACE };
    for (int i = 0; i < 3; i++) {
        fault_reset();
        fault_arm(k_map_faults[i], 0);
        CHECK(!worldmap_art_dress(&art, renderer, &k_other));
        CHECK(art.bernie == bernie);
    }
    fault_reset();
    CHECK(worldmap_art_dress(&art, renderer, &k_other) && art.bernie != NULL);
    worldmap_art_destroy(&art);
}

void test_the_outfit_drawn(void)
{
    fault_reset();
    script_set(NULL, 0, 0);
    Platform platform;
    SpriteSheet sheet;
    CHECK(platform_init(&platform));
    CHECK(sprites_create(&sheet, platform.renderer, platform.view.width));
    test_his_own_clothes_are_the_ones_he_is_drawn_in();
    test_every_picture_of_him_changes_and_nobody_elses(&sheet, platform.renderer);
    test_he_wears_it_in_every_stage_and_room(&sheet, platform.renderer);
    test_a_dressing_that_fails_changes_nothing(&sheet, platform.renderer);
    sprites_destroy(&sheet);
    platform_shutdown(&platform);
}
