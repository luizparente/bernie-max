/*
 * sheet_wardrobe.c - See sheet_wardrobe.h. A row for each hat, a column for each pose, painted at game size and shown at 3x; the first row is Bernie
 * bareheaded, the approved art. The last column is the hat on the light ground of a snowy day, facing the other way.
 */
#include "sheet_wardrobe.h"

#include <stdio.h>

#include "core/tuning.h"
#include "render/draw_hat.h"
#include "render/draw_util.h"
#include "render/sprite_biplane.h"
#include "render/sprite_seated.h"
#include "render/text.h"

#define SCALE 3
#define CELL_W 38
#define CELL_H 42
#define LEFT 36             /* room for the hat's name */
#define TOP 14

typedef enum Where { ON_FRAME, IN_PLANE, ON_SLEDGE, FACING_AWAY } Where;

static const struct { const char *name; Where where; PlayerFrame frame; } k_poses[] = {
    { "STAND", ON_FRAME, PF_IDLE_0 }, { "WALK", ON_FRAME, PF_WALK_2 }, { "JUMP", ON_FRAME, PF_JUMP_APEX }, { "DUCK", ON_FRAME, PF_DUCK },
    { "PUNCH", ON_FRAME, PF_PUNCH }, { "UPPER", ON_FRAME, PF_UPPERCUT }, { "SNOW", ON_FRAME, PF_SNOW_WIND }, { "THROW", ON_FRAME, PF_BOOM_WIND },
    { "LADDER", ON_FRAME, PF_CLIMB_0 }, { "FLIP", ON_FRAME, PF_SOMERSAULT_1 }, { "FLIP", ON_FRAME, PF_SOMERSAULT_4 }, { "FLIP", ON_FRAME, PF_SOMERSAULT_6 },
    { "PLANE", IN_PLANE, PF_IDLE_0 }, { "SLEDGE", ON_SLEDGE, PF_IDLE_0 }, { "LEFT", FACING_AWAY, PF_IDLE_0 },
};
static const char *const k_hats[HAT_COUNT] = { "NOW", "SANTA", "BOBBLE", "ELF", "TRAPPER", "CAP", "TOP HAT", "COWBOY", "VIKING", "CROWN", "KNIGHT" };

enum { POSES = (int)(sizeof k_poses / sizeof k_poses[0]), PAGE_W = LEFT + POSES * CELL_W, PAGE_H = TOP + HAT_COUNT * CELL_H };

/* Bernie in the pose of column `p`, wearing `hat`, his feet at the foot of the cell at (x, y). */
static void paint_cell(SDL_Renderer *renderer, const SpriteSheet *sheet, int p, Hat hat, int x, int y)
{
    const bool light = k_poses[p].where == FACING_AWAY;
    const SDL_Rect ground = { x, y, CELL_W - 1, CELL_H - 1 };
    SDL_SetRenderDrawColor(renderer, light ? 176 : 40, light ? 200 : 62, light ? 232 : 118, 255);
    SDL_RenderFillRect(renderer, &ground);
    const bool flipping = k_poses[p].frame >= PF_SOMERSAULT_0;            /* (in the middle: a hat turns below his feet) */
    const int left = x + (CELL_W - SPRITE_PLAYER_SIZE) / 2, top = y + CELL_H - (flipping ? 12 : 4) - SPRITE_PLAYER_SIZE;
    SDL_RenderSetClipRect(renderer, &ground);
    if (k_poses[p].where == IN_PLANE) {
        draw_sprite(renderer, sheet, SPRITE_BERNIE_HEAD, left + 6, top, false);
        if (hat != HAT_NONE) {
            draw_hat_on(renderer, sheet, hat, HAT_SIDE, left + 6, top);
        }
        /* The plane over his neck, level (draw_flight.c). */
        draw_sprite(renderer, sheet, sprite_biplane(0), left + 6 + 7 - (int)PLANE_NECK_DX - BIPLANE_MIDDLE_X, top + 12 - (int)PLANE_NECK_DY - BIPLANE_MIDDLE_Y, false);
    } else if (k_poses[p].where == ON_SLEDGE) {
        const int hip_x = left + 10, hip_y = top + 20;
        draw_sprite(renderer, sheet, sprite_seated(SEATED_BERNIE, SEAT_RIDE, 0.0f), hip_x - SEATED_HIP_X, hip_y - SEATED_HIP_Y, false);
        if (hat != HAT_NONE) {
            draw_hat_seated(renderer, sheet, hat, SEAT_RIDE, 0.0f, hip_x, hip_y);
        }
    } else {
        const BernieAnim still = { .frame = k_poses[p].frame };
        draw_sprite(renderer, sheet, (SpriteId)still.frame, left, top, light);
        draw_headwear(renderer, sheet, hat, &still, light, left, top);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

bool draw_wardrobe_sheet(const char *dir)
{
    static SpriteSheet sheet;
    SDL_Surface *page = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W, PAGE_H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Surface *big = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W * SCALE, PAGE_H * SCALE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *renderer = page != NULL ? SDL_CreateSoftwareRenderer(page) : NULL;
    bool saved = false;
    if (big != NULL && renderer != NULL && sprites_create(&sheet, renderer, 480)) {
        SDL_SetRenderDrawColor(renderer, 24, 28, 44, 255);
        SDL_RenderClear(renderer);
        const TextStyle style = text_style_plain(0x101018, 0xffd860, 0xffffff);
        for (int p = 0; p < POSES; p++) {
            text_draw(renderer, k_poses[p].name, LEFT + p * CELL_W + 1, 3, 1, &style);
        }
        for (int hat = 0; hat < HAT_COUNT; hat++) {
            for (int p = 0; p < POSES; p++) {
                paint_cell(renderer, &sheet, p, (Hat)hat, LEFT + p * CELL_W, TOP + hat * CELL_H);
            }
        }
        SDL_RenderFlush(renderer);
        char path[320];
        snprintf(path, sizeof path, "%s/wardrobe.bmp", dir);
        saved = SDL_BlitScaled(page, NULL, big, NULL) == 0;
        sprites_destroy(&sheet);
        SDL_DestroyRenderer(renderer);
        renderer = SDL_CreateSoftwareRenderer(big);                      /* (the names at 1x of the big page, down the side) */
        for (int hat = 0; renderer != NULL && hat < HAT_COUNT; hat++) {
            text_draw(renderer, k_hats[hat], 6, (TOP + hat * CELL_H + CELL_H / 2) * SCALE, 2, &style);
        }
        SDL_RenderFlush(renderer);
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
