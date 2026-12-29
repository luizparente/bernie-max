/* The options menu and its wardrobe (ui/options.h, ui/wardrobe.h). */
#include <string.h>

#include "ui/font.h"
#include "ui/menu.h"
#include "ui/options.h"
#include "test.h"

typedef struct Rig {
    OptionsMenu options;
    Input input;
} Rig;

static void tick(Rig *rig, uint32_t held, bool escape)
{
    input_update(&rig->input, held);
    options_update(&rig->options, &rig->input, escape);
}

/* A press, and the key let go; what the press was heard as. */
static unsigned tap(Rig *rig, uint32_t button)
{
    tick(rig, button, false);
    const unsigned events = rig->options.events;
    tick(rig, 0, false);
    CHECK(rig->options.events == 0u);
    return events;
}

static void open_wardrobe(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    options_open(&rig->options);
    CHECK(tap(rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(rig->options.screen == OPTIONS_WARDROBE);
}

static bool at(const Rig *rig, int piece, int index)
{
    return rig->options.wardrobe.piece == piece && rig->options.wardrobe.index == index;
}

/* The cursor's square is seen whole in the window. */
static bool cursor_is_seen(const Wardrobe *w)
{
    const Rect cell = wardrobe_cell(w->piece, w->index);
    return (int)cell.y >= w->scroll && (int)(cell.y + cell.h) <= w->scroll + WARDROBE_VIEW_H;
}

static void test_the_pages_open_and_escape_goes_back_one_at_a_time(void)
{
    Rig rig;
    memset(&rig, 0, sizeof rig);
    rig.options.outfit.worn[OUTFIT_SHIRT] = 7;
    CHECK(rig.options.screen == OPTIONS_CLOSED);
    options_open(&rig.options);
    CHECK(rig.options.screen == OPTIONS_LIST && rig.options.selected == OPTIONS_ITEM_WARDROBE);
    CHECK(rig.options.outfit.worn[OUTFIT_SHIRT] == 7);          /* opening changes nothing he wears */
    CHECK(tap(&rig, BUTTON_DOWN) == 0u);                        /* one entry: nowhere to go */
    CHECK(rig.options.ticks == 2);
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(rig.options.screen == OPTIONS_WARDROBE);
    CHECK(at(&rig, OUTFIT_SHIRT, 7));                           /* on the shirt he wears */
    tick(&rig, 0, true);
    CHECK(rig.options.screen == OPTIONS_LIST && rig.options.events == MENU_EVENT_BACK);
    tick(&rig, 0, true);
    CHECK(rig.options.screen == OPTIONS_CLOSED && rig.options.events == MENU_EVENT_BACK);
    CHECK(font_can_write(options_label(OPTIONS_ITEM_WARDROBE)));
    CHECK(strcmp(options_label(OPTIONS_ITEM_WARDROBE), "WARDROBE") == 0);
    CHECK(options_label(OPTIONS_ITEM_COUNT)[0] == '\0');
}

static void test_choosing_wears_it_at_once_and_only_that_piece(void)
{
    const uint32_t keys[] = { BUTTON_CONFIRM, BUTTON_PUNCH, BUTTON_JUMP };
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        Rig rig;
        open_wardrobe(&rig);
        CHECK(tap(&rig, BUTTON_RIGHT) == MENU_EVENT_MOVE);
        CHECK(rig.options.outfit.worn[OUTFIT_SHIRT] == 0);      /* looking is not wearing */
        CHECK(tap(&rig, keys[k]) == MENU_EVENT_CHOOSE);
        CHECK(rig.options.outfit.worn[OUTFIT_SHIRT] == 1);
        CHECK(rig.options.outfit.worn[OUTFIT_PANTS] == 0 && rig.options.outfit.worn[OUTFIT_SCARF] == 0);
        CHECK(rig.options.screen == OPTIONS_WARDROBE);          /* ...and it stays open for another */
    }
}

static void test_left_and_right_go_round_their_row(void)
{
    Rig rig;
    open_wardrobe(&rig);
    CHECK(tap(&rig, BUTTON_LEFT) == MENU_EVENT_MOVE);
    CHECK(at(&rig, OUTFIT_SHIRT, WARDROBE_COLS - 1));
    (void)tap(&rig, BUTTON_RIGHT);
    CHECK(at(&rig, OUTFIT_SHIRT, 0));
    for (int i = 0; i < WARDROBE_COLS; i++) {
        (void)tap(&rig, BUTTON_RIGHT);
    }
    CHECK(at(&rig, OUTFIT_SHIRT, 0));
}

/* Down through every row of every piece and round to the start; up is the same way back. */
static void test_up_and_down_go_through_every_row(void)
{
    for (int col = 0; col < WARDROBE_COLS; col++) {
        Rig rig;
        open_wardrobe(&rig);
        for (int i = 0; i < col; i++) {
            (void)tap(&rig, BUTTON_RIGHT);
        }
        for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
            for (int i = col; i < outfit_count(piece); i += WARDROBE_COLS) {
                CHECK(at(&rig, piece, i));
                CHECK(tap(&rig, BUTTON_DOWN) == MENU_EVENT_MOVE);
            }
        }
        CHECK(at(&rig, OUTFIT_SHIRT, col));
        CHECK(tap(&rig, BUTTON_UP | BUTTON_JUMP) == MENU_EVENT_MOVE);       /* (Up also jumps: it only moves) */
        CHECK(at(&rig, OUTFIT_SCARF, outfit_count(OUTFIT_SCARF) - WARDROBE_COLS + col));
        CHECK(rig.options.outfit.worn[OUTFIT_SCARF] == 0);
    }
}

static void test_the_squares_are_five_to_a_row_and_never_overlap(void)
{
    CHECK(WARDROBE_COLS == 5);
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            const Rect cell = wardrobe_cell(piece, i);
            CHECK(cell.w == cell.h);
            CHECK(cell.x >= (float)WARDROBE_MARGIN && cell.x + cell.w <= (float)(WARDROBE_W - WARDROBE_MARGIN));
            CHECK(cell.y >= (float)(wardrobe_heading_y(piece) + WARDROBE_HEADING_H));
            CHECK(cell.y + cell.h <= (float)wardrobe_height());
            CHECK((int)cell.x == WARDROBE_MARGIN + i % 5 * WARDROBE_PITCH);
            for (int other = 0; other < i; other++) {
                CHECK(!rect_overlaps(cell, wardrobe_cell(piece, other)));
            }
            if (piece + 1 < OUTFIT_PIECES) {
                CHECK(cell.y + cell.h < (float)wardrobe_heading_y(piece + 1));
            }
        }
    }
}

static void test_the_window_follows_the_cursor(void)
{
    Rig rig;
    open_wardrobe(&rig);
    CHECK(wardrobe_scroll_max() == wardrobe_height() - WARDROBE_VIEW_H && wardrobe_scroll_max() > 0);
    CHECK(rig.options.wardrobe.scroll == 0);
    bool glided = false;
    for (int press = 0; press < 40; press++) {
        const uint32_t key = press < 20 ? BUTTON_DOWN : BUTTON_UP;
        const int before = rig.options.wardrobe.scroll;
        (void)tap(&rig, key);
        const int first = rig.options.wardrobe.scroll;
        for (int i = 0; i < 30; i++) {
            tick(&rig, 0, false);
            CHECK(rig.options.wardrobe.scroll >= 0 && rig.options.wardrobe.scroll <= wardrobe_scroll_max());
        }
        CHECK(cursor_is_seen(&rig.options.wardrobe));
        glided = glided || (first != before && first != rig.options.wardrobe.scroll);
        if (rig.options.wardrobe.index < WARDROBE_COLS) {       /* a piece's first row brings its name with it */
            CHECK(wardrobe_heading_y(rig.options.wardrobe.piece) >= rig.options.wardrobe.scroll);
        }
        const int settled = rig.options.wardrobe.scroll;
        tick(&rig, 0, false);
        CHECK(rig.options.wardrobe.scroll == settled);          /* and it is still */
    }
    CHECK(glided);                                              /* it moves there, it does not jump */
}

void test_options(void)
{
    test_the_pages_open_and_escape_goes_back_one_at_a_time();
    test_choosing_wears_it_at_once_and_only_that_piece();
    test_left_and_right_go_round_their_row();
    test_up_and_down_go_through_every_row();
    test_the_squares_are_five_to_a_row_and_never_overlap();
    test_the_window_follows_the_cursor();
}
