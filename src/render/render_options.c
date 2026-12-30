/*
 * render_options.[ch] - Draws the options menu (see render_options.h).
 */
#include "render/render_options.h"

#include "core/config.h"
#include "render/menu_style.h"
#include "render/render_items.h"
#include "render/render_wardrobe.h"

/* The list, drawn as the pause menu draws its own. */
static void draw_list(SDL_Renderer *renderer, const OptionsMenu *options, int view_w, float time)
{
    const int pitch = 16;
    const int w = 128;
    const int h = 48 + pitch * OPTIONS_ITEM_COUNT;
    const int x = (view_w - w) / 2;
    const int y = (SCREEN_H - h) / 2;
    menu_panel(renderer, x, y, w, h);

    const char *heading = "OPTIONS";
    const TextStyle head = menu_gradient(k_menu_gold_rows, MENU_INK, MENU_DARK_RED, 1);
    text_draw(renderer, heading, (view_w - text_width(heading, 2)) / 2, y + 8, 2, &head);

    for (int item = 0; item < OPTIONS_ITEM_COUNT; item++) {
        const bool selected = item == options->selected;
        const char *label = options_label(item);
        const int ly = y + 30 + item * pitch;
        const TextStyle style = selected ? text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8)
                                         : text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
        text_draw(renderer, label, (view_w - text_width(label, 1)) / 2, ly, 1, &style);
        if (selected && menu_blink_on(time, 0.8f)) {
            const TextStyle arrow = text_style_plain(0x2a0a14, 0xff3b52, 0xff8a8a);
            text_draw_glyph(renderer, '>', x + 12, ly, 1.0f, &arrow);
            text_draw_glyph(renderer, '<', x + w - 12 - FONT_W, ly, 1.0f, &arrow);
        }
    }
    menu_hint(renderer, "ESC > BACK", view_w, y + h - 14, time);
}

void render_options(SDL_Renderer *renderer, const SpriteSheet *sheet, const OptionsMenu *options)
{
    const float time = (float)options->ticks / (float)TICKS_PER_SECOND;
    menu_fill(renderer, 0, 0, sheet->view_w, SCREEN_H, 0x02040c, 170);
    if (options->screen == OPTIONS_WARDROBE) {
        render_wardrobe(renderer, sheet, &options->wardrobe, &options->outfit, options->beaten, time);
    } else if (options->screen == OPTIONS_ITEMS) {
        render_items(renderer, sheet, &options->items_page, &options->items, &options->outfit, time);
    } else {
        draw_list(renderer, options, sheet->view_w, time);
    }
}
