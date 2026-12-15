/*
 * test_dialog.c - The talk (world/dialog.h) and Bernie's meeting with Claire (world/game_meeting.h): the wrapping, the typing, what each button does, the scrolling of a long
 * message, that the world stands still while they talk, that the game goes on after, that she is saved as his only once they have met, and the sounds of the letters.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "ui/font.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/dialog.h"
#include "world/game.h"
#include "world/game_meeting.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480

static const DialogLine k_short[] = {
    { 0, "BERNIE", "Hi!" },
    { 1, "CLAIRE", "Hello there, Bernie." }
};

static const DialogLine k_long[] = {
    { 0, "BERNIE", "This is a very long message that cannot possibly fit in three lines of a narrow box, so the player has to scroll it up and down to read it all, line by line." }
};

static Input press(uint32_t buttons)
{
    Input input = { 0, 0, 0 };
    input_update(&input, buttons);
    return input;
}

/* One tick with `held` buttons, the way the game feeds them (edges from the previous tick). */
static void tick(Dialog *dialog, Input *input, uint32_t held)
{
    input_update(input, held);
    dialog_update(dialog, input);
}

static void type_all(Dialog *dialog, Input *input)
{
    for (int i = 0; i < 30 * TICKS_PER_SECOND && dialog_typing(dialog); i++) {
        tick(dialog, input, 0u);
    }
}

static void wait_out_the_lock(Dialog *dialog, Input *input)
{
    for (int i = 0; i < (int)(DIALOG_LOCK_TIME * (float)TICKS_PER_SECOND) + 2; i++) {
        tick(dialog, input, 0u);
    }
}

static void test_the_box_is_as_wide_as_the_screen_allows(void)
{
    CHECK(DIALOG_ADVANCE_PX == FONT_ADVANCE);                                        /* world cannot include the font: its copy must not drift */
    CHECK(dialog_columns(256) >= DIALOG_COLUMNS_MIN && dialog_columns(256) < dialog_columns(480));
    CHECK(dialog_columns(480) == (480 - 2 * DIALOG_MARGIN_PX - 2 * DIALOG_PAD_PX - DIALOG_ARROW_PX) / (DIALOG_ADVANCE_PX * DIALOG_SCALE));
    CHECK(dialog_columns(10) == DIALOG_COLUMNS_MIN && dialog_columns(100000) == DIALOG_COLUMNS_MAX);
}

static void test_a_message_is_named_and_wrapped_at_spaces_and_a_long_word_is_broken(void)
{
    Dialog dialog;
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    CHECK(dialog.active && dialog.line_count == 1 && strcmp(dialog.lines[0], "BERNIE: Hi!") == 0);
    CHECK(dialog.total == (int)strlen("BERNIE: Hi!") && dialog_speaker(&dialog) == 0);
    CHECK(dialog_open(&dialog, k_long, 1, 20));
    CHECK(dialog.line_count > DIALOG_ROWS);
    for (int i = 0; i < dialog.line_count; i++) {
        CHECK((int)strlen(dialog.lines[i]) <= 20 && dialog.lines[i][0] != ' ');
        CHECK(dialog.lines[i][strlen(dialog.lines[i]) - 1] != ' ');
    }
    CHECK(strncmp(dialog.lines[0], "BERNIE: This is a", 17) == 0);
    /* A word longer than a line is cut where the line ends. */
    static const DialogLine k_word[] = { { 0, "A", "Supercalifragilisticexpialidocious" } };
    CHECK(dialog_open(&dialog, k_word, 1, DIALOG_COLUMNS_MIN));
    int longest = 0;
    for (int i = 0; i < dialog.line_count; i++) {
        longest = (int)strlen(dialog.lines[i]) > longest ? (int)strlen(dialog.lines[i]) : longest;
    }
    CHECK(dialog.line_count >= 3 && longest == DIALOG_COLUMNS_MIN);
    /* Too much text for DIALOG_MAX_LINES is cut, not overrun. */
    char big[2000];
    memset(big, 'x', sizeof big - 1);
    big[sizeof big - 1] = '\0';
    const DialogLine huge[] = { { 0, "B", big } };
    CHECK(dialog_open(&dialog, huge, 1, DIALOG_COLUMNS_MIN));
    CHECK(dialog.line_count <= DIALOG_MAX_LINES);
    /* Nothing to say, nothing opens. */
    Dialog none = { 0 };
    CHECK(!dialog_open(&none, NULL, 1, 20) && !dialog_open(&none, k_short, 0, 20) && !dialog_open(NULL, k_short, 1, 20) && !none.active);
    CHECK(dialog_speaker(&none) == -1 && !dialog_more_above(&none) && !dialog_more_below(&none));
}

static void test_the_letters_come_up_one_by_one_quicker_than_typing_with_an_event_for_each_blip(void)
{
    Dialog dialog;
    Input input = { 0, 0, 0 };
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    CHECK(dialog_letters_in(&dialog, 0) == 0 && dialog_typing(&dialog));
    int letters_seen = 0;
    int blips = 0;
    for (int i = 0; i < TICKS_PER_SECOND; i++) {
        tick(&dialog, &input, 0u);
        blips += (dialog.events & DIALOG_EVENT_LETTER) != 0u ? 1 : 0;
        CHECK(dialog_letters_in(&dialog, 0) >= letters_seen && dialog_letters_in(&dialog, 0) <= letters_seen + 1);       /* never more than one a tick */
        letters_seen = dialog_letters_in(&dialog, 0);
    }
    CHECK(!dialog_typing(&dialog) && letters_seen == dialog.total);                  /* 11 letters at 48 a second: done in a quarter of one */
    CHECK(blips >= 8 && blips <= dialog.total);                                      /* a blip for the letters, none for the space */
    /* The speed: a long message has typed DIALOG_LETTERS_PER_SECOND letters after a second. */
    CHECK(dialog_open(&dialog, k_long, 1, 20));
    for (int i = 0; i < TICKS_PER_SECOND; i++) {
        tick(&dialog, &input, 0u);
    }
    CHECK(dialog.shown > DIALOG_LETTERS_PER_SECOND - 2.0f && dialog.shown < DIALOG_LETTERS_PER_SECOND + 2.0f);
    CHECK(dialog_letters_in(&dialog, 99) == 0);
}

static void test_a_button_shows_the_rest_then_the_next_message_then_the_talk_ends(void)
{
    Dialog dialog;
    Input input = { 0, 0, 0 };
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    /* Held as the box opens, or pressed in its first half second: nothing. */
    tick(&dialog, &input, BUTTON_PUNCH);
    CHECK(dialog.page == 0 && dialog_typing(&dialog));
    tick(&dialog, &input, 0u);
    tick(&dialog, &input, BUTTON_PUNCH);
    CHECK(dialog.page == 0);
    wait_out_the_lock(&dialog, &input);
    CHECK(!dialog_typing(&dialog));                                                 /* (it has been typed by now) */
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    wait_out_the_lock(&dialog, &input);
    CHECK(dialog.page == 0 && dialog_letters_in(&dialog, 0) == dialog.total);
    /* Mid-typing a press shows the rest at once, and does not turn the page. */
    CHECK(dialog_open(&dialog, k_long, 1, 20));
    dialog.lock = 0.0f;
    tick(&dialog, &input, 0u);
    CHECK(dialog_typing(&dialog));
    tick(&dialog, &input, BUTTON_PUNCH);
    CHECK(!dialog_typing(&dialog) && dialog.page == 0 && dialog.active && dialog.shown == (float)dialog.total);
    /* When it is all there, the next press brings the next; a press that is held brings one only. */
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    wait_out_the_lock(&dialog, &input);
    tick(&dialog, &input, BUTTON_JUMP);
    CHECK(dialog.page == 1 && (dialog.events & DIALOG_EVENT_NEXT) && dialog_speaker(&dialog) == 1 && dialog_typing(&dialog));
    tick(&dialog, &input, BUTTON_JUMP);                                              /* still held: no new press */
    CHECK(dialog.page == 1 && !(dialog.events & DIALOG_EVENT_NEXT));
    type_all(&dialog, &input);
    tick(&dialog, &input, 0u);
    tick(&dialog, &input, BUTTON_CONFIRM);
    CHECK(!dialog.active && (dialog.events & DIALOG_EVENT_END));
    tick(&dialog, &input, 0u);                                                       /* closed: nothing happens, and nothing breaks */
    CHECK(!dialog.active && dialog.events == 0u);
    dialog_update(NULL, &input);
    dialog_update(&dialog, NULL);
}

static void test_every_button_that_is_not_a_movement_one_moves_it_on_and_no_movement_one_does(void)
{
    const uint32_t action[] = { BUTTON_PUNCH, BUTTON_SNOW, BUTTON_CONFIRM, BUTTON_FIRE, BUTTON_ATTACK, BUTTON_JUMP };
    for (size_t i = 0; i < sizeof action / sizeof action[0]; i++) {
        Dialog dialog;
        Input input = { 0, 0, 0 };
        CHECK(dialog_open(&dialog, k_short, 2, 40));
        wait_out_the_lock(&dialog, &input);
        tick(&dialog, &input, action[i]);
        CHECK(dialog.page == 1);
    }
    const uint32_t movement[] = { BUTTON_LEFT, BUTTON_RIGHT, BUTTON_UP, BUTTON_DOWN, BUTTON_UP | BUTTON_JUMP /* the Up key and a pad's up */, BUTTON_LEFT | BUTTON_RIGHT };
    for (size_t i = 0; i < sizeof movement / sizeof movement[0]; i++) {
        Dialog dialog;
        Input input = { 0, 0, 0 };
        CHECK(dialog_open(&dialog, k_short, 2, 40));
        wait_out_the_lock(&dialog, &input);
        tick(&dialog, &input, movement[i]);
        CHECK(dialog.page == 0 && dialog.active);
    }
    CHECK(!dialog_is_advance(&(Input){ BUTTON_LEFT, BUTTON_LEFT, 0 }));
    const Input jump = press(BUTTON_JUMP);
    CHECK(dialog_is_advance(&jump));
}

static void test_a_long_message_scrolls_with_the_directionals_and_only_once_it_is_all_there(void)
{
    Dialog dialog;
    Input input = { 0, 0, 0 };
    CHECK(dialog_open(&dialog, k_long, 1, 20));
    CHECK(dialog.line_count > DIALOG_ROWS);
    CHECK(!dialog_more_above(&dialog));
    /* While it types the box follows the newest line (and the directionals are not read). */
    for (int i = 0; i < 60 && dialog_typing(&dialog); i++) {
        tick(&dialog, &input, BUTTON_UP);
        CHECK(dialog.top <= dialog.line_count - DIALOG_ROWS);
    }
    type_all(&dialog, &input);
    CHECK(dialog.top == dialog.line_count - DIALOG_ROWS && dialog_more_above(&dialog) && !dialog_more_below(&dialog));
    tick(&dialog, &input, 0u);
    tick(&dialog, &input, BUTTON_UP);                                                /* up one line... */
    CHECK(dialog.top == dialog.line_count - DIALOG_ROWS - 1 && dialog_more_below(&dialog) && dialog.active);
    /* ...held, up another each DIALOG_SCROLL_REPEAT, and not past the top. */
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        tick(&dialog, &input, BUTTON_UP);
    }
    CHECK(dialog.top == 0 && !dialog_more_above(&dialog) && dialog_more_below(&dialog));
    tick(&dialog, &input, 0u);
    tick(&dialog, &input, BUTTON_DOWN);
    CHECK(dialog.top == 1);
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        tick(&dialog, &input, BUTTON_DOWN);
    }
    CHECK(dialog.top == dialog.line_count - DIALOG_ROWS);                           /* and not past the end */
    /* A held key goes a line at a time, not a line a tick. */
    tick(&dialog, &input, 0u);
    tick(&dialog, &input, BUTTON_UP);
    const int one = dialog.top;
    tick(&dialog, &input, BUTTON_UP);
    CHECK(dialog.top == one);
    /* Left and Right do nothing; a short message cannot be scrolled. */
    tick(&dialog, &input, BUTTON_LEFT | BUTTON_RIGHT);
    CHECK(dialog.top == one);
    CHECK(dialog_open(&dialog, k_short, 2, 40));
    type_all(&dialog, &input);
    tick(&dialog, &input, BUTTON_DOWN);
    CHECK(dialog.top == 0 && !dialog_more_below(&dialog));
}

/* ---- The meeting --------------------------------------------------------------------------------------------------------------------------------------------- */

static Game *workshop_game(const Carry *carry)
{
    static Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &params));
    carry_apply(&game, carry);
    return &game;
}

static void test_the_script_is_two_kids_one_message_at_a_time_in_the_fonts_letters(void)
{
    int count = 0;
    const DialogLine *script = game_meeting_script(&count);
    CHECK(count >= 7 && game_meeting_script(NULL) == script);
    CHECK(strcmp(script[0].name, "BERNIE") == 0 && script[0].speaker == DIALOG_BERNIE);       /* it begins with him, surprised */
    CHECK(strstr(script[1].text, "looking all over") != NULL && script[1].speaker == DIALOG_BERNIE);
    CHECK(script[2].speaker == DIALOG_CLAIRE && strcmp(script[2].name, "CLAIRE") == 0 && strstr(script[2].text, "sorry") != NULL);
    int mentions_witch = 0;
    for (int i = 0; i < count; i++) {
        CHECK(font_can_write(script[i].name) && font_can_write(script[i].text));
        CHECK((script[i].speaker == DIALOG_BERNIE) == (strcmp(script[i].name, "BERNIE") == 0));
        CHECK(strlen(script[i].text) < 100);                                                   /* a few lines, as kids talk */
        mentions_witch += strstr(script[i].text, "witch") != NULL ? 1 : 0;
    }
    CHECK(mentions_witch >= 1 && strcmp(script[count - 1].name, "BERNIE") == 0);
    CHECK(strstr(script[count - 2].text, "tracks") != NULL);
}

static void test_the_world_stands_still_while_they_talk_and_goes_on_after(void)
{
    Game *game = workshop_game(&(Carry){ 0 });
    CHECK(game->meeting == MEETING_PENDING && game->claire.present && !game_meeting_talking(game));
    CHECK(!carry_of(game).claire);                                                   /* not met: not his for good yet */
    Input input = { 0, 0, 0 };
    for (int i = 0; i < (int)(DIALOG_START_TIME * (float)TICKS_PER_SECOND) + 40 && !game_meeting_talking(game); i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    CHECK(game_meeting_talking(game) && game->meeting == MEETING_TALKING && game->dialog.active);
    CHECK(game->dialog.columns == dialog_columns(VIEW_W));
    CHECK(!carry_of(game).claire);                                                   /* cut short = not met */
    /* Everything stands still, and his buttons do nothing but talk. */
    const Vec2 him = game->player.body.pos;
    const Vec2 her = game->claire.player.body.pos;
    const int ticks = game->level_ticks;
    for (int i = 0; i < 90; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(game, &input);
    }
    CHECK(game->player.body.pos.x == him.x && game->player.body.pos.y == him.y);
    CHECK(game->claire.player.body.pos.x == her.x && game->level_ticks == ticks);
    /* Talk it through, one message a press. */
    int messages = 1;
    for (int i = 0; i < 4000 && game_meeting_talking(game); i++) {
        input_update(&input, (i % 6 == 0) ? BUTTON_PUNCH : 0u);
        const int before = game->dialog.page;
        game_update(game, &input);
        messages += game->dialog.page != before && game->dialog.active ? 1 : 0;
    }
    int count = 0;
    (void)game_meeting_script(&count);
    CHECK(!game_meeting_talking(game) && game->meeting == MEETING_NONE && messages == count);
    CHECK(carry_of(game).claire);                                                    /* they have met: she is his for good */
    /* The game goes on. */
    for (int i = 0; i < 30; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(game, &input);
    }
    CHECK(game->player.body.pos.x > him.x + 3.0f && game->level_ticks > ticks);
    for (int i = 0; i < 200; i++) {                                                  /* ...and it does not talk again */
        input_update(&input, 0u);
        game_update(game, &input);
    }
    CHECK(!game_meeting_talking(game));
    game_free(game);
}

static void test_a_level_nobody_armed_and_a_sister_he_has_met_never_talk(void)
{
    Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &params));                                   /* only built: no carry applied */
    CHECK(game.meeting == MEETING_NONE);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 3 * TICKS_PER_SECOND; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    CHECK(!game_meeting_talking(&game));
    carry_apply(&game, &(Carry){ .claire = true });                                  /* met before: she simply comes along */
    CHECK(game.meeting == MEETING_NONE && game.claire.present);
    for (int i = 0; i < 3 * TICKS_PER_SECOND; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    CHECK(!game_meeting_talking(&game));
    game_free(&game);
    /* Another stage has no one to meet. */
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    carry_apply(&game, &(Carry){ 0 });
    CHECK(game.meeting == MEETING_NONE && !game.claire.present);
    game_free(&game);
}

static void test_the_talk_waits_until_he_has_landed_and_not_in_the_air(void)
{
    Game *game = workshop_game(&(Carry){ 0 });
    Input input = { 0, 0, 0 };
    game->level_ticks = 10 * TICKS_PER_SECOND;
    game->player.on_ground = false;
    game->player.body.pos.y -= 80.0f;
    input_update(&input, 0u);
    game_update(game, &input);
    CHECK(!game_meeting_talking(game));                                              /* in the air: it waits */
    for (int i = 0; i < 120 && !game_meeting_talking(game); i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    CHECK(game_meeting_talking(game));
    game_free(game);
}

static int heard(Sfx *sfx, const Game *game, SoundId sound)
{
    sfx->count = 0;
    sfx_update(sfx, game);
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_the_letters_blip_softly_higher_for_her_and_the_next_message_has_its_pip(void)
{
    Game *game = workshop_game(&(Carry){ 0 });
    Sfx sfx;
    sfx_init(&sfx, 1);
    CHECK(heard(&sfx, game, SOUND_DIALOG_BLIP) == 0);
    int count = 0;
    const DialogLine *script = game_meeting_script(&count);
    CHECK(dialog_open(&game->dialog, script, count, 30));
    game->dialog.lock = 0.0f;
    Input input = { 0, 0, 0 };
    float bernie_pitch = 0.0f;
    for (int i = 0; i < 20 && bernie_pitch == 0.0f; i++) {
        tick(&game->dialog, &input, 0u);
        sfx.count = 0;
        sfx_update(&sfx, game);
        for (int k = 0; k < sfx.count; k++) {
            if (sfx.events[k].sound == SOUND_DIALOG_BLIP) {
                bernie_pitch = sfx.events[k].pitch;
            }
        }
    }
    CHECK(bernie_pitch > 0.8f && bernie_pitch < 1.2f);
    float blip_gain = 0.0f;
    sfx.count = 0;
    game->dialog.events = DIALOG_EVENT_LETTER;
    sfx_update(&sfx, game);
    for (int k = 0; k < sfx.count; k++) {
        blip_gain = sfx.events[k].sound == SOUND_DIALOG_BLIP ? sfx.events[k].gain : blip_gain;
    }
    CHECK(blip_gain > 0.0f && blip_gain <= DIALOG_BLIP_GAIN + 0.001f);               /* quiet */
    /* Her turn: higher. */
    game->dialog.page = 2;
    game->dialog.shown = 0.0f;
    float claire_pitch = 0.0f;
    for (int i = 0; i < 20 && claire_pitch == 0.0f; i++) {
        tick(&game->dialog, &input, 0u);
        sfx.count = 0;
        sfx_update(&sfx, game);
        for (int k = 0; k < sfx.count; k++) {
            if (sfx.events[k].sound == SOUND_DIALOG_BLIP) {
                claire_pitch = sfx.events[k].pitch;
            }
        }
    }
    CHECK(claire_pitch > bernie_pitch * 1.2f);
    /* The pip for the next message, and quiet in between. */
    game->dialog.events = DIALOG_EVENT_NEXT;
    CHECK(heard(&sfx, game, SOUND_DIALOG_NEXT) == 1 && heard(&sfx, game, SOUND_DIALOG_BLIP) == 0);
    game->dialog.events = 0u;
    CHECK(heard(&sfx, game, SOUND_DIALOG_NEXT) == 0);
    game_free(game);
}

static void test_a_break_at_a_double_space_leaves_no_trailing_space_on_the_line(void)
{
    static const DialogLine k_spaced[] = { { 0, "A", "hello   brave new world of snow" } };
    Dialog dialog;
    CHECK(dialog_open(&dialog, k_spaced, 1, 12));
    for (int i = 0; i < dialog.line_count; i++) {
        const size_t length = strlen(dialog.lines[i]);
        CHECK(length > 0 && dialog.lines[i][length - 1] != ' ' && dialog.lines[i][0] != ' ');
    }
    CHECK(dialog.line_count >= 3);
}

void test_dialog(void)
{
    test_the_box_is_as_wide_as_the_screen_allows();
    test_a_break_at_a_double_space_leaves_no_trailing_space_on_the_line();
    test_a_message_is_named_and_wrapped_at_spaces_and_a_long_word_is_broken();
    test_the_letters_come_up_one_by_one_quicker_than_typing_with_an_event_for_each_blip();
    test_a_button_shows_the_rest_then_the_next_message_then_the_talk_ends();
    test_every_button_that_is_not_a_movement_one_moves_it_on_and_no_movement_one_does();
    test_a_long_message_scrolls_with_the_directionals_and_only_once_it_is_all_there();
    test_the_script_is_two_kids_one_message_at_a_time_in_the_fonts_letters();
    test_the_world_stands_still_while_they_talk_and_goes_on_after();
    test_a_level_nobody_armed_and_a_sister_he_has_met_never_talk();
    test_the_talk_waits_until_he_has_landed_and_not_in_the_air();
    test_the_letters_blip_softly_higher_for_her_and_the_next_message_has_its_pip();
}
