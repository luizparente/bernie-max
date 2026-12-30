#include "ui/menu.h"

#include <math.h>

#include "core/config.h"
#include "sound/sfx.h"
#include "world/tree.h"

/* ---- Layout ------------------------------------------------------------------ */

enum {
    GROUND_ROW = SCREEN_H / TILE_SIZE - 1,      /* the one row of ground, at the bottom */
    STAIRCASE_COLS = (MENU_ITEM_COUNT - 1) * MENU_STEP_COLS + MENU_SLAB_COLS,
    LAUNCH_GAP = 18,        /* how far left of a slab's end he jumps from (px) */
    SNOWMAN_REACH = 28,     /* from the snowman's middle to past his mitten (px) */
    STAND_IN = 24           /* how far in from a slab's left end he waits (px) */
};

#define GROUND_Y ((float)(GROUND_ROW * TILE_SIZE))

static int slab_col(const Menu *menu, int item)
{
    return menu->first_col + MENU_STEP_COLS * (MENU_ITEM_COUNT - 1 - item);
}

static float slab_top(int item)
{
    return (float)((MENU_FIRST_SLAB_ROW + MENU_SLAB_ROW_STEP * item) * TILE_SIZE);
}

Rect menu_slab(const Menu *menu, int item)
{
    return (Rect){ (float)(slab_col(menu, item) * TILE_SIZE), slab_top(item),
                   (float)(MENU_SLAB_COLS * TILE_SIZE), (float)TILE_SIZE };
}

Vec2 menu_stand(const Menu *menu, int node)
{
    if (node >= MENU_ITEM_COUNT) {
        const float x = (float)((menu->first_col - 4) * TILE_SIZE + TILE_SIZE / 2);
        return (Vec2){ fmaxf(x, 14.0f), GROUND_Y };
    }
    const Rect slab = menu_slab(menu, node);
    return (Vec2){ slab.x + (float)STAND_IN, slab.y };
}

const char *menu_label(int item)
{
    static const char *const k_labels[MENU_ITEM_COUNT] = {
        "START GAME", "OPTIONS", "HOW TO PLAY", "QUIT"
    };
    return item >= 0 && item < MENU_ITEM_COUNT ? k_labels[item] : "";
}

void menu_help_line(int line, const char **keys, const char **action)
{
    static const char *const k_help[MENU_HELP_LINES][2] = {
        { "ARROWS / A D", "MOVE" },
        { "DOWN / S", "DUCK" },
        { "Z SPACE UP W", "JUMP" },
        { "X J CTRL ALT", "PUNCH" },
        { "HOLD SHIFT", "THROW SNOW" },
        { "DOWN AT AN ITEM", "TAKE IT" },
        { "BREAK PRESENTS", "FOR COINS" },
        { "ESC", "QUIT" }
    };
    const int i = line < 0 ? 0 : (line >= MENU_HELP_LINES ? MENU_HELP_LINES - 1 : line);
    *keys = k_help[i][0];
    *action = k_help[i][1];
}

int menu_sounds(const Menu *menu, SoundEvent *out, int capacity)
{
    return menu_event_sounds(menu->events, out, capacity);
}

int menu_event_sounds(unsigned events, SoundEvent *out, int capacity)
{
    int count = 0;
    if ((events & MENU_EVENT_MOVE) != 0u && count < capacity) {
        out[count++] = (SoundEvent){ SOUND_COUNTDOWN, 0.55f, 0.0f, 1.0f };
    }
    if ((events & MENU_EVENT_CHOOSE) != 0u && count < capacity) {
        out[count++] = (SoundEvent){ SOUND_PICKUP, 0.8f, 0.0f, 1.0f };
    }
    if ((events & MENU_EVENT_BACK) != 0u && count < capacity) {
        out[count++] = (SoundEvent){ SOUND_COUNTDOWN, 0.5f, 0.0f, 0.75f };
    }
    if ((events & MENU_EVENT_REFUSE) != 0u && count < capacity) {
        out[count++] = (SoundEvent){ SOUND_COUNTDOWN, 0.6f, 0.0f, 0.5f };       /* the map's "not yet" */
    }
    return count;
}

float menu_fade(const Menu *menu)
{
    const int start = MENU_LEAVE_TICKS - MENU_FADE_TICKS;
    if (menu->leaving_ticks <= start) {
        return 0.0f;
    }
    const float u = (float)(menu->leaving_ticks - start) / (float)MENU_FADE_TICKS;
    return u > 1.0f ? 1.0f : u;
}

/* ---- The world ----------------------------------------------------------------- */

static bool fits(const Menu *menu, int first_col, int last_col)
{
    return first_col >= 1 && last_col <= menu->world.map.cols - 2;
}

/* Scenery round the staircase, only where there is room for it. */
static void dress_the_world(Menu *menu)
{
    Game *world = &menu->world;
    const int s = menu->first_col;
    const float ground = GROUND_Y;

    /* Presents piled on the ground to the left, a cane and a tree beside them. */
    if (fits(menu, s - 8, s - 6)) {
        tilemap_set(&world->map, s - 8, GROUND_ROW - 1, TILE_PRESENT);
        tilemap_set(&world->map, s - 7, GROUND_ROW - 1, TILE_PRESENT);
        tilemap_set(&world->map, s - 6, GROUND_ROW - 1, TILE_PRESENT);
        tilemap_set(&world->map, s - 7, GROUND_ROW - 2, TILE_PRESENT);
        (void)trees_add(&world->trees,
                        (Vec2){ ((float)(s - 7) + 0.5f) * (float)TILE_SIZE, ground },
                        TREE_SIZES - 1, 1, false, false);
    }
    if (fits(menu, s - 5, s - 5)) {
        (void)canes_add(&world->canes,
                        (Vec2){ ((float)(s - 5) + 0.5f) * (float)TILE_SIZE, ground },
                        false);
    }
    /* On the right: a tree. */
    const int tree_col = s + STAIRCASE_COLS + 4;
    if (fits(menu, tree_col - 1, tree_col + 1)) {
        (void)trees_add(&world->trees,
                        (Vec2){ ((float)tree_col + 0.5f) * (float)TILE_SIZE, ground },
                        TREE_SIZES - 2, 0, true, false);
    }
    /* A friendly snowman at the far end of the top slab, looking back at him (further in on a narrow screen, to keep his arm on it). */
    const Rect top = menu_slab(menu, MENU_ITEM_START);
    const float edge = menu->camera_x + (float)menu->view_w - (float)SNOWMAN_REACH;
    (void)snowmen_add(&world->snowmen,
                      (Vec2){ fminf(top.x + top.w - 20.0f, edge), top.y }, true, 0, 0, 0, 0, 0);
}

static void build_the_map(Menu *menu, TileMap *map)
{
    for (int row = GROUND_ROW; row < map->rows; row++) {
        for (int col = 0; col < map->cols; col++) {
            tilemap_set(map, col, row, TILE_GROUND);
        }
    }
    for (int item = 0; item < MENU_ITEM_COUNT; item++) {
        for (int i = 0; i < MENU_SLAB_COLS; i++) {
            tilemap_set(map, slab_col(menu, item) + i,
                        MENU_FIRST_SLAB_ROW + MENU_SLAB_ROW_STEP * item, TILE_BRICK);
        }
    }
}

bool menu_init(Menu *menu, int view_w, uint32_t seed)
{
    (void)seed;
    *menu = (Menu){ .view_w = view_w, .selected = MENU_ITEM_START, .hop_to = -1,
                    .node = MENU_NODE_GROUND };

    const int cols = (view_w + TILE_SIZE - 1) / TILE_SIZE;
    menu->camera_x = floorf((float)(cols * TILE_SIZE - view_w) / 2.0f);
    const float middle = menu->camera_x + (float)view_w / 2.0f;
    menu->first_col = (int)lroundf(middle / (float)TILE_SIZE) -
                      STAIRCASE_COLS / 2;
    if (menu->first_col < 1) {
        menu->first_col = 1;
    }

    TileMap map;
    if (!tilemap_init(&map, cols, SCREEN_H / TILE_SIZE)) {
        return false;
    }
    build_the_map(menu, &map);
    /* He drops in from above the screen onto the lowest slab, and climbs from there. */
    const Vec2 first_stand = menu_stand(menu, MENU_ITEM_COUNT - 1);
    game_init_blank(&menu->world, view_w, &map, (Vec2){ first_stand.x, -30.0f });
    menu->world.camera.x = menu->camera_x;
    dress_the_world(menu);
    return true;
}

void menu_free(Menu *menu)
{
    game_free(&menu->world);
}

/* ---- The autopilot ---------------------------------------------------------------- */

static float centre_x(const Player *player)
{
    return player->body.pos.x + player->body.size.x / 2.0f;
}

static float feet_y(const Player *player)
{
    return player->body.pos.y + player->body.size.y;
}

/* The slab (or the ground) he stands on, from where his feet are; -1 if neither.
 * Any of his body over a slab's end counts: he may be standing right on the edge. */
static int node_under(const Menu *menu, const Player *player)
{
    const float feet = feet_y(player);
    const float left = player->body.pos.x;
    const float right = left + player->body.size.x;
    for (int item = 0; item < MENU_ITEM_COUNT; item++) {
        const Rect slab = menu_slab(menu, item);
        if (fabsf(feet - slab.y) < 1.0f && right > slab.x && left < slab.x + slab.w) {
            return item;
        }
    }
    return fabsf(feet - GROUND_Y) < 1.0f ? MENU_NODE_GROUND : -1;
}

/* The buttons Bernie's hands press this tick. */
static uint32_t autopilot(Menu *menu)
{
    const Player *player = &menu->world.player;
    const float x = centre_x(player);
    uint32_t held = 0;

    if (!player->on_ground) {
        if (menu->hop_to < 0) {
            return 0;
        }
        const Rect next = menu_slab(menu, menu->hop_to);
        if (menu->hop_to < menu->node) {
            /* Up: straight up until clear of the slab's top, then over onto it. */
            if (feet_y(player) > next.y - 5.0f) {
                held |= BUTTON_JUMP;
            } else if (x < next.x + (float)STAND_IN) {
                held |= BUTTON_RIGHT;
            }
        } else {
            held |= BUTTON_LEFT;                /* down: off the end */
        }
        return held;
    }

    menu->hop_to = -1;
    const int node = node_under(menu, player);
    if (node < 0) {
        return 0;
    }
    menu->node = node;
    const int target = menu->selected;
    if (node == target) {
        const float dx = menu_stand(menu, node).x - x;
        if (dx > 1.5f) {
            held |= BUTTON_RIGHT;
        } else if (dx < -1.5f) {
            held |= BUTTON_LEFT;
        } else if (menu->cheer && (menu->bot.held & BUTTON_JUMP) == 0u) {
            held |= BUTTON_JUMP;                /* a jump for joy */
        }
        return held;
    }
    if (target < node) {
        /* Up to the next slab: walk to the place to jump from, then jump. */
        const int next = node - 1;
        const float launch = menu_slab(menu, next).x - (float)LAUNCH_GAP;
        const float dx = launch - x;
        if (fabsf(dx) > 3.0f) {
            held |= dx > 0.0f ? BUTTON_RIGHT : BUTTON_LEFT;
        } else {
            held |= BUTTON_JUMP;
            menu->hop_to = next;
        }
    } else {
        held |= BUTTON_LEFT;                    /* down: walk off the left end */
        menu->hop_to = node + 1;
    }
    return held;
}

/* ---- The menu's own input ---------------------------------------------------------- */

bool menu_input_chooses(const Input *input)
{
    /* Up and W also jump; they move the choice, they do not make it. */
    return input_was_pressed(input, BUTTON_CONFIRM) ||
           input_was_pressed(input, BUTTON_PUNCH) ||
           (input_was_pressed(input, BUTTON_JUMP) &&
            !input_was_pressed(input, BUTTON_UP));
}

static void choose(Menu *menu)
{
    menu->events |= MENU_EVENT_CHOOSE;
    switch ((MenuItem)menu->selected) {
    case MENU_ITEM_START:
        menu->leaving = MENU_OUTCOME_START;
        menu->leaving_ticks = 1;
        menu->cheer = true;
        break;
    case MENU_ITEM_HOW_TO_PLAY:
        menu->screen = MENU_SCREEN_HOW_TO_PLAY;
        menu->page_ticks = 0;
        break;
    case MENU_ITEM_OPTIONS:
        menu->screen = MENU_SCREEN_OPTIONS;
        options_open(&menu->options);
        break;
    case MENU_ITEM_QUIT:
    default:
        menu->leaving = MENU_OUTCOME_QUIT;
        menu->leaving_ticks = 1;
        break;
    }
}

static void read_input(Menu *menu, const Input *input, bool escape)
{
    if (menu->screen == MENU_SCREEN_HOW_TO_PLAY) {
        if (escape || menu_input_chooses(input)) {
            menu->screen = MENU_SCREEN_MAIN;
            menu->events |= MENU_EVENT_BACK;
        }
        return;
    }
    if (menu->screen == MENU_SCREEN_OPTIONS) {
        options_update(&menu->options, input, escape);
        menu->events |= menu->options.events;
        if (menu->options.screen == OPTIONS_CLOSED) {
            menu->screen = MENU_SCREEN_MAIN;
        }
        return;
    }
    if (escape) {
        menu->leaving = MENU_OUTCOME_QUIT;
        menu->leaving_ticks = 1;
        return;
    }
    if (input_was_pressed(input, BUTTON_UP)) {
        menu->selected = (menu->selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
        menu->events |= MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_DOWN)) {
        menu->selected = (menu->selected + 1) % MENU_ITEM_COUNT;
        menu->events |= MENU_EVENT_MOVE;
    } else if (menu_input_chooses(input)) {
        choose(menu);
    }
}

void menu_update(Menu *menu, const Input *input, bool escape)
{
    menu->events = 0;
    menu->ticks++;
    if (menu->screen == MENU_SCREEN_HOW_TO_PLAY) {
        menu->page_ticks++;
    }
    if (menu->leaving_ticks == 0) {
        read_input(menu, input, escape);
    } else {
        menu->leaving_ticks++;
        if (menu->leaving_ticks >= MENU_LEAVE_TICKS) {
            menu->outcome = menu->leaving;
        }
    }

    input_update(&menu->bot, autopilot(menu));
    game_update(&menu->world, &menu->bot);
    menu->world.camera.x = menu->camera_x;
}
