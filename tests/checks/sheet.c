/*
 * sheet.c - See sheet.h. The top row is the approved art (the forest's penguin, the cave's bat, Aurora Ridge's bird, a pine, Bernie himself), then the
 * stage's creatures, then its props, pickups and captives: each on a light and on a dark ground, at 3x, its name under it.
 */
#include <stdio.h>
#include <string.h>

#include "../foes.h"
#include "catalogue.h"
#include "npc/bird.h"
#include "painters.h"
#include "render/draw_birds.h"
#include "render/draw_util.h"
#include "render/text.h"
#include "sheet.h"
#include "sheet_barney.h"
#include "sheet_finale.h"
#include "sheet_wardrobe.h"
#include "world/stage.h"

#define SCALE 3
#define SHEET_W 1600
#define SHEET_H 2400
#define PAD 10
#define LABEL_H 16
#define SHOWS 226            /* a pixel that lets this much of the ground through or less is worth showing... */
#define SPILL 24             /* ...as far as this out from what is solid (a ghost's tail) */

typedef struct Page {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    int x, y, row_h;
} Page;

static void new_row(Page *page, const char *title)
{
    const TextStyle style = text_style_plain(0x101018, 0xffd860, 0xffffff);
    page->y += page->row_h + PAD;
    text_draw(page->renderer, title, PAD, page->y, 2, &style);
    page->y += LABEL_H + PAD;
    page->x = PAD;
    page->row_h = 0;
}

/* Puts the painted pixels of `mask` on the page at 3x, on the two grounds, with a label. */
static SDL_Rect shown_bounds(const Mask *mask)
{
    const SDL_Rect solid = mask_bounds(mask);
    int left = solid.x, right = solid.x + solid.w - 1, top = solid.y, bottom = solid.y + solid.h - 1;
    for (int y = solid.y - SPILL; y < solid.y + solid.h + SPILL; y++) {
        for (int x = solid.x - SPILL; x < solid.x + solid.w + SPILL; x++) {
            if (x >= 0 && y >= 0 && x < SHOT_W && y < SHOT_H && mask->through[y * SHOT_W + x] < SHOWS) {
                left = x < left ? x : left;
                right = x > right ? x : right;
                top = y < top ? y : top;
                bottom = y > bottom ? y : bottom;
            }
        }
    }
    return (SDL_Rect){ left, top, right - left + 1, bottom - top + 1 };
}

static void place(Page *page, const Mask *mask, const char *label)
{
    if (mask_empty(mask)) {
        return;
    }
    const SDL_Rect from = shown_bounds(mask);
    const int w = (from.w + 4) * SCALE, h = (from.h + 4) * SCALE;
    const int cell_w = (2 * w > text_width(label, 1) ? 2 * w : text_width(label, 1)) + PAD;
    if (page->x + cell_w > SHEET_W) {
        page->x = PAD;
        page->y += page->row_h + PAD;
        page->row_h = 0;
    }
    for (int side = 0; side < 2; side++) {
        const SDL_Rect ground = { page->x + side * w, page->y, w, h };
        SDL_SetRenderDrawColor(page->renderer, side == 0 ? 176 : 24, side == 0 ? 200 : 30, side == 0 ? 232 : 60, 255);
        SDL_RenderFillRect(page->renderer, &ground);
        for (int y = 0; y < from.h; y++) {
            for (int x = 0; x < from.w; x++) {
                const int at = (from.y + y) * SHOT_W + from.x + x;
                if (mask->through[at] < SHOWS) {
                    const uint32_t rgb = mask->paint[at];
                    const int through = mask->through[at];
                    const int under[3] = { side == 0 ? 176 : 24, side == 0 ? 200 : 30, side == 0 ? 232 : 60 };
                    int c[3];
                    for (int k = 0; k < 3; k++) {
                        const int v = (int)((rgb >> (16 - 8 * k)) & 0xffu) + under[k] * through / 255;
                        c[k] = v > 255 ? 255 : v;
                    }
                    const SDL_Rect dot = { ground.x + (x + 2) * SCALE, ground.y + (y + 2) * SCALE, SCALE, SCALE };
                    SDL_SetRenderDrawColor(page->renderer, (Uint8)c[0], (Uint8)c[1], (Uint8)c[2], 255);
                    SDL_RenderFillRect(page->renderer, &dot);
                }
            }
        }
    }
    const TextStyle style = text_style_plain(0x101018, 0xffffff, 0xffffff);
    text_draw(page->renderer, label, page->x, page->y + h + 2, 1, &style);
    page->x += cell_w;
    page->row_h = h + LABEL_H > page->row_h ? h + LABEL_H : page->row_h;
}

typedef struct Piece {
    int what;                   /* 0 the bird, 1 a pine, 2 Bernie */
} Piece;

static void paint_piece(Shot *shot, const void *context)
{
    const Piece *piece = context;
    if (piece->what == 0) {
        static BirdField field;
        birds_clear(&field);
        if (birds_add(&field, (Vec2){ 100.0f, 100.0f }, 3u)) {
            draw_bird_at(shot->renderer, &field.items[0], SHOT_W / 2, SHOT_H / 2);
        }
    } else {
        draw_sprite(shot->renderer, &shot->sheet, piece->what == 1 ? sprite_tree(1, 0) : SPRITE_PLAYER_0, SHOT_W / 2, SHOT_H / 3, false);
    }
}

static void place_creature(Page *page, Shot *shot, int kind)
{
    static const struct { Pose pose; int ticks; const char *tag; } k_poses[] = { { POSE_IDLE, 0, "" }, { POSE_IDLE, 24, " moving" }, { POSE_STRUCK, 4, " struck" } };
    static Mask mask;
    for (int i = 0; i < 3; i++) {
        Game game;
        pose_creature(&game, kind, k_poses[i].pose, k_poses[i].ticks);
        creature_mask(shot, kind, &game, &mask);
        game_free(&game);
        char label[80];
        snprintf(label, sizeof label, "%s%s", foe_info(kind)->name, k_poses[i].tag);
        place(page, &mask, label);
    }
}

bool draw_sheet(const char *stage, const char *dir)
{
    if (strcmp(stage, "finale") == 0) {
        return draw_finale_sheets(dir);             /* the finale's places and people have sheets of their own */
    }
    if (strcmp(stage, "barney") == 0) {
        return draw_barney_sheet(dir);              /* (no stage: the dog, everywhere he goes) */
    }
    if (strcmp(stage, "wardrobe") == 0) {
        return draw_wardrobe_sheet(dir);            /* (no stage: what he can wear) */
    }
    const StageList list = stage_list();
    const int index = stage_find(&list, stage);
    if (index < 0) {
        fprintf(stderr, "art-sheet: no stage with the key \"%s\"\n", stage);
        return false;
    }
    const LevelTheme theme = stage_at(&list, index)->theme;
    static Shot shot;
    static Mask mask;
    Page page = { 0 };
    page.surface = SDL_CreateRGBSurfaceWithFormat(0, SHEET_W, SHEET_H, 32, SDL_PIXELFORMAT_ARGB8888);
    page.renderer = page.surface != NULL ? SDL_CreateSoftwareRenderer(page.surface) : NULL;
    if (page.renderer == NULL || !shot_open(&shot)) {
        fprintf(stderr, "art-sheet: %s\n", SDL_GetError());
        return false;
    }
    SDL_SetRenderDrawColor(page.renderer, 56, 60, 72, 255);
    SDL_RenderClear(page.renderer);

    new_row(&page, "APPROVED ART");
    place_creature(&page, &shot, FOE_PENGUIN);
    place_creature(&page, &shot, FOE_BAT);
    static const char *const k_names[] = { "bird", "pine", "bernie" };
    for (int what = 0; what < 3; what++) {
        const Piece piece = { what };
        shot_mask(&shot, paint_piece, &piece, &mask);
        place(&page, &mask, k_names[what]);
    }
    new_row(&page, "CREATURES");
    for (int kind = 0; kind < FOE_ALL; kind++) {
        if (foe_info(kind)->home == theme) {
            place_creature(&page, &shot, kind);
        }
    }
    new_row(&page, "PROPS AND PICKUPS");
    for (int i = 0; i < catalogue_count(); i++) {
        const Entry *entry = catalogue_entry(i);
        if (entry->theme == theme) {
            catalogue_mask(&shot, entry, &mask);
            place(&page, &mask, entry->name);
        }
    }
    SDL_RenderFlush(page.renderer);
    const int used = page.y + page.row_h + PAD;
    SDL_Surface *crop = SDL_CreateRGBSurfaceWithFormatFrom(page.surface->pixels, SHEET_W, used < SHEET_H ? used : SHEET_H, 32, page.surface->pitch,
                                                           SDL_PIXELFORMAT_ARGB8888);
    char path[320];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, stage);
    const bool saved = crop != NULL && SDL_SaveBMP(crop, path) == 0;
    SDL_FreeSurface(crop);
    SDL_DestroyRenderer(page.renderer);
    SDL_FreeSurface(page.surface);
    shot_close(&shot);
    if (saved) {
        printf("art sheet: %s\n", path);
    }
    return saved;
}
