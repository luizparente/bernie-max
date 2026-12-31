/*
 * test_outfit_draw.c - Bernie dressed (render/outfit_dye.h, sprites_dress): every picture of him follows what he
 * wears, in every stage and room, nobody else's does, and a dressing that fails leaves him as he was.
 */
#include <SDL.h>
#include <string.h>

#include "core/config.h"
#include "platform/platform.h"
#include "presentation/fx.h"
#include "render/map_armor.h"
#include "render/map_hat.h"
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

static const Outfit k_other = { { [OUTFIT_SHIRT] = 2, [OUTFIT_PANTS] = 6, [OUTFIT_SCARF] = 3 } };        /* a blue shirt, red pants, a yellow scarf */
static const Outfit k_hatted = { { [OUTFIT_SHIRT] = 2, [OUTFIT_PANTS] = 6, [OUTFIT_SCARF] = 3, [OUTFIT_HAT] = HAT_VIKING } };     /* the same, and a hat */

static const Outfit k_armored = { { [OUTFIT_SCARF] = 3, [OUTFIT_COSTUME] = COSTUME_KNIGHT } };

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
    static const char *const k_glyphs[OUTFIT_PIECES] = { [OUTFIT_HAT] = "", [OUTFIT_SCARF] = "R", [OUTFIT_SHIRT] = "Nnmq", [OUTFIT_PANTS] = "TtU", [OUTFIT_SHOES] = "BbFfu", [OUTFIT_COSTUME] = "" };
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

/* Only the shoes changed: all of his frames with a boot in them follow, on foot and on the sledge, and Claire's do not. */
static void test_his_shoes_change_in_every_picture_with_a_boot(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    static uint32_t before[SPRITE_COUNT];
    const Outfit own = outfit_default(), shod = { { [OUTFIT_SHOES] = 2 } };
    CHECK(sprites_dress(sheet, renderer, &own));
    for (int id = 0; id < SPRITE_COUNT; id++) {
        before[id] = sprite_hash(sheet, id);
    }
    CHECK(sprites_dress(sheet, renderer, &shod));
    const int riders = SPRITE_SEATED_0 + SEATED_LOOKS * SEATED_TILTS;
    for (int id = 0; id < SPRITE_COUNT; id++) {
        const bool his = id < PF_COUNT || (id >= SPRITE_SEATED_0 && id < riders);
        CHECK((sprite_hash(sheet, id) != before[id]) == his);
    }
    CHECK(sprites_dress(sheet, renderer, &own));
}

/* In armor, every picture of him is another one, nobody else's is, and nothing of the shirt, the pants and the shoes under it is seen anywhere; his scarf is. */
static void test_the_armor_covers_him_in_every_picture(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    static uint32_t own[SPRITE_COUNT], armored[SPRITE_COUNT];
    const Outfit outfits[] = { outfit_default(), { { [OUTFIT_COSTUME] = COSTUME_KNIGHT } },
                               { { [OUTFIT_COSTUME] = COSTUME_KNIGHT, [OUTFIT_SHIRT] = 2, [OUTFIT_PANTS] = 6, [OUTFIT_SHOES] = 5 } }, { { [OUTFIT_COSTUME] = COSTUME_KNIGHT, [OUTFIT_SCARF] = 3 } } };
    const int riders = SPRITE_SEATED_0 + SEATED_LOOKS * SEATED_TILTS;
    for (int i = 0; i < 4; i++) {
        CHECK(sprites_dress(sheet, renderer, &outfits[i]));
        for (int id = 0; id < SPRITE_COUNT; id++) {
            const bool his = id < PF_COUNT || (id >= SPRITE_SEATED_0 && id < riders);
            const uint32_t hash = sprite_hash(sheet, id);
            if (i == 0) {
                own[id] = hash;
            } else if (i == 1) {
                armored[id] = hash;
                CHECK((hash != own[id]) == his);
            } else {
                CHECK((hash != armored[id]) == (his && i == 3));
            }
        }
    }
    CHECK(sprites_dress(sheet, renderer, &outfits[0]));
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
    const uint32_t bareheaded = frame_of(renderer, sheet, game, &fx);
    CHECK(bareheaded != in_his_own);
    CHECK(sprites_dress(sheet, renderer, &k_hatted));
    const uint32_t hatted = frame_of(renderer, sheet, game, &fx);
    CHECK(hatted != bareheaded);
    CHECK(sprites_dress(sheet, renderer, &k_armored));
    CHECK(frame_of(renderer, sheet, game, &fx) != hatted);
}

/* Where he is not drawn as he stands: thrown about with the plane, on the sledge with an arm up, and in the ending's sleigh. */
static void test_the_hat_stays_on_in_the_rides(SpriteSheet *sheet, SDL_Renderer *renderer)
{
    static const char *const k_stages[] = { "aurora-ridge", "glacier-slide", "cold-cemetery" };
    const StageList stages = stage_list();
    for (int i = 0; i < 3; i++) {
        const Stage *stage = stage_at(&stages, stage_find(&stages, k_stages[i]));
        Game game;
        CHECK(stage != NULL && game_init_stage(&game, sheet->view_w, stage, 5));
        Fx fx;
        fx_init(&fx, sheet->view_w, 5);
        const Input idle = { 0, 0, 0 };
        for (int t = 0; t < 30; t++) {
            game_update(&game, &idle);
            fx_update(&fx, &game);
        }
        if (i == 0) {
            game.plane.state = PLANE_KNOCKED;
        } else if (i == 1) {
            game.slide.sledge.mode = SLEDGE_FLIGHT;
        } else {
            game.finale.phase = FIN_RIDE;
            game.finale.sleigh = (Vec2){ (float)sheet->view_w / 2.0f, 120.0f };
        }
        CHECK(sprites_dress(sheet, renderer, &k_other));
        const uint32_t bareheaded = frame_of(renderer, sheet, &game, &fx);
        CHECK(sprites_dress(sheet, renderer, &k_hatted));
        CHECK(frame_of(renderer, sheet, &game, &fx) != bareheaded);
        game_free(&game);
    }
}

/* The map's little Bernie has each of them too, in every pose, and none of them is cut off by the edge of his frame. */
static void test_every_hat_of_the_little_one(void)
{
    enum { ROOM = 8, SIDE = MINI_W + 2 * ROOM };
    for (int hat = HAT_SANTA; hat < HAT_COUNT; hat++) {
        for (int frame = 0; frame < MINI_FRAMES; frame++) {
            SDL_Surface *with = paint_surface(SIDE, SIDE), *without = paint_surface(SIDE, SIDE);
            CHECK(with != NULL && without != NULL);
            CHECK(mini_bernie_paint(with, ROOM, ROOM, (MiniFrame)frame) && mini_bernie_paint(without, ROOM, ROOM, (MiniFrame)frame));
            mini_hat_paint(with, ROOM, ROOM, (Hat)hat, (MiniFrame)frame);
            mini_hat_paint(without, ROOM, ROOM, HAT_NONE, (MiniFrame)frame);
            int changed = 0;
            for (int y = 0; y < SIDE; y++) {
                for (int x = 0; x < SIDE; x++) {
                    uint32_t a = 0, b = 0;
                    int alpha_a = 0, alpha_b = 0;
                    (void)paint_get(with, x, y, &a, &alpha_a);
                    (void)paint_get(without, x, y, &b, &alpha_b);
                    if (a != b || alpha_a != alpha_b) {
                        changed++;
                        CHECK(y >= ROOM - MINI_HAT_UP && x >= ROOM - MINI_HAT_ASIDE && x < ROOM + MINI_W + MINI_HAT_ASIDE);
                    }
                }
            }
            CHECK(changed > 20);
            SDL_FreeSurface(with);
            SDL_FreeSurface(without);
        }
    }
}

/* In armor there is nothing of his clothes, his boots or his bare hands left on the little one, and his face is as it was. */
static void test_the_little_one_in_armor(void)
{
    static const char k_own[] = "NnTB";
    for (int frame = 0; frame < MINI_FRAMES; frame++) {
        SDL_Surface *plain = paint_surface(MINI_W, MINI_H), *steel = paint_surface(MINI_W, MINI_H);
        CHECK(plain != NULL && steel != NULL);
        CHECK(mini_bernie_paint(plain, 0, 0, (MiniFrame)frame) && mini_bernie_paint(steel, 0, 0, (MiniFrame)frame));
        mini_armor_paint(steel, 0, 0, (MiniFrame)frame);
        for (int i = 0; i < MINI_W * MINI_H; i++) {
            const int x = i % MINI_W, y = i / MINI_W;
            uint32_t was = 0, is = 0, skin = 0, cloth = 0;
            int alpha = 0;
            (void)paint_get(plain, x, y, &was, &alpha);
            (void)paint_get(steel, x, y, &is, &alpha);
            if (alpha == 0) {
                continue;
            }
            for (int k = 0; k_own[k] != '\0'; k++) {
                CHECK(palette_lookup(k_own[k], &cloth) && is != cloth);
            }
            CHECK(palette_lookup('S', &skin) && (is != skin || (y < 6 && x >= 2 && x < MINI_W - 2)));
            CHECK(y >= 6 || x < 2 || x >= MINI_W - 2 || is == was);
        }
        SDL_FreeSurface(plain);
        SDL_FreeSurface(steel);
    }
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
    CHECK(worldmap_art_dress(&art, renderer, &k_armored) && art.bernie != NULL);
    worldmap_art_destroy(&art);
}

void test_the_outfit_drawn(void)
{
    fault_reset();
    script_set(NULL, 0, 0);
    Platform platform;
    SpriteSheet sheet;
    CHECK(platform_init(&platform));
    CHECK(SDL_RenderSetLogicalSize(platform.renderer, 0, 0) == 0);      /* one pixel drawn is one pixel read back (the platform blows them up to fill the screen) */
    CHECK(sprites_create(&sheet, platform.renderer, platform.view.width));
    test_his_own_clothes_are_the_ones_he_is_drawn_in();
    test_every_picture_of_him_changes_and_nobody_elses(&sheet, platform.renderer);
    test_his_shoes_change_in_every_picture_with_a_boot(&sheet, platform.renderer);
    test_the_armor_covers_him_in_every_picture(&sheet, platform.renderer);
    test_he_wears_it_in_every_stage_and_room(&sheet, platform.renderer);
    test_the_hat_stays_on_in_the_rides(&sheet, platform.renderer);
    test_every_hat_of_the_little_one();
    test_the_little_one_in_armor();
    test_a_dressing_that_fails_changes_nothing(&sheet, platform.renderer);
    sprites_destroy(&sheet);
    platform_shutdown(&platform);
}
