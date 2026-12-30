/*
 * test_items_draw.c - The squares of the ITEMS page (render/item_icons.h): every item is in the middle of its own, whole,
 * in colour and in greys, and a renderer that cannot make them leaves the rest of the game as it is.
 */
#include <SDL.h>
#include <stdlib.h>

#include "platform/platform.h"
#include "render/item_icons.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "ui/squares.h"

typedef struct Icon {
    uint32_t pixels[SQUARES_CELL][SQUARES_CELL];
} Icon;

static Icon icon_of(SDL_Renderer *renderer, const SpriteSheet *sheet, StageItem item, bool found)
{
    static Icon icon;
    const SDL_Rect square = { 0, 0, SQUARES_CELL, SQUARES_CELL };
    draw_item_icon(renderer, sheet, item, found, 0, 0);
    CHECK(SDL_RenderReadPixels(renderer, &square, SDL_PIXELFORMAT_ARGB8888, icon.pixels, SQUARES_CELL * 4) == 0);
    return icon;
}

static int apart(uint32_t a, uint32_t b)
{
    int sum = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        sum += abs((int)(a >> shift & 255u) - (int)(b >> shift & 255u));
    }
    return sum;
}

static void test_every_item_is_whole_and_in_the_middle_of_its_square(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    enum { CLEARLY = 140 };                                                     /* the thing itself, not its glow */
    const Icon room = icon_of(renderer, sheet, STAGE_ITEM_NONE, true);
    for (int item = STAGE_ITEM_NONE + 1; item < STAGE_ITEM_COUNT; item++) {
        const Icon icon = icon_of(renderer, sheet, (StageItem)item, true);
        int left = SQUARES_CELL, right = -1, top = SQUARES_CELL, bottom = -1;
        for (int y = 0; y < SQUARES_CELL; y++) {
            for (int x = 0; x < SQUARES_CELL; x++) {
                if (apart(icon.pixels[y][x], room.pixels[y][x]) > CLEARLY) {
                    left = x < left ? x : left;
                    right = x > right ? x : right;
                    top = y < top ? y : top;
                    bottom = y > bottom ? y : bottom;
                }
            }
        }
        CHECK(right >= left);
        CHECK(item != STAGE_ITEM_FAN || right - left > 28);                     /* open: folded it is 23 px wide */
        CHECK(left >= 1 && top >= 1 && right <= SQUARES_CELL - 2 && bottom <= SQUARES_CELL - 2);       /* inside the square's edge */
        CHECK(abs(left + right - (SQUARES_CELL - 1)) <= 5 && abs(top + bottom - (SQUARES_CELL - 1)) <= 5);
    }
}

static void check_greys(const Icon *icon)
{
    for (int i = 0; i < SQUARES_CELL * SQUARES_CELL; i++) {
        const uint32_t p = icon->pixels[i / SQUARES_CELL][i % SQUARES_CELL];
        const int r = (int)(p >> 16 & 255u);
        const int b = (int)(p & 255u);
        CHECK(abs(r - (int)(p >> 8 & 255u)) <= 24 && abs(r - b) <= 48);         /* (a touch of the menu's blue) */
    }
}

/* The wardrobe's: a costume that is not his to wear yet is seen, and in greys. */
static void test_a_locked_costume_is_in_greys(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    Icon seen[COSTUME_COUNT];
    const SDL_Rect square = { 0, 0, SQUARES_CELL, SQUARES_CELL };
    for (int costume = 0; costume < COSTUME_COUNT; costume++) {
        draw_locked_costume(renderer, sheet, costume, 0, 0);
        CHECK(SDL_RenderReadPixels(renderer, &square, SDL_PIXELFORMAT_ARGB8888, seen[costume].pixels, SQUARES_CELL * 4) == 0);
        check_greys(&seen[costume]);
    }
    int changed = 0;
    for (int i = 0; i < SQUARES_CELL * SQUARES_CELL; i++) {
        changed += seen[COSTUME_KNIGHT].pixels[i / SQUARES_CELL][i % SQUARES_CELL] != seen[COSTUME_NONE].pixels[i / SQUARES_CELL][i % SQUARES_CELL];
    }
    CHECK(changed > 150);
}

static void test_one_he_has_not_found_is_in_greys(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    for (int item = STAGE_ITEM_NONE + 1; item < STAGE_ITEM_COUNT; item++) {
        const Icon icon = icon_of(renderer, sheet, (StageItem)item, false);
        check_greys(&icon);
    }
}

static void test_icons_that_cannot_be_made_are_none(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    static const Fault k_faults[] = { FAULT_CREATE_TEXTURE, FAULT_SURFACE, FAULT_TEXTURE_FROM_SURFACE };
    SDL_Texture *const target = SDL_GetRenderTarget(renderer);
    for (int i = 0; i < 3; i++) {
        fault_reset();
        fault_arm(k_faults[i], 0);
        CHECK(item_icons_create(renderer, sheet) == NULL);
        CHECK(fault_fired(k_faults[i]));
        CHECK(SDL_GetRenderTarget(renderer) == target);
    }
    fault_reset();
}

void test_the_items_drawn(void)
{
    fault_reset();
    script_set(NULL, 0, 0);
    Platform platform;
    SpriteSheet sheet;
    CHECK(platform_init(&platform));
    CHECK(SDL_RenderSetLogicalSize(platform.renderer, 0, 0) == 0);      /* one pixel drawn is one pixel read back (the platform blows them up to fill the screen) */
    CHECK(sprites_create(&sheet, platform.renderer, platform.view.width));
    CHECK(sheet.items != NULL);
    test_every_item_is_whole_and_in_the_middle_of_its_square(platform.renderer, &sheet);
    test_one_he_has_not_found_is_in_greys(platform.renderer, &sheet);
    test_a_locked_costume_is_in_greys(platform.renderer, &sheet);
    test_icons_that_cannot_be_made_are_none(platform.renderer, &sheet);
    sprites_destroy(&sheet);
    platform_shutdown(&platform);
}
