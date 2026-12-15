/*
 * dialog.c - A talk (see dialog.h).
 */
#include "world/dialog.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"

#define ACTION_BUTTONS (BUTTON_PUNCH | BUTTON_SNOW | BUTTON_CONFIRM | BUTTON_FIRE | BUTTON_ATTACK)

int dialog_columns(int view_w)
{
    const int room = view_w - 2 * DIALOG_MARGIN_PX - 2 * DIALOG_PAD_PX - DIALOG_ARROW_PX;
    return clampi(room / (DIALOG_ADVANCE_PX * DIALOG_SCALE), DIALOG_COLUMNS_MIN, DIALOG_COLUMNS_MAX);
}

bool dialog_is_advance(const Input *input)
{
    if ((input->pressed & ACTION_BUTTONS) != 0u) {
        return true;
    }
    return (input->pressed & BUTTON_JUMP) != 0u && (input->held & BUTTON_UP) == 0u;       /* (Up jumps too: that one is an arrow) */
}

/* Appends one wrapped line (at most `columns` letters) of `text` from `from` and returns where the next begins: at a space if it can break there, else in a long word. */
static int take_line(Dialog *dialog, const char *text, int from, int length)
{
    while (from < length && text[from] == ' ') {
        from++;
    }
    int end = from + dialog->columns;
    if (end >= length) {
        end = length;
    } else {
        int space = end;
        while (space > from && text[space] != ' ') {
            space--;
        }
        if (space > from) {
            end = space;                    /* break at the last space that fits */
        }
    }
    int to = end;
    while (to > from && text[to - 1] == ' ') {
        to--;
    }
    memcpy(dialog->lines[dialog->line_count], text + from, (size_t)(to - from));
    dialog->lines[dialog->line_count][to - from] = '\0';
    dialog->line_count++;
    return end;
}

static void begin_page(Dialog *dialog)
{
    const DialogLine *line = &dialog->script[dialog->page];
    char text[DIALOG_COLUMNS_MAX * DIALOG_MAX_LINES + 1];
    const size_t name_length = strlen(line->name);
    const size_t room = sizeof text - 1;
    size_t used = name_length < room ? name_length : room;
    memcpy(text, line->name, used);
    if (used + 2 <= room) {
        text[used++] = ':';
        text[used++] = ' ';
    }
    const size_t body = strlen(line->text) < room - used ? strlen(line->text) : room - used;
    memcpy(text + used, line->text, body);
    text[used + body] = '\0';

    dialog->line_count = 0;
    dialog->total = 0;
    const int length = (int)(used + body);
    for (int from = 0; from < length && dialog->line_count < DIALOG_MAX_LINES;) {
        from = take_line(dialog, text, from, length);
    }
    for (int i = 0; i < dialog->line_count; i++) {
        dialog->total += (int)strlen(dialog->lines[i]);
    }
    dialog->shown = 0.0f;
    dialog->top = 0;
    dialog->repeat = 0.0f;
}

bool dialog_open(Dialog *dialog, const DialogLine *script, int count, int columns)
{
    if (dialog == NULL || script == NULL || count <= 0) {
        return false;
    }
    *dialog = (Dialog){ .active = true, .script = script, .count = count, .columns = clampi(columns, DIALOG_COLUMNS_MIN, DIALOG_COLUMNS_MAX),
                        .lock = DIALOG_LOCK_TIME };
    begin_page(dialog);
    return true;
}

bool dialog_typing(const Dialog *dialog)
{
    return dialog->active && (int)dialog->shown < dialog->total;
}

int dialog_speaker(const Dialog *dialog)
{
    return dialog->active ? dialog->script[dialog->page].speaker : -1;
}

int dialog_letters_in(const Dialog *dialog, int line)
{
    int before = 0;
    for (int i = 0; i < line && i < dialog->line_count; i++) {
        before += (int)strlen(dialog->lines[i]);
    }
    const int length = line < dialog->line_count ? (int)strlen(dialog->lines[line]) : 0;
    return clampi((int)dialog->shown - before, 0, length);
}

/* The line the last letter on show is on. */
static int newest_line(const Dialog *dialog)
{
    int before = 0;
    for (int i = 0; i < dialog->line_count - 1; i++) {                  /* (what is shown never passes the last line's end, so that one needs no test) */
        before += (int)strlen(dialog->lines[i]);
        if ((int)dialog->shown <= before) {
            return i;
        }
    }
    return dialog->line_count - 1;
}

static int last_top(const Dialog *dialog)
{
    return dialog->line_count > DIALOG_ROWS ? dialog->line_count - DIALOG_ROWS : 0;
}

bool dialog_more_above(const Dialog *dialog)
{
    return dialog->active && dialog->top > 0;
}

bool dialog_more_below(const Dialog *dialog)
{
    return dialog->active && dialog->top < last_top(dialog);
}

/* The letters that came up between two counts, any but spaces? (the blip) */
static bool new_letter_between(const Dialog *dialog, int from, int to)
{
    int index = 0;
    for (int i = 0; i < dialog->line_count; i++) {
        for (const char *c = dialog->lines[i]; *c != '\0'; c++, index++) {
            if (index >= from && index < to && *c != ' ') {
                return true;
            }
        }
    }
    return false;
}

void dialog_update(Dialog *dialog, const Input *input)
{
    if (dialog == NULL || input == NULL) {
        return;
    }
    dialog->events = 0u;
    if (!dialog->active) {
        return;
    }
    dialog->lock = maxf(dialog->lock - TICK_DT, 0.0f);
    if (dialog_typing(dialog)) {
        const int before = (int)dialog->shown;
        dialog->shown += DIALOG_LETTERS_PER_SECOND * TICK_DT;
        if (dialog->shown > (float)dialog->total) {
            dialog->shown = (float)dialog->total;
        }
        if (new_letter_between(dialog, before, (int)dialog->shown)) {
            dialog->events |= DIALOG_EVENT_LETTER;
        }
        dialog->top = clampi(newest_line(dialog) - DIALOG_ROWS + 1, 0, last_top(dialog));        /* the box follows the typing */
    } else {
        /* The directionals scroll a long message once it is all there; a held one goes on. */
        const int way = (input_was_pressed(input, BUTTON_DOWN) || (input_is_held(input, BUTTON_DOWN) && dialog->repeat <= 0.0f) ? 1 : 0) -
                        (input_was_pressed(input, BUTTON_UP) || (input_is_held(input, BUTTON_UP) && dialog->repeat <= 0.0f) ? 1 : 0);
        dialog->repeat = way != 0 ? DIALOG_SCROLL_REPEAT : maxf(dialog->repeat - TICK_DT, 0.0f);
        if (!input_is_held(input, BUTTON_UP) && !input_is_held(input, BUTTON_DOWN)) {
            dialog->repeat = 0.0f;
        }
        dialog->top = clampi(dialog->top + way, 0, last_top(dialog));
    }
    if (dialog->lock > 0.0f || !dialog_is_advance(input)) {
        return;
    }
    if (dialog_typing(dialog)) {
        dialog->shown = (float)dialog->total;                      /* the rest at once */
        dialog->top = clampi(dialog->line_count - DIALOG_ROWS, 0, last_top(dialog));
        return;
    }
    dialog->page++;
    if (dialog->page >= dialog->count) {
        dialog->active = false;
        dialog->events |= DIALOG_EVENT_END;
        return;
    }
    begin_page(dialog);
    dialog->events |= DIALOG_EVENT_NEXT;
}
