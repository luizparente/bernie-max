/*
 * dialog.[ch] - A talk, in the manner of the old RPGs (the user, 2026-12-14, with Alex Kidd's shop as the picture): ONE message at a time, "NAME: what is said", typed
 * into a black box at the top of the screen one letter after another (DIALOG_LETTERS_PER_SECOND, a soft blip for each letter that the sfx observer plays).
 *
 * What the player does: any button that is not a movement button moves the talk on: while the message is still being typed it shows the rest at once, and when it is all
 * there it brings the next message (and the talk ends after the last one). The directionals scroll a message that is longer than the box (DIALOG_ROWS lines), up and down;
 * Left and Right do nothing. A directional is never an advance: the Up key also reads as the jump button, so a jump press that comes with Up is not one.
 *
 * The talk is data (DialogLine: who, what) wrapped to the box's width in columns (`dialog_columns`: the screen's width and the font's advance, which the world cannot
 * include, so DIALOG_ADVANCE_PX is a copy of it that test_dialog checks). While one is open the world stands still (game_meeting.h); everything here is a pure function of
 * the state and the input, so it is tested without a window. No SDL; presentation (render/draw_dialog.c) and sound (sound/sfx_dialog.c) only read it.
 */
#ifndef BERNIE_DIALOG_H
#define BERNIE_DIALOG_H

#include <stdbool.h>
#include <stdint.h>

#include "core/input.h"

enum {
    DIALOG_COLUMNS_MIN = 12,
    DIALOG_COLUMNS_MAX = 80,
    DIALOG_MAX_LINES = 24,          /* wrapped lines in one message */
    DIALOG_EVENT_LETTER = 1,        /* a letter (not a space) came up this tick */
    DIALOG_EVENT_NEXT = 2,          /* the next message began */
    DIALOG_EVENT_END = 4            /* the talk is over */
};

/* One message: who says it and what. */
typedef struct DialogLine {
    int speaker;                    /* an index the caller understands (game_meeting.h: DIALOG_BERNIE, DIALOG_CLAIRE) */
    const char *name;               /* shown before the colon, in capitals */
    const char *text;
} DialogLine;

typedef struct Dialog {
    bool active;
    const DialogLine *script;
    int count;                      /* messages in it */
    int page;                       /* the message now on show */
    int columns;                    /* letters to a line */
    char lines[DIALOG_MAX_LINES][DIALOG_COLUMNS_MAX + 1];     /* "NAME: text", wrapped */
    int line_count;
    int total;                      /* letters in the message (spaces included, line breaks not) */
    float shown;                    /* letters on show, counting up (a fraction is the time to the next) */
    int top;                        /* the first line in view */
    float lock;                     /* seconds before a button is read */
    float repeat;                   /* seconds to the next scrolled line while a directional is held */
    uint32_t events;                /* DIALOG_EVENT_* of the last tick */
} Dialog;

/* Letters that fit a line of a box on a screen `view_w` pixels wide (clamped to DIALOG_COLUMNS_MIN .. MAX). */
int dialog_columns(int view_w);

/* Opens the talk at its first message; false for no script or no messages (and nothing opens). */
bool dialog_open(Dialog *dialog, const DialogLine *script, int count, int columns);

/* One tick: types, reads the buttons, moves the talk on. */
void dialog_update(Dialog *dialog, const Input *input);

/* Is a message still being typed? */
bool dialog_typing(const Dialog *dialog);

/* The message on show is the `speaker` of whoever speaks (-1 when closed). */
int dialog_speaker(const Dialog *dialog);

/* How many letters of wrapped line `line` are on show now (0 .. its length). */
int dialog_letters_in(const Dialog *dialog, int line);

/* More lines above / below the ones in view (the box shows an arrow for each). */
bool dialog_more_above(const Dialog *dialog);
bool dialog_more_below(const Dialog *dialog);

/* The button that was pressed this tick moves the talk on: any but a directional (Up's own jump included). */
bool dialog_is_advance(const Input *input);

#endif /* BERNIE_DIALOG_H */
