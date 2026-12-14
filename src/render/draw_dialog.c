/*
 * draw_dialog.c - A talk, drawn (see draw_dialog.h).
 */
#include "render/draw_dialog.h"

#include <math.h>
#include <string.h>

#include "core/tuning.h"
#include "render/text.h"

#define BOX_BLACK 0x000000u
#define LETTER_WHITE 0xffffffu
#define ARROW_UNIT 1                /* an arrow is drawn in rows this tall: 7, 5, 3, 1 units wide */
#define ARROW_BLINK_HZ 2.5f

static void fill(SDL_Renderer *renderer, int x, int y, int w, int h, uint32_t rgb)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)((rgb >> 16) & 0xffu), (Uint8)((rgb >> 8) & 0xffu), (Uint8)(rgb & 0xffu), 255);
    const SDL_Rect rect = { x, y, w, h };
    SDL_RenderFillRect(renderer, &rect);
}

/* A solid triangle pointing up or down, centred on `cx`, its top at `y`. */
static void arrow(SDL_Renderer *renderer, int cx, int y, bool down)
{
    for (int row = 0; row < 4; row++) {
        const int units = down ? 7 - 2 * row : 1 + 2 * row;
        fill(renderer, cx - units * ARROW_UNIT / 2, y + row * ARROW_UNIT, units * ARROW_UNIT, ARROW_UNIT, LETTER_WHITE);
    }
}

void draw_dialog(SDL_Renderer *renderer, const Dialog *dialog, int view_w, float time)
{
    if (!dialog->active) {
        return;
    }
    const int line_h = FONT_H * DIALOG_SCALE + DIALOG_LINE_GAP_PX;
    const int box_w = view_w - 2 * DIALOG_MARGIN_PX;
    const int box_h = 2 * DIALOG_PAD_PX + DIALOG_ROWS * line_h - DIALOG_LINE_GAP_PX;
    fill(renderer, DIALOG_MARGIN_PX, DIALOG_MARGIN_PX, box_w, box_h, BOX_BLACK);

    TextStyle style = text_style_plain(BOX_BLACK, LETTER_WHITE, LETTER_WHITE);
    style.outlined = false;                       /* white on black, nothing else */
    style.top_edge = false;
    for (int row = 0; row < DIALOG_ROWS; row++) {
        const int line = dialog->top + row;
        if (line >= dialog->line_count) {
            break;
        }
        const int letters = dialog_letters_in(dialog, line);
        char text[DIALOG_COLUMNS_MAX + 1];
        memcpy(text, dialog->lines[line], (size_t)letters);
        text[letters] = '\0';
        text_draw(renderer, text, DIALOG_MARGIN_PX + DIALOG_PAD_PX, DIALOG_MARGIN_PX + DIALOG_PAD_PX + row * line_h, DIALOG_SCALE, &style);
    }
    const int arrow_x = DIALOG_MARGIN_PX + box_w - DIALOG_PAD_PX - 7 * ARROW_UNIT / 2;
    if (dialog_more_above(dialog)) {
        arrow(renderer, arrow_x, DIALOG_MARGIN_PX + 4, false);
    }
    const bool blink = fmodf(time * ARROW_BLINK_HZ, 1.0f) < 0.6f;
    if (dialog_more_below(dialog) || (!dialog_typing(dialog) && blink)) {
        arrow(renderer, arrow_x, DIALOG_MARGIN_PX + box_h - 4 - 4 * ARROW_UNIT, true);
    }
}
