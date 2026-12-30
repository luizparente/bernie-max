/* The options menu, its wardrobe and its items (ui/options.h, ui/wardrobe.h, ui/items_page.h, on the squares of ui/squares.h). */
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
    return rig->options.wardrobe.section == piece && rig->options.wardrobe.index == index;
}

/* The cursor's square is seen whole in the window. */
static bool cursor_is_seen(const SquareGrid *grid, const SquareCursor *w)
{
    const Rect cell = squares_cell(grid, w->section, w->index);
    return (int)cell.y >= w->scroll && (int)(cell.y + cell.h) <= w->scroll + grid->view_h;
}

static void test_the_pages_open_and_escape_goes_back_one_at_a_time(void)
{
    Rig rig;
    memset(&rig, 0, sizeof rig);
    rig.options.outfit.worn[OUTFIT_HAT] = 7;
    CHECK(rig.options.screen == OPTIONS_CLOSED);
    options_open(&rig.options);
    CHECK(rig.options.screen == OPTIONS_LIST && rig.options.selected == OPTIONS_ITEM_WARDROBE);
    CHECK(rig.options.outfit.worn[OUTFIT_HAT] == 7);          /* opening changes nothing he wears */
    CHECK(tap(&rig, BUTTON_DOWN) == MENU_EVENT_MOVE && rig.options.selected == OPTIONS_ITEM_ITEMS);
    CHECK(tap(&rig, BUTTON_DOWN) == MENU_EVENT_MOVE && rig.options.selected == OPTIONS_ITEM_WARDROBE);     /* round */
    CHECK(tap(&rig, BUTTON_UP) == MENU_EVENT_MOVE && rig.options.selected == OPTIONS_ITEM_ITEMS);
    CHECK(tap(&rig, BUTTON_UP) == MENU_EVENT_MOVE && rig.options.selected == OPTIONS_ITEM_WARDROBE);
    CHECK(rig.options.ticks == 8);
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(rig.options.screen == OPTIONS_WARDROBE);
    CHECK(at(&rig, OUTFIT_HAT, 7));                           /* on the hat he wears */
    tick(&rig, 0, true);
    CHECK(rig.options.screen == OPTIONS_LIST && rig.options.events == MENU_EVENT_BACK);
    tick(&rig, 0, true);
    CHECK(rig.options.screen == OPTIONS_CLOSED && rig.options.events == MENU_EVENT_BACK);
    CHECK(font_can_write(options_label(OPTIONS_ITEM_WARDROBE)));
    CHECK(strcmp(options_label(OPTIONS_ITEM_WARDROBE), "WARDROBE") == 0);
    CHECK(font_can_write(options_label(OPTIONS_ITEM_ITEMS)) && strcmp(options_label(OPTIONS_ITEM_ITEMS), "ITEMS") == 0);
    CHECK(options_label(OPTIONS_ITEM_COUNT)[0] == '\0' && options_label(-1)[0] == '\0');
}

static void test_choosing_wears_it_at_once_and_only_that_piece(void)
{
    const uint32_t keys[] = { BUTTON_CONFIRM, BUTTON_PUNCH, BUTTON_JUMP };
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        Rig rig;
        open_wardrobe(&rig);
        CHECK(tap(&rig, BUTTON_RIGHT) == MENU_EVENT_MOVE);
        CHECK(rig.options.outfit.worn[OUTFIT_HAT] == 0);      /* looking is not wearing */
        CHECK(tap(&rig, keys[k]) == MENU_EVENT_CHOOSE);
        CHECK(rig.options.outfit.worn[OUTFIT_HAT] == 1);
        CHECK(rig.options.outfit.worn[OUTFIT_SHIRT] == 0 && rig.options.outfit.worn[OUTFIT_SCARF] == 0);
        CHECK(rig.options.screen == OPTIONS_WARDROBE);          /* ...and it stays open for another */
    }
}

/* The armor is there from the beginning, and refused until the game is beaten; a shirt chosen after it takes it off. */
static void test_a_costume_waits_for_the_end_of_the_game(void)
{
    Rig rig;
    open_wardrobe(&rig);
    (void)tap(&rig, BUTTON_RIGHT);
    (void)tap(&rig, BUTTON_UP);
    CHECK(at(&rig, OUTFIT_COSTUME, COSTUME_KNIGHT));
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_REFUSE);
    CHECK(outfit_costume(&rig.options.outfit) == COSTUME_NONE);
    rig.options.beaten = true;
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(outfit_costume(&rig.options.outfit) == COSTUME_KNIGHT);
    (void)tap(&rig, BUTTON_DOWN);
    CHECK(at(&rig, OUTFIT_HAT, 1) && tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(outfit_costume(&rig.options.outfit) == COSTUME_NONE && outfit_hat(&rig.options.outfit) == HAT_SANTA);
}

static void test_left_and_right_go_round_their_row(void)
{
    Rig rig;
    open_wardrobe(&rig);
    CHECK(tap(&rig, BUTTON_LEFT) == MENU_EVENT_MOVE);
    CHECK(at(&rig, OUTFIT_HAT, SQUARES_COLS - 1));
    (void)tap(&rig, BUTTON_RIGHT);
    CHECK(at(&rig, OUTFIT_HAT, 0));
    for (int i = 0; i < SQUARES_COLS; i++) {
        (void)tap(&rig, BUTTON_RIGHT);
    }
    CHECK(at(&rig, OUTFIT_HAT, 0));
}

/* Down through every row of every piece and round to the start; up is the same way back. */
static void test_up_and_down_go_through_every_row(void)
{
    for (int col = 0; col < SQUARES_COLS; col++) {
        Rig rig;
        open_wardrobe(&rig);
        for (int i = 0; i < col; i++) {
            (void)tap(&rig, BUTTON_RIGHT);
        }
        for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
            const int last = outfit_count(piece) - 1;
            for (int row = 0; row <= last / SQUARES_COLS; row++) {
                const int i = row * SQUARES_COLS + (col < COSTUME_COUNT ? col : piece == OUTFIT_COSTUME ? last : col);
                CHECK(at(&rig, piece, i));                                  /* (a short row: the last there is) */
                CHECK(tap(&rig, BUTTON_DOWN) == MENU_EVENT_MOVE);
            }
        }
        const int across = col < COSTUME_COUNT ? col : COSTUME_COUNT - 1;       /* where the costumes' short row left it */
        CHECK(at(&rig, OUTFIT_HAT, across));
        CHECK(tap(&rig, BUTTON_UP | BUTTON_JUMP) == MENU_EVENT_MOVE);       /* (Up also jumps: it only moves) */
        CHECK(at(&rig, OUTFIT_COSTUME, across));
        CHECK(tap(&rig, BUTTON_UP) == MENU_EVENT_MOVE);
        CHECK(at(&rig, OUTFIT_PANTS, outfit_count(OUTFIT_PANTS) - SQUARES_COLS + across));
        CHECK(rig.options.outfit.worn[OUTFIT_PANTS] == 0);
    }
}

static void test_the_squares_are_five_to_a_row_and_never_overlap(void)
{
    CHECK(SQUARES_COLS == 5);
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            const Rect cell = squares_cell(&k_wardrobe_grid, piece, i);
            CHECK(cell.w == cell.h);
            CHECK(cell.x >= (float)SQUARES_MARGIN && cell.x + cell.w <= (float)(SQUARES_W - SQUARES_MARGIN));
            CHECK(cell.y >= (float)(squares_heading_y(&k_wardrobe_grid, piece) + k_wardrobe_grid.heading_h));
            CHECK(cell.y + cell.h <= (float)squares_height(&k_wardrobe_grid));
            CHECK((int)cell.x == SQUARES_MARGIN + i % 5 * SQUARES_PITCH);
            for (int other = 0; other < i; other++) {
                CHECK(!rect_overlaps(cell, squares_cell(&k_wardrobe_grid, piece, other)));
            }
            if (piece + 1 < OUTFIT_PIECES) {
                CHECK(cell.y + cell.h < (float)squares_heading_y(&k_wardrobe_grid, piece + 1));
            }
        }
    }
}

static void test_the_window_follows_the_cursor(void)
{
    Rig rig;
    open_wardrobe(&rig);
    CHECK(squares_scroll_max(&k_wardrobe_grid) == squares_height(&k_wardrobe_grid) - k_wardrobe_grid.view_h && squares_scroll_max(&k_wardrobe_grid) > 0);
    CHECK(rig.options.wardrobe.scroll == 0);
    bool glided = false;
    for (int press = 0; press < 40; press++) {
        const uint32_t key = press < 20 ? BUTTON_DOWN : BUTTON_UP;
        const int before = rig.options.wardrobe.scroll;
        (void)tap(&rig, key);
        const int first = rig.options.wardrobe.scroll;
        for (int i = 0; i < 30; i++) {
            tick(&rig, 0, false);
            CHECK(rig.options.wardrobe.scroll >= 0 && rig.options.wardrobe.scroll <= squares_scroll_max(&k_wardrobe_grid));
        }
        CHECK(cursor_is_seen(&k_wardrobe_grid, &rig.options.wardrobe));
        glided = glided || (first != before && first != rig.options.wardrobe.scroll);
        if (rig.options.wardrobe.index < SQUARES_COLS) {       /* a piece's first row brings its name with it */
            CHECK(squares_heading_y(&k_wardrobe_grid, rig.options.wardrobe.section) >= rig.options.wardrobe.scroll);
        }
        const int settled = rig.options.wardrobe.scroll;
        tick(&rig, 0, false);
        CHECK(rig.options.wardrobe.scroll == settled);          /* and it is still */
    }
    CHECK(glided);                                              /* it moves there, it does not jump */
}

/* ---- The items ---- */

static void open_items(Rig *rig, ItemBag bag)
{
    memset(rig, 0, sizeof *rig);
    rig->options.items = bag;
    options_open(&rig->options);
    (void)tap(rig, BUTTON_DOWN);
    CHECK(tap(rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE);
    CHECK(rig->options.screen == OPTIONS_ITEMS);
    CHECK(rig->options.items_page.index == (int)bag.held);      /* on what is in his hand */
}

static void test_a_found_item_is_put_in_his_hand_and_one_not_found_is_refused(void)
{
    Rig rig;
    open_items(&rig, (ItemBag){ (1u << STAGE_ITEM_BOOMERANG) | (1u << STAGE_ITEM_ICY_SWORD), STAGE_ITEM_BOOMERANG });
    CHECK(tap(&rig, BUTTON_RIGHT) == MENU_EVENT_MOVE);           /* the lantern: not found */
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_REFUSE);
    CHECK(rig.options.items.held == STAGE_ITEM_BOOMERANG && rig.options.screen == OPTIONS_ITEMS);
    (void)tap(&rig, BUTTON_RIGHT);
    CHECK(rig.options.items.held == STAGE_ITEM_BOOMERANG);       /* looking is not taking */
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE && rig.options.items.held == STAGE_ITEM_ICY_SWORD);
    for (int i = 0; i < 3; i++) {
        (void)tap(&rig, BUTTON_LEFT);
    }
    CHECK(tap(&rig, BUTTON_CONFIRM) == MENU_EVENT_CHOOSE && rig.options.items.held == STAGE_ITEM_NONE);        /* his bare hands are always his */
    CHECK(rig.options.items.found == ((1u << STAGE_ITEM_BOOMERANG) | (1u << STAGE_ITEM_ICY_SWORD)));          /* and nothing is lost */
    tick(&rig, 0, true);
    CHECK(rig.options.screen == OPTIONS_LIST && rig.options.selected == OPTIONS_ITEM_ITEMS);
}

static void test_every_item_has_a_square_that_is_seen_without_scrolling(void)
{
    CHECK(squares_scroll_max(&k_items_grid) == 0);
    CHECK(squares_height(&k_items_grid) <= k_items_grid.view_h);
    for (int item = 0; item < STAGE_ITEM_COUNT; item++) {
        Rig rig;
        open_items(&rig, (ItemBag){ ~1u, (StageItem)item });
        CHECK(cursor_is_seen(&k_items_grid, &rig.options.items_page));
    }
}

void test_options(void)
{
    test_a_found_item_is_put_in_his_hand_and_one_not_found_is_refused();
    test_every_item_has_a_square_that_is_seen_without_scrolling();
    test_the_pages_open_and_escape_goes_back_one_at_a_time();
    test_choosing_wears_it_at_once_and_only_that_piece();
    test_a_costume_waits_for_the_end_of_the_game();
    test_left_and_right_go_round_their_row();
    test_up_and_down_go_through_every_row();
    test_the_squares_are_five_to_a_row_and_never_overlap();
    test_the_window_follows_the_cursor();
}
