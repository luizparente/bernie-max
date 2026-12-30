/*
 * items_shots.h - The ITEMS page of the options menu (ui/items_page.h): with nothing found, with a few, and with all of
 * them, on the widest and the narrowest screen; and him in the stage with what he took from it in his hand. Included by
 * render_shots.c (`render-shots DIR items` makes just these).
 */
#ifndef BERNIE_ITEMS_SHOTS_H
#define BERNIE_ITEMS_SHOTS_H

#include "render/render_items.h"
#include "world/game_items.h"

/* The page over a paused stage, as it is after `presses`. */
static bool shoot_items_page(const char *dir, const char *name, int view_w, ItemBag bag, const uint32_t *presses, int count)
{
    Canvas canvas;
    if (!canvas_create(&canvas, view_w)) {
        return false;
    }
    Scene scene = { .view_w = view_w };
    bool ok = scene_init(&scene);
    if (ok) {
        scene_ticks(&scene, BUTTON_RIGHT, 40);
        scene.game.items_found = bag.found;
        ok = game_take_in_hand(&scene.game, bag.held);
        Pause pause;
        pause_open_with_map(&pause);
        pause.options.items = bag;
        static const uint32_t k_open[] = { BUTTON_DOWN, BUTTON_DOWN, BUTTON_CONFIRM, BUTTON_DOWN, BUTTON_CONFIRM };
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 5 + count; i++) {
            input_update(&input, i < 5 ? k_open[i] : presses[i - 5]);
            pause_update(&pause, &input, false);
            input_update(&input, 0);
            pause_update(&pause, &input, false);
        }
        ok = ok && (pause.options.items.held == bag.held || game_take_in_hand(&scene.game, pause.options.items.held));
        render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        render_pause(canvas.renderer, &canvas.sheet, &pause);
        SDL_RenderPresent(canvas.renderer);
        ok = ok && write_scaled(canvas.target, dir, name);
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_items(const char *dir)
{
    const int wide = view_fit(1920, 1080).width;
    const ItemBag none = { 0u, STAGE_ITEM_NONE };
    const ItemBag few = { (1u << STAGE_ITEM_BOOMERANG) | (1u << STAGE_ITEM_LANTERN) | (1u << STAGE_ITEM_ICY_SWORD) | (1u << STAGE_ITEM_TORCH), STAGE_ITEM_LANTERN };
    const ItemBag all = { ~1u & ((1u << STAGE_ITEM_COUNT) - 1u), STAGE_ITEM_BOW };
    const uint32_t to_the_shield[] = { BUTTON_RIGHT, BUTTON_DOWN, BUTTON_DOWN };
    const uint32_t take_the_sword[] = { BUTTON_RIGHT, BUTTON_CONFIRM };
    return shoot_items_page(dir, "99_items_a_none", wide, none, NULL, 0) &&
           shoot_items_page(dir, "99_items_b_few", wide, few, take_the_sword, 2) &&
           shoot_items_page(dir, "99_items_c_not_found", wide, few, to_the_shield, 3) &&
           shoot_items_page(dir, "99_items_d_all", wide, all, NULL, 0) &&
           shoot_items_page(dir, "99_items_e_narrow", MIN_SCREEN_W, few, NULL, 0);
}

#endif /* BERNIE_ITEMS_SHOTS_H */
