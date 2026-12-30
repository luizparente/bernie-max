#include <math.h>
#include <string.h>

#include "core/config.h"
#include "ui/font.h"
#include "core/input.h"
#include "ui/menu.h"
#include "sound/sfx.h"
#include "test.h"

static const int k_widths[] = { 256, 320, 480, 1024 };

typedef struct Rig {
    Menu menu;
    Input input;
} Rig;

static void rig_init(Rig *rig, int view_w)
{
    memset(rig, 0, sizeof *rig);
    CHECK(menu_init(&rig->menu, view_w, 7u));
}

/* One tick with `held` pressed (and Esc, if `escape`). */
static void tick(Rig *rig, uint32_t held, bool escape)
{
    input_update(&rig->input, held);
    menu_update(&rig->menu, &rig->input, escape);
}

static void wait(Rig *rig, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        tick(rig, 0, false);
    }
}

/* A key press: down for a tick, up for a tick. */
static void tap(Rig *rig, uint32_t button)
{
    tick(rig, button, false);
    tick(rig, 0, false);
}

static bool standing_at(const Rig *rig, int node)
{
    const Player *player = &rig->menu.world.player;
    const Vec2 spot = menu_stand(&rig->menu, node);
    return player->on_ground &&
           fabsf(player->body.pos.y + player->body.size.y - spot.y) < 0.5f &&
           fabsf(player->body.pos.x + player->body.size.x / 2.0f - spot.x) < 2.0f;
}

static void test_it_builds_at_every_screen_width(void)
{
    for (size_t i = 0; i < sizeof k_widths / sizeof k_widths[0]; i++) {
        Rig rig;
        rig_init(&rig, k_widths[i]);
        const Menu *menu = &rig.menu;
        CHECK(menu->world.map.cols * TILE_SIZE >= k_widths[i]);
        CHECK(menu->selected == MENU_ITEM_START);
        CHECK(menu->screen == MENU_SCREEN_MAIN);
        CHECK(menu->outcome == MENU_OUTCOME_NONE);
        for (int item = 0; item < MENU_ITEM_COUNT; item++) {
            const Rect slab = menu_slab(menu, item);
            CHECK(slab.x >= 0.0f);
            CHECK(slab.x + slab.w <= (float)(menu->world.map.cols * TILE_SIZE));
            CHECK(tilemap_get(&menu->world.map, (int)(slab.x / (float)TILE_SIZE) + 1,
                              (int)(slab.y / (float)TILE_SIZE)) == TILE_BRICK);
        }
        /* The steps climb to the right and up, the first highest. */
        for (int item = 1; item < MENU_ITEM_COUNT; item++) {
            CHECK(menu_slab(menu, item - 1).x > menu_slab(menu, item).x);
            CHECK(menu_slab(menu, item - 1).y < menu_slab(menu, item).y);
        }
        /* The snowman on the top one is on the screen, mittens and all. */
        CHECK(menu->world.snowmen.items[0].base.x + 26.0f <= menu->camera_x + (float)k_widths[i]);
        /* The staircase is in the middle of the screen. */
        const float left = menu_slab(menu, MENU_ITEM_COUNT - 1).x - menu->camera_x;
        const float right = menu_slab(menu, 0).x + menu_slab(menu, 0).w - menu->camera_x;
        CHECK_NEAR((left + right) / 2.0f, (float)k_widths[i] / 2.0f, (float)TILE_SIZE);
        menu_free(&rig.menu);
    }
}

static void test_every_word_can_be_written(void)
{
    for (int item = 0; item < MENU_ITEM_COUNT; item++) {
        CHECK(font_can_write(menu_label(item)));
        CHECK(font_text_columns(menu_label(item)) + 16 <= MENU_SLAB_COLS * TILE_SIZE);
    }
    for (int line = 0; line < MENU_HELP_LINES; line++) {
        const char *keys;
        const char *action;
        menu_help_line(line, &keys, &action);
        CHECK(font_can_write(keys) && font_can_write(action));
        CHECK(font_text_columns(keys) + font_text_columns(action) + 6 + 16 <= MIN_SCREEN_W);
    }
}

/* He drops in on the lowest slab and, with nothing pressed, climbs to the first entry. */
static void test_bernie_climbs_to_the_first_entry_by_himself(void)
{
    for (size_t i = 0; i < sizeof k_widths / sizeof k_widths[0]; i++) {
        Rig rig;
        rig_init(&rig, k_widths[i]);
        wait(&rig, 1);
        CHECK(!rig.menu.world.player.on_ground);          /* he drops in from above... */
        CHECK(rig.menu.world.player.body.pos.y < 0.0f);
        for (int t = 0; t < 2 * TICKS_PER_SECOND && !rig.menu.world.player.on_ground; t++) {
            wait(&rig, 1);
        }
        CHECK(standing_at(&rig, MENU_ITEM_COUNT - 1));    /* ...onto the lowest slab */
        wait(&rig, 7 * TICKS_PER_SECOND);
        CHECK(standing_at(&rig, MENU_ITEM_START));
        menu_free(&rig.menu);
    }
}

/* From every entry to every other, up or down, he gets there and stops. */
static void test_he_hops_to_wherever_the_choice_goes(void)
{
    for (int from = 0; from < MENU_ITEM_COUNT; from++) {
        for (int to = 0; to < MENU_ITEM_COUNT; to++) {
            Rig rig;
            rig_init(&rig, 480);
            while (rig.menu.selected != from) {
                tap(&rig, BUTTON_DOWN);
            }
            wait(&rig, 8 * TICKS_PER_SECOND);
            CHECK(standing_at(&rig, from));
            while (rig.menu.selected != to) {
                tap(&rig, BUTTON_DOWN);
            }
            wait(&rig, 6 * TICKS_PER_SECOND);
            CHECK(standing_at(&rig, to));
            /* ...and stays: a long wait changes nothing. */
            wait(&rig, 4 * TICKS_PER_SECOND);
            CHECK(standing_at(&rig, to));
            menu_free(&rig.menu);
        }
    }
}

/* Mashing the keys never leaves him stuck or fallen out of the world. */
static void test_he_always_ends_up_on_the_chosen_entry(int view_w)
{
    Rig rig;
    rig_init(&rig, view_w);
    uint32_t seed = 12345u;
    for (int round = 0; round < 40; round++) {
        seed = seed * 1664525u + 1013904223u;
        const int taps = (int)(seed >> 28) % 4;
        for (int i = 0; i < taps; i++) {
            tap(&rig, ((seed >> (8 + i)) & 1u) != 0u ? BUTTON_UP : BUTTON_DOWN);
            wait(&rig, (int)((seed >> (12 + 3 * i)) & 31u));
        }
        CHECK(rig.menu.world.player.body.pos.y < (float)SCREEN_H);
    }
    wait(&rig, 10 * TICKS_PER_SECOND);
    CHECK(standing_at(&rig, rig.menu.selected));
    menu_free(&rig.menu);
}

static void test_up_and_down_move_the_choice_and_wrap(void)
{
    Rig rig;
    rig_init(&rig, 480);
    tap(&rig, BUTTON_DOWN);
    CHECK(rig.menu.selected == MENU_ITEM_OPTIONS);
    tap(&rig, BUTTON_DOWN);
    CHECK(rig.menu.selected == MENU_ITEM_HOW_TO_PLAY);
    tap(&rig, BUTTON_DOWN);
    CHECK(rig.menu.selected == MENU_ITEM_QUIT);
    tap(&rig, BUTTON_DOWN);
    CHECK(rig.menu.selected == MENU_ITEM_START);        /* wraps */
    tap(&rig, BUTTON_UP | BUTTON_JUMP);                 /* Up also jumps: it only moves */
    CHECK(rig.menu.selected == MENU_ITEM_QUIT);
    CHECK(rig.menu.leaving_ticks == 0);
    CHECK(rig.menu.screen == MENU_SCREEN_MAIN);

    /* Each move is heard once. */
    unsigned heard = 0;
    for (int i = 0; i < 6; i++) {
        tick(&rig, i == 1 ? BUTTON_DOWN : 0u, false);
        heard += (rig.menu.events & MENU_EVENT_MOVE) != 0u ? 1u : 0u;
    }
    CHECK(heard == 1u);
    menu_free(&rig.menu);
}

static void test_choosing_start_cheers_fades_and_starts(void)
{
    const uint32_t keys[] = { BUTTON_CONFIRM, BUTTON_PUNCH, BUTTON_JUMP };
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        Rig rig;
        rig_init(&rig, 480);
        wait(&rig, 7 * TICKS_PER_SECOND);
        CHECK(standing_at(&rig, MENU_ITEM_START));
        tick(&rig, keys[k], false);
        CHECK((rig.menu.events & MENU_EVENT_CHOOSE) != 0u);
        CHECK(rig.menu.leaving == MENU_OUTCOME_START);
        CHECK(rig.menu.outcome == MENU_OUTCOME_NONE);
        CHECK(menu_fade(&rig.menu) == 0.0f);

        bool jumped = false;
        float last_fade = 0.0f;
        for (int i = 0; i < MENU_LEAVE_TICKS + 5 && rig.menu.outcome == MENU_OUTCOME_NONE;
             i++) {
            tick(&rig, 0, false);
            jumped = jumped || !rig.menu.world.player.on_ground;
            CHECK(menu_fade(&rig.menu) >= last_fade);        /* only ever darker */
            last_fade = menu_fade(&rig.menu);
        }
        CHECK(jumped);                                       /* he cheered */
        CHECK(rig.menu.outcome == MENU_OUTCOME_START);
        CHECK(menu_fade(&rig.menu) == 1.0f);
        menu_free(&rig.menu);
    }
}

static void test_choosing_quit_and_escape_quit(void)
{
    Rig rig;
    rig_init(&rig, 480);
    tap(&rig, BUTTON_UP);                                    /* wraps to QUIT */
    CHECK(rig.menu.selected == MENU_ITEM_QUIT);
    tick(&rig, BUTTON_CONFIRM, false);
    for (int i = 0; i < MENU_LEAVE_TICKS; i++) {
        tick(&rig, 0, false);
    }
    CHECK(rig.menu.outcome == MENU_OUTCOME_QUIT);
    menu_free(&rig.menu);

    rig_init(&rig, 480);
    tick(&rig, 0, true);                                     /* Esc on the main page */
    for (int i = 0; i < MENU_LEAVE_TICKS; i++) {
        tick(&rig, 0, false);
    }
    CHECK(rig.menu.outcome == MENU_OUTCOME_QUIT);
    menu_free(&rig.menu);
}

/* Nothing more is chosen, or moved, once it is leaving. */
static void test_nothing_changes_once_it_is_leaving(void)
{
    Rig rig;
    rig_init(&rig, 480);
    tick(&rig, BUTTON_CONFIRM, false);
    tap(&rig, BUTTON_DOWN);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.menu.selected == MENU_ITEM_START);
    CHECK(rig.menu.leaving == MENU_OUTCOME_START);
    menu_free(&rig.menu);
}

static void test_the_controls_page_opens_and_closes(void)
{
    Rig rig;
    rig_init(&rig, 480);
    tap(&rig, BUTTON_DOWN);
    tap(&rig, BUTTON_DOWN);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.menu.screen == MENU_SCREEN_HOW_TO_PLAY);
    CHECK(rig.menu.leaving_ticks == 0);
    wait(&rig, 30);
    CHECK(rig.menu.page_ticks >= 30);
    /* Up and down do nothing on it; Enter (or Esc) closes it. */
    tap(&rig, BUTTON_DOWN);
    CHECK(rig.menu.screen == MENU_SCREEN_HOW_TO_PLAY);
    CHECK(rig.menu.selected == MENU_ITEM_HOW_TO_PLAY);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.menu.screen == MENU_SCREEN_MAIN);
    CHECK((rig.menu.events & MENU_EVENT_BACK) != 0u);

    tap(&rig, 0);
    tick(&rig, BUTTON_CONFIRM, false);                       /* open again... */
    CHECK(rig.menu.screen == MENU_SCREEN_HOW_TO_PLAY);
    tick(&rig, 0, false);
    tick(&rig, 0, true);                                     /* ...and Esc closes it */
    CHECK(rig.menu.screen == MENU_SCREEN_MAIN);
    CHECK(rig.menu.leaving_ticks == 0);                      /* and does not quit */
    menu_free(&rig.menu);
}

/* OPTIONS opens over the menu; Esc comes back a page at a time and never quits from inside it. */
static void test_the_options_open_and_come_back(void)
{
    Rig rig;
    rig_init(&rig, 480);
    rig.menu.options.outfit.worn[OUTFIT_SCARF] = 2;
    tap(&rig, BUTTON_DOWN);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.menu.screen == MENU_SCREEN_OPTIONS && rig.menu.options.screen == OPTIONS_LIST);
    CHECK((rig.menu.events & MENU_EVENT_CHOOSE) != 0u);
    tick(&rig, 0, false);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(rig.menu.options.screen == OPTIONS_WARDROBE);
    tick(&rig, 0, false);
    tap(&rig, BUTTON_RIGHT);
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK((rig.menu.events & MENU_EVENT_CHOOSE) != 0u);         /* heard like any other choice */
    CHECK(rig.menu.options.outfit.worn[OUTFIT_HAT] == 1 && rig.menu.options.outfit.worn[OUTFIT_SCARF] == 2);
    CHECK(rig.menu.selected == MENU_ITEM_OPTIONS);              /* the menu under it has not moved */
    tick(&rig, 0, true);
    CHECK(rig.menu.screen == MENU_SCREEN_OPTIONS && rig.menu.options.screen == OPTIONS_LIST);
    tick(&rig, 0, true);
    CHECK(rig.menu.screen == MENU_SCREEN_MAIN && rig.menu.leaving_ticks == 0);
    tick(&rig, 0, true);
    CHECK(rig.menu.leaving == MENU_OUTCOME_QUIT);               /* and from the menu itself Esc quits, as ever */
    menu_free(&rig.menu);
}

static void test_the_menu_makes_its_own_sounds(void)
{
    Rig rig;
    rig_init(&rig, 480);
    tap(&rig, BUTTON_DOWN);                                         /* (to the entry above HOW TO PLAY) */
    SoundEvent sounds[SFX_MAX_EVENTS];
    tick(&rig, 0, false);
    CHECK(menu_sounds(&rig.menu, sounds, SFX_MAX_EVENTS) == 0);     /* quiet at rest */
    tick(&rig, BUTTON_DOWN, false);
    CHECK(menu_sounds(&rig.menu, sounds, SFX_MAX_EVENTS) == 1);
    CHECK(sounds[0].sound == SOUND_COUNTDOWN);                      /* a bleep to move */
    tick(&rig, 0, false);
    CHECK(menu_sounds(&rig.menu, sounds, SFX_MAX_EVENTS) == 0);     /* once */
    tick(&rig, BUTTON_CONFIRM, false);
    CHECK(menu_sounds(&rig.menu, sounds, SFX_MAX_EVENTS) == 1);
    CHECK(sounds[0].sound == SOUND_PICKUP);                         /* the chime to choose */
    CHECK(menu_sounds(&rig.menu, sounds, 0) == 0);                  /* never past `capacity` */
    tick(&rig, 0, false);
    tick(&rig, BUTTON_CONFIRM, false);                              /* close the page */
    CHECK(menu_sounds(&rig.menu, sounds, SFX_MAX_EVENTS) == 1);
    CHECK(sounds[0].sound == SOUND_COUNTDOWN && sounds[0].pitch < 1.0f);
    CHECK(menu_event_sounds(MENU_EVENT_REFUSE, sounds, SFX_MAX_EVENTS) == 1 && sounds[0].sound == SOUND_COUNTDOWN && sounds[0].pitch == 0.5f);      /* low: an item he has not found */
    CHECK(menu_event_sounds(MENU_EVENT_REFUSE, sounds, 0) == 0);
    menu_free(&rig.menu);
}

/* The menu's Bernie is the game's own: he jumps, and the world is the game's. */
static void test_the_world_is_a_real_game(void)
{
    Rig rig;
    rig_init(&rig, 480);
    const Game *world = &rig.menu.world;
    CHECK(snowmen_count(&world->snowmen) == 1);
    CHECK(!snowman_is_awake(&world->snowmen.items[0]));
    wait(&rig, 20 * TICKS_PER_SECOND);
    CHECK(!snowman_is_awake(&world->snowmen.items[0]));      /* friendly for good */
    CHECK(world->deaths == 0);
    CHECK(world->money == 0);
    menu_free(&rig.menu);
}

static void test_the_autopilot_waits_when_he_is_between_places(void)
{
    Rig rig;
    rig_init(&rig, 480);
    wait(&rig, 240);                                    /* he has dropped in and settled */
    Player *player = &rig.menu.world.player;

    const Vec2 ground = menu_stand(&rig.menu, MENU_NODE_GROUND);
    CHECK(ground.x >= 14.0f && ground.y > menu_stand(&rig.menu, 0).y);

    /* On the ground below the slabs, he is "on the ground" as a place to be... */
    player->body.pos = (Vec2){ 2.0f, ground.y - player->body.size.y };
    player->on_ground = true;
    tick(&rig, 0, false);
    CHECK(rig.menu.node == MENU_NODE_GROUND);

    /* ...but standing at some height that is neither a slab nor the ground, he does nothing. */
    const int before = rig.menu.node;
    player->body.pos.y = ground.y - player->body.size.y - 7.0f;
    player->on_ground = true;
    tick(&rig, 0, false);
    CHECK(rig.menu.node == before);
    CHECK(rig.menu.bot.held == 0u);
    menu_free(&rig.menu);
}

static void test_on_the_narrowest_screen_the_slabs_keep_off_the_edge(void)
{
    Rig rig;
    rig_init(&rig, 64);                                 /* narrower than any real screen */
    CHECK(rig.menu.first_col >= 1);
    CHECK(menu_stand(&rig.menu, MENU_NODE_GROUND).x >= 14.0f);
    menu_free(&rig.menu);
}

void test_menu(void)
{
    test_it_builds_at_every_screen_width();
    test_every_word_can_be_written();
    test_bernie_climbs_to_the_first_entry_by_himself();
    test_he_hops_to_wherever_the_choice_goes();
    for (size_t i = 0; i < sizeof k_widths / sizeof k_widths[0]; i++) {
        test_he_always_ends_up_on_the_chosen_entry(k_widths[i]);
    }
    test_up_and_down_move_the_choice_and_wrap();
    test_choosing_start_cheers_fades_and_starts();
    test_choosing_quit_and_escape_quit();
    test_nothing_changes_once_it_is_leaving();
    test_the_controls_page_opens_and_closes();
    test_the_options_open_and_come_back();
    test_the_menu_makes_its_own_sounds();
    test_the_world_is_a_real_game();
    test_the_autopilot_waits_when_he_is_between_places();
    test_on_the_narrowest_screen_the_slabs_keep_off_the_edge();
}
