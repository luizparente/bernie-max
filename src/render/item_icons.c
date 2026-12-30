/*
 * item_icons.[ch] - The pictures of the items (see item_icons.h).
 */
#include "render/item_icons.h"

#include <string.h>

#include "player/player_hands.h"
#include "render/draw_fan.h"
#include "render/draw_held_cane.h"
#include "render/draw_held_things.h"
#include "render/draw_squares.h"
#include "render/paint.h"
#include "render/render_wardrobe.h"

enum { ICONS_W = (STAGE_ITEM_COUNT + COSTUME_COUNT) * SQUARES_CELL, ICONS_H = 2 * SQUARES_CELL };

/* Where his feet would be from the middle of the square, for the item to be in the middle of it (test_items_draw.c sees that none is cut off).
 * The fan is not in his hand there: it is where its pivot is. */
static const struct { int dx; int dy; } k_at[STAGE_ITEM_COUNT] = {
    [STAGE_ITEM_BOOMERANG] = { -8, 7 },
    [STAGE_ITEM_LANTERN] = { -7, 9 },
    [STAGE_ITEM_ICY_SWORD] = { -12, 15 },
    [STAGE_ITEM_CANNON] = { -9, 12 },
    [STAGE_ITEM_YOYO] = { -9, 9 },
    [STAGE_ITEM_STAFF] = { -10, 22 },
    [STAGE_ITEM_TORCH] = { -10, 22 },
    [STAGE_ITEM_BOW] = { -11, 9 },
    [STAGE_ITEM_REINS] = { -11, 6 },
    [STAGE_ITEM_SHIELD] = { -1, 8 },
    [STAGE_ITEM_HARPOON] = { -15, 9 },
    [STAGE_ITEM_WATCH] = { -11, 6 },
    [STAGE_ITEM_FAN] = { 1, 7 },
    [STAGE_ITEM_MIRROR] = { -10, 16 },
};

/* A square of the first row: the item as he holds it, standing still and facing right; but the fan open (the user, 2026-12-30), not folded. */
static void paint_icon(SDL_Renderer *renderer, const SpriteSheet *sheet, Game *hand, StageItem item)
{
    const int x = (int)item * SQUARES_CELL;
    const SDL_Rect cell = { x, 0, SQUARES_CELL, SQUARES_CELL };
    const BernieAnim still = { .frame = PF_IDLE_0 };
    SDL_RenderSetClipRect(renderer, &cell);
    draw_square_room(renderer, x, 0);
    const int at_x = x + SQUARES_CELL / 2 + k_at[item].dx;
    const int at_y = SQUARES_CELL / 2 + k_at[item].dy;
    if (item == STAGE_ITEM_FAN) {
        draw_open_fan(renderer, at_x, at_y);
    } else {
        player_init(&hand->player, (Vec2){ (float)at_x, (float)at_y });
        player_hold_item(&hand->player, item);
        draw_held_cane(renderer, sheet, &hand->player, &still, 0, false);
        draw_held_things(renderer, sheet, hand, &still, 0, 0.0f);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

/* After the items, him in each costume, his scarf hanging still. */
static void paint_costume(SDL_Renderer *renderer, const SpriteSheet *sheet, int costume)
{
    const Outfit own = outfit_default();
    const int x = (STAGE_ITEM_COUNT + costume) * SQUARES_CELL;
    draw_square_room(renderer, x, 0);
    draw_wardrobe_model(renderer, sheet, &own, OUTFIT_COSTUME, costume, x, 0, 0.0f);
}

/* The second row: the first one's light and dark, with no colour in it, and dimmer. */
static void paint_greys(SDL_Surface *icons)
{
    for (int y = 0; y < SQUARES_CELL; y++) {
        for (int x = 0; x < ICONS_W; x++) {
            uint32_t rgb = 0;
            int alpha = 0;
            (void)paint_get(icons, x, y, &rgb, &alpha);
            const uint32_t light = (((rgb >> 16) & 255u) * 77u + ((rgb >> 8) & 255u) * 150u + (rgb & 255u) * 29u) >> 8;
            const uint32_t grey = 14u + light * 5u / 9u;
            paint_put(icons, x, y + SQUARES_CELL, (grey << 16) | (grey << 8) | (grey + grey / 8u), 255);
        }
    }
}

SDL_Texture *item_icons_create(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    static Game hand;                       /* (big: not on the stack) */
    memset(&hand, 0, sizeof hand);
    SDL_Texture *const before = SDL_GetRenderTarget(renderer);
    SDL_Texture *canvas = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, ICONS_W, ICONS_H);
    SDL_Surface *icons = paint_surface(ICONS_W, ICONS_H);
    bool painted = canvas != NULL && icons != NULL && SDL_SetRenderTarget(renderer, canvas) == 0;
    if (painted) {
        for (int item = 0; item < STAGE_ITEM_COUNT; item++) {
            paint_icon(renderer, sheet, &hand, (StageItem)item);
        }
        for (int costume = 0; costume < COSTUME_COUNT; costume++) {
            paint_costume(renderer, sheet, costume);
        }
        const SDL_Rect colours = { 0, 0, ICONS_W, SQUARES_CELL };
        painted = SDL_RenderReadPixels(renderer, &colours, icons->format->format, icons->pixels, icons->pitch) == 0;
        SDL_SetRenderTarget(renderer, before);
    }
    if (canvas != NULL) {
        SDL_DestroyTexture(canvas);
    }
    if (!painted) {
        SDL_FreeSurface(icons);
        return NULL;
    }
    paint_greys(icons);
    return paint_texture(renderer, icons);
}

static void draw_icon(SDL_Renderer *renderer, const SpriteSheet *sheet, int col, int row, int x, int y)
{
    const SDL_Rect from = { col * SQUARES_CELL, row * SQUARES_CELL, SQUARES_CELL, SQUARES_CELL };
    const SDL_Rect to = { x, y, SQUARES_CELL, SQUARES_CELL };
    SDL_RenderCopy(renderer, sheet->items, &from, &to);
}

void draw_item_icon(SDL_Renderer *renderer, const SpriteSheet *sheet, StageItem item, bool found, int x, int y)
{
    draw_icon(renderer, sheet, (int)item, found ? 0 : 1, x, y);
}

void draw_locked_costume(SDL_Renderer *renderer, const SpriteSheet *sheet, int costume, int x, int y)
{
    draw_icon(renderer, sheet, STAGE_ITEM_COUNT + costume, 1, x, y);
}
