/*
 * sheet_barney.c - See sheet_barney.h. Painted at game size and shown at 4x: the line-up on a light and a dark ground, then every frame, then two real places.
 */
#include "sheet_barney.h"

#include <stdio.h>
#include <string.h>

#include "core/config.h"
#include "npc/villager.h"
#include "presentation/fx.h"
#include "render/draw_barney.h"
#include "render/draw_pups.h"
#include "render/draw_util.h"
#include "render/render.h"
#include "render/sprite_claire.h"
#include "render/text.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/stage.h"

#define SCALE 4
#define PAGE_W 400
#define LINE_H 40
#define CELL_W 40
#define PER_ROW 10
#define ROW_H 40
#define SCENE_H 104

static const char *const k_names[BARNEY_FRAMES] = { "STAND 1", "STAND 2", "STAND 3", "BLINK", "TROT 1", "TROT 2", "TROT 3", "TROT 4", "RUN 1", "RUN 2",
                                                    "RUN 3", "RUN 4", "JUMP", "FALL", "BARK 1", "BARK 2", "SIT 1", "SIT 2", "SIT 3", "SAD" };

enum { ROWS = (BARNEY_FRAMES + PER_ROW - 1) / PER_ROW, SCENES_Y = 2 * LINE_H + 2 * ROWS * ROW_H, PAGE_H = SCENES_Y + 2 * (SCENE_H + 4) };

static void band(SDL_Renderer *renderer, int y, int h, bool light)
{
    const SDL_Rect ground = { 0, y, PAGE_W, h };
    SDL_SetRenderDrawColor(renderer, light ? 176 : 24, light ? 200 : 30, light ? 232 : 60, 255);
    SDL_RenderFillRect(renderer, &ground);
    const SDL_Rect snow = { 0, y + h - 4, PAGE_W, 4 };
    SDL_SetRenderDrawColor(renderer, 241, 246, 255, 255);
    SDL_RenderFillRect(renderer, &snow);
}

/* Bernie, Barney, Claire, the four pups free, a caged pup, Barney caged, his cell breaking, a penguin. */
static void line_up(SDL_Renderer *renderer, const SpriteSheet *sheet, int floor)
{
    draw_sprite(renderer, sheet, (SpriteId)PF_IDLE_0, 8, floor - SPRITE_PLAYER_SIZE, false);
    draw_barney_frame(renderer, sheet, BARNEY_STAND_0, 48, floor, false);
    draw_sprite(renderer, sheet, claire_sprite_for(PF_IDLE_0), 66, floor - SPRITE_PLAYER_SIZE, false);
    draw_barney_frame(renderer, sheet, BARNEY_SIT_0, 108, floor, true);
    for (int i = 0; i < 4; i++) {
        const VillagerPose pup = { .state = VILLAGER_FREE, .variant = i };
        draw_pup_at(renderer, pup, 146 + i * 26, floor, 0.0f);
    }
    const VillagerPose caged = { .state = VILLAGER_ICED };
    draw_pup_at(renderer, caged, 258, floor, 0.0f);
    draw_barney_captive_at(renderer, sheet, 294, floor, 0.0f, 0.0f);
    draw_barney_captive_at(renderer, sheet, 332, floor, 0.5f, 0.0f);
    draw_sprite(renderer, sheet, sprite_penguin(3, 0), 368, floor - sheet->rects[sprite_penguin(3, 0)].h, false);
}

/* The real game round him, a strip of `SCENE_H` rows put on the page at `y`: in the fort's dungeon, a pup's cell with him in it; in the forest, the three of them, Barney off after a coin. */
static bool place(SDL_Surface *page, const char *key, int y)
{
    static SpriteSheet sheet;
    static Game game;
    static Fx fx;
    const bool dungeon = strcmp(key, "snow-fort") == 0;
    const StageList stages = stage_list();
    SDL_Surface *screen = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *renderer = screen != NULL ? SDL_CreateSoftwareRenderer(screen) : NULL;
    if (renderer == NULL || !sprites_create(&sheet, renderer, PAGE_W) || !game_init_stage(&game, PAGE_W, stage_at(&stages, stage_find(&stages, key)), 3u)) {
        return false;
    }
    fx_init(&fx, PAGE_W, 3u);
    Villager *cell = &game.villagers.items[1];
    const Vec2 at = dungeon ? (Vec2){ cell->feet.x - 70.0f, cell->feet.y } : game.spawn;
    if (dungeon) {
        cell->active = false;
    }
    game_place_player(&game, at, FACING_RIGHT);
    game.claire.present = true;
    game_bring_claire(&game);
    Input input = { 0 };
    for (int i = 0; i < 40; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
        fx_update(&fx, &game);
    }
    render_game(renderer, &sheet, &game, &fx, false);
    const int left = to_pixel(game.camera.x);
    const int floor = to_pixel(game.player.body.pos.y + game.player.body.size.y);
    const int his = to_pixel(game.player.body.pos.x) - left;
    if (dungeon) {
        draw_barney_captive_at(renderer, &sheet, to_pixel(cell->feet.x) - left, floor, 0.0f, 0.0f);
    } else {
        draw_barney_frame(renderer, &sheet, BARNEY_STAND_0, his + 34, floor, false);
        draw_barney_frame(renderer, &sheet, BARNEY_RUN_0, his + 84, floor, false);
        draw_barney_frame(renderer, &sheet, BARNEY_JUMP, his + 124, floor - 22, false);
    }
    SDL_RenderFlush(renderer);
    SDL_Rect from = { 0, floor + 16 - SCENE_H, PAGE_W, SCENE_H }, to = { 0, y, PAGE_W, SCENE_H };
    const bool ok = SDL_BlitSurface(screen, &from, page, &to) == 0;
    game_free(&game);
    sprites_destroy(&sheet);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(screen);
    return ok;
}

bool draw_barney_sheet(const char *dir)
{
    static SpriteSheet sheet;
    SDL_Surface *page = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W, PAGE_H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Surface *big = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W * SCALE, PAGE_H * SCALE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *renderer = page != NULL ? SDL_CreateSoftwareRenderer(page) : NULL;
    bool saved = false;
    if (big != NULL && renderer != NULL && sprites_create(&sheet, renderer, 480)) {
        for (int side = 0; side < 2; side++) {
            band(renderer, side * LINE_H, LINE_H, side == 0);
            line_up(renderer, &sheet, (side + 1) * LINE_H - 4);
            for (int row = 0; row < ROWS; row++) {
                band(renderer, 2 * LINE_H + (side * ROWS + row) * ROW_H, ROW_H, side == 0);
            }
            for (int i = 0; i < BARNEY_FRAMES; i++) {
                const int y = 2 * LINE_H + (side * ROWS + i / PER_ROW) * ROW_H;
                draw_barney_frame(renderer, &sheet, (BarneyFrame)i, (i % PER_ROW) * CELL_W + CELL_W / 2, y + ROW_H - 4, false);
            }
        }
        SDL_RenderFlush(renderer);
        saved = place(page, "snow-fort", SCENES_Y) && place(page, "frozen-forest", SCENES_Y + SCENE_H + 4) && SDL_BlitScaled(page, NULL, big, NULL) == 0;
        sprites_destroy(&sheet);
        SDL_DestroyRenderer(renderer);
        renderer = SDL_CreateSoftwareRenderer(big);                      /* (the names, small on the big page) */
        const TextStyle style = text_style_plain(0x101018, 0xffd860, 0xffffff);
        for (int i = 0; renderer != NULL && i < 2 * BARNEY_FRAMES; i++) {
            const int row = (i / BARNEY_FRAMES) * ROWS + (i % BARNEY_FRAMES) / PER_ROW;
            text_draw(renderer, k_names[i % BARNEY_FRAMES], ((i % BARNEY_FRAMES % PER_ROW) * CELL_W + 2) * SCALE, (2 * LINE_H + row * ROW_H + 2) * SCALE, 1, &style);
        }
        SDL_RenderFlush(renderer);
        char path[320];
        snprintf(path, sizeof path, "%s/barney.bmp", dir);
        saved = saved && SDL_SaveBMP(big, path) == 0;
        if (saved) {
            printf("art sheet: %s\n", path);
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(big);
    SDL_FreeSurface(page);
    return saved;
}
