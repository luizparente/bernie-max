/*
 * main.c - Entry point and fixed-timestep game loop.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform/audio.h"
#include "player/player_attack.h"
#include "platform/basepath.h"
#include "core/config.h"
#include "presentation/fx.h"
#include "world/carry.h"
#include "world/game_items.h"
#include "world/finale_parts.h"
#include "world/game.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "ui/menu.h"
#include "ui/pause.h"
#include "ui/worldmap.h"
#include "world/game_stage_clear.h"
#include "world/house.h"
#include "world/housewalk.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/unlocks.h"
#include "render/draw_icon.h"
#include "render/draw_transition.h"
#include "world/savefile.h"
#include "world/worlds.h"
#include "platform/platform.h"
#include "render/render.h"
#include "render/render_menu.h"
#include "render/render_worldmap.h"
#include "core/rng.h"
#include "sound/sfx.h"
#include "render/sprites.h"

/* A long stall (window drag, breakpoint) must not trigger a catch-up storm. */
#define MAX_FRAME_SECONDS 0.25

/* Difficulty of the generated levels, from 0 (gentle) to 1 (demanding). */
#define DEFAULT_DIFFICULTY 0.5f

/* The game fades in from black over this long, as the menu fades out. */
#define GAME_FADE_IN_SECONDS 0.4

typedef enum MapSwitch {
    MAP_SWITCH_CONFIG,      /* what the config file says */
    MAP_SWITCH_ON,
    MAP_SWITCH_OFF
} MapSwitch;

typedef struct Options {
    bool show_help;
    bool skip_menu;
    bool in_house;          /* `--stage house`: the whole house, from the playroom, as a new game starts (world/housewalk.h) */
    const Stage *stage;     /* `--stage KEY`: just that stage, a new level of it */
    const char *part;       /* ...or one part of the ending, in its stage (world/finale_parts.h) */
    MapSwitch world_map;
    bool have_seed;
    uint32_t seed;
    float difficulty;
} Options;

static void print_usage(const char *program)
{
    printf("%s\n\n"
           "usage: %s [--map | --no-map] [--seed N] [--difficulty D] [--no-menu]\n"
           "          [--stage house|STAGE] [--help]\n\n"
           "START GAME opens the map of the world, to choose a stage (a new random level\n"
           "each time; the stages you clear are saved). The first stage, the frozen\n"
           "forest, begins in the house until it is cleared once: out of the kitchen's\n"
           "sliding door is the forest. Without the map every level is generated at random, one\n"
           "after another.\n"
           "The game opens on its start menu (arrows, Enter, Esc).\n"
           "  --map / --no-map use the map / do not (the \"world_map\" setting of\n"
           "                   %s next to the game says which, default on)\n"
           "  --no-menu        skip the menu and play at once\n"
           "  --stage KEY      play only that stage, at once (to test it): `house` is the whole\n"
           "                   house, stitched together, from the playroom; the others are the\n"
           "                   stages' keys (frozen-forest) that are built, or a part\n"
           "                   of the ending: dark-hole, secret-chamber, witch-fight,\n"
           "                   witch-showdown, sleigh-ride, the-end\n"
           "  --seed N         play the random level built from seed N, with no\n"
           "                   map (each level's seed is printed as it starts)\n"
           "  --difficulty D   from 0 (gentle) to 1 (demanding), default %.1f;\n"
           "                   for the random levels (the stages have their own)\n"
           "The game always runs fullscreen.\n\n"
           "controls:\n"
           "  Left/Right or A/D    move\n"
           "  Down or S            duck\n"
           "  Z, Space, Up or W    jump (hold for a higher jump)\n"
           "  X, J, Ctrl or Alt    punch (breaks presents)\n"
           "  hold Shift           scoop up snow and throw it, over and over\n"
           "                       (only standing on snowy ground)\n"
           "                       (he cannot walk or jump meanwhile; keep it down\n"
           "                       until the ball leaves his hand, or the throw\n"
           "                       is aborted)\n"
           "  Down in front of the golden boomerang (once per level, in the first\n"
           "                       half) picks it up; Shift then throws it: it flies\n"
           "                       out, curves back and returns to his hand wherever\n"
           "                       he is, knocking down penguins and breaking presents\n"
           "  Down in front of any item stuck in the ground (a candy cane, the\n"
           "                       boomerang) takes it. The items he finds are his for\n"
           "                       good: OPTIONS, ITEMS puts any of them back in his\n"
           "                       hand. A held cane or the boomerang may be thrown\n"
           "                       in mid-air too\n"
           "  F1                   show hitboxes\n"
           "  Esc                  pause (Continue / Map / Main menu)\n",
           GAME_TITLE, program, SAVEFILE_NAME, (double)DEFAULT_DIFFICULTY);
}

static bool parse_seed(const char *text, uint32_t *seed)
{
    char *end;
    errno = 0;
    const unsigned long long value = strtoull(text, &end, 0);
    if (end == text || *end != '\0' || errno != 0 || value > UINT32_MAX) {
        return false;
    }
    *seed = (uint32_t)value;
    return true;
}

static bool parse_difficulty(const char *text, float *difficulty)
{
    char *end;
    errno = 0;
    const float value = strtof(text, &end);
    if (end == text || *end != '\0' || errno != 0 || !(value >= 0.0f) ||
        value > 1.0f) {
        return false;
    }
    *difficulty = value;
    return true;
}

/* Returns false (after printing why) if the command line is invalid. */
static bool parse_args(int argc, char **argv, Options *options)
{
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const bool has_value = i + 1 < argc;

        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            options->show_help = true;
        } else if (strcmp(arg, "--no-menu") == 0) {
            options->skip_menu = true;
        } else if (strcmp(arg, "--stage") == 0 && has_value) {
            const char *key = argv[++i];
            const StageList stages = stage_list();
            options->in_house = strcmp(key, HOUSE_STAGE_KEY) == 0;
            const char *stage_key = finale_part_stage_key(key);
            options->part = stage_key != NULL ? key : NULL;
            options->stage = stage_at(&stages, stage_find(&stages, stage_key != NULL ? stage_key : key));
            if (!options->in_house && (options->stage == NULL || options->stage->coming_soon)) {
                fprintf(stderr, "no such stage (or not built yet): %s\n", key);
                return false;
            }
        } else if (strcmp(arg, "--map") == 0) {
            options->world_map = MAP_SWITCH_ON;
        } else if (strcmp(arg, "--no-map") == 0) {
            options->world_map = MAP_SWITCH_OFF;
        } else if (strcmp(arg, "--seed") == 0 && has_value) {
            if (!parse_seed(argv[++i], &options->seed)) {
                fprintf(stderr, "invalid seed: %s\n", argv[i]);
                return false;
            }
            options->have_seed = true;
        } else if (strcmp(arg, "--difficulty") == 0 && has_value) {
            if (!parse_difficulty(argv[++i], &options->difficulty)) {
                fprintf(stderr, "difficulty must be from 0 to 1: %s\n",
                        argv[i]);
                return false;
            }
        } else {
            fprintf(stderr, "unknown or incomplete argument: %s\n", arg);
            return false;
        }
    }
    return true;
}

/* A seed that differs from run to run: the clock, mixed with the CPU timer. */
static uint32_t fresh_seed(void)
{
    const uint64_t clock = (uint64_t)time(NULL);
    const uint64_t timer = (uint64_t)SDL_GetPerformanceCounter();
    return rng_hash((uint32_t)(clock ^ (clock >> 32)) ^
                    rng_hash((uint32_t)(timer ^ (timer >> 32))));
}

/* Time keeping for a fixed-step loop: how many ticks the last frame was worth. */
typedef struct Clock {
    Uint64 previous;
    double accumulator;
} Clock;

static void clock_start(Clock *clock)
{
    clock->previous = SDL_GetPerformanceCounter();
    clock->accumulator = 0.0;
}

/* Takes the time since the last call into account. */
static void clock_advance(Clock *clock)
{
    const Uint64 now = SDL_GetPerformanceCounter();
    double elapsed = (double)(now - clock->previous) /
                     (double)SDL_GetPerformanceFrequency();
    clock->previous = now;
    if (elapsed > MAX_FRAME_SECONDS) {
        elapsed = MAX_FRAME_SECONDS;
    }
    clock->accumulator += elapsed;
}

/* True (once for each) while a whole tick's time is waiting. */
static bool clock_tick(Clock *clock)
{
    if (clock->accumulator < (double)TICK_DT) {
        return false;
    }
    clock->accumulator -= (double)TICK_DT;
    return true;
}

/*
 * What is held now: the keyboard and any USB controller, with the controller's single attack
 * button A turned into the attack he can do (player/player_attack.h). With no player (the menus
 * and the map, and the pause menu) A is a punch, which chooses.
 */
static uint32_t read_buttons(AttackPad *attack, const Player *player)
{
    return attack_resolve(attack, player, platform_read_buttons());
}

/* ---- The save file, what he wears and what he has found -------------------------------- */

typedef struct SaveFile {
    char path[1024];            /* empty: nowhere to keep it */
    SaveData data;
} SaveFile;

static void store_save(const SaveFile *save)
{
    if (save->path[0] == '\0') {
        return;
    }
    const StageList stages = stage_list();
    if (!save_store(save->path, &stages, &save->data)) {
        fprintf(stderr, "could not save progress to %s\n", save->path);
    }
}

/* The pictures and the save file, together wherever there is a wardrobe: what he puts on is painted in the one and written in the other. */
typedef struct Closet {
    SpriteSheet *sheet;
    SaveFile *save;
} Closet;

/* What a menu's options start from: what he wears, and whether the costumes are his to wear. */
static void closet_open(const Closet *closet, OptionsMenu *options)
{
    const StageList stages = stage_list();
    options->outfit = closet->save->data.outfit;
    options->beaten = game_beaten(&stages, &closet->save->data.progress);
}

/* After a tick of a menu: when he has put something else on (`outfit`, the menu's), he is seen in it at once and it is kept. */
static void closet_wear(const Closet *closet, SDL_Renderer *renderer, const Outfit *outfit)
{
    if (!outfit_same(outfit, &closet->save->data.outfit)) {
        closet->save->data.outfit = *outfit;
        store_save(closet->save);
        (void)sprites_dress(closet->sheet, renderer, outfit);       /* (it says so if it cannot: he is seen as he was) */
    }
}

/* After a tick: what he has found, and what he has taken in his hand in a menu, is kept at once. */
static void closet_keep_items(const Closet *closet, const ItemBag *items)
{
    closet->save->data.items = *items;
    store_save(closet->save);
}

/*
 * The start menu. Returns true to go on to the game, false to quit (the window
 * closed, QUIT chosen, or Esc on the first page).
 */
static bool run_menu(Platform *platform, const Closet *closet, Audio *audio,
                     uint32_t seed)
{
    Menu menu;
    MenuArt art;
    if (!menu_init(&menu, platform->view.width, seed)) {
        return true;                /* no menu to show: just play */
    }
    if (!menu_art_create(&art, platform->renderer, platform->view.width)) {
        menu_free(&menu);
        return true;
    }
    closet_open(closet, &menu.options);
    menu.options.items = closet->save->data.items;
    audio_set_music(audio, MUSIC_TRACK_WINTER);
    Fx fx;
    fx_init(&fx, platform->view.width, seed);
    Sfx sfx;
    sfx_init(&sfx, seed);
    Clock clock;
    clock_start(&clock);
    /* A key still held from before (Enter, in the pause menu) is not a new press. */
    AttackPad attack = { 0u, 0 };
    Input input = { read_buttons(&attack, NULL), 0, 0 };
    bool escape = false;
    bool start = false;             /* the controller's Start went down: here it chooses, as Select does */
    bool window_closed = false;

    while (menu.outcome == MENU_OUTCOME_NONE && !window_closed) {
        clock_advance(&clock);
        const PlatformEvents events = platform_poll_events();
        window_closed = events.quit;
        escape = escape || events.escape;
        if (events.pad_start && menu.screen == MENU_SCREEN_OPTIONS) {
            escape = true;          /* ...but in the options it goes back, as in the pause menu: the controller has no Esc */
        } else {
            start = start || events.pad_start;
        }

        while (clock_tick(&clock)) {
            input_update(&input, read_buttons(&attack, NULL) | (start ? (uint32_t)BUTTON_CONFIRM : 0u));
            start = false;
            menu_update(&menu, &input, escape);
            escape = false;
            closet_wear(closet, platform->renderer, &menu.options.outfit);
            if (menu.options.items.held != closet->save->data.items.held) {
                closet_keep_items(closet, &menu.options.items);
            }
            fx_update(&fx, &menu.world);
            sfx_update(&sfx, &menu.world);     /* his hops: jumps and landings */
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            SoundEvent sounds[SFX_MAX_EVENTS];
            const int heard = menu_sounds(&menu, sounds, SFX_MAX_EVENTS);
            for (int i = 0; i < heard; i++) {
                audio_play(audio, &sounds[i]);
            }
        }

        render_menu(platform->renderer, closet->sheet, &menu, &fx, &art);
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);
        }
    }
    const bool play = !window_closed && menu.outcome == MENU_OUTCOME_START;
    menu_art_destroy(&art);
    menu_free(&menu);
    return play;
}

typedef enum RunEnd {
    RUN_QUIT,           /* the window was closed */
    RUN_MAIN_MENU,      /* back to the start menu from the pause menu */
    RUN_MAP,            /* back to the world map from the pause menu */
    RUN_CLEARED,        /* the stage was won (a single-stage game) */
    RUN_FAILED          /* the game could not be built (run_house) */
} RunEnd;

/*
 * Plays until the window is closed, the player goes back to the main menu or the
 * map (`has_map`: the pause menu offers it), or wins the stage it was started for.
 */
static RunEnd run(Platform *platform, const Closet *closet, Game *game,
                  Audio *audio, bool fade_in, bool has_map, HouseWalk *walk)
{
    Fx fx;
    fx_init(&fx, platform->view.width, game->seed);
    fx.money_shown = game->money;       /* the counter starts at what he brought along */
    Sfx sfx;
    sfx_init(&sfx, game->seed);
    Clock clock;
    clock_start(&clock);
    /* What is held when it starts (the key that chose START) is not a new press. */
    AttackPad attack = { 0u, 0 };
    Input input = { read_buttons(&attack, &game->player), 0, 0 };
    bool debug_overlay = false;
    bool running = true;
    RunEnd end = RUN_QUIT;
    uint32_t announced_seed = game->seed;
    double since_start = 0.0;
    Pause pause;
    bool paused = false;
    bool escape = false;            /* Esc went down while the pause menu was open */

    printf("level seed: %u\n", (unsigned)game->seed);

    while (running) {
        clock_advance(&clock);

        const PlatformEvents events = platform_poll_events();
        running = !events.quit;
        debug_overlay ^= events.toggle_debug;
        const bool toggle_pause = events.escape || events.pad_start;     /* Esc, or the controller's Start */
        if (toggle_pause && !paused) {
            paused = true;
            if (has_map) {
                pause_open_with_map(&pause);
            } else {
                pause_open(&pause);
            }
            closet_open(closet, &pause.options);
            pause.options.items = carry_of(game).items;
            audio_silence_loops(audio);             /* the boomerang stops whirring, the engine idles out */
        } else if (toggle_pause) {
            escape = true;
        }

        /* Fixed-step simulation, decoupled from the display refresh rate. */
        while (running && clock_tick(&clock)) {
            input_update(&input, read_buttons(&attack, paused ? NULL : &game->player));
            if (paused) {
                /* The game stands still: only the pause menu runs. */
                pause_update(&pause, &input, escape);
                escape = false;
                closet_wear(closet, platform->renderer, &pause.options.outfit);
                if (pause.options.items.held != carry_of(game).items.held && game_take_in_hand(game, pause.options.items.held)) {
                    closet_keep_items(closet, &pause.options.items);
                }
                SoundEvent sounds[SFX_MAX_EVENTS];
                const int heard = menu_event_sounds(pause.events, sounds, SFX_MAX_EVENTS);
                for (int i = 0; i < heard; i++) {
                    audio_play(audio, &sounds[i]);
                }
                if (pause.outcome == PAUSE_OUTCOME_CONTINUE) {
                    paused = false;
                } else if (pause.outcome == PAUSE_OUTCOME_MAIN_MENU) {
                    end = RUN_MAIN_MENU;
                    running = false;
                } else if (pause.outcome == PAUSE_OUTCOME_MAP) {
                    end = RUN_MAP;
                    running = false;
                }
                continue;
            }
            since_start += (double)TICK_DT;
            (void)housewalk_update(walk, game, &input);     /* (no walk: the one-room and level games) */
            if (!housewalk_frozen(walk)) {
                game_update(game, &input);
            }
            const ItemBag items = carry_of(game).items;
            if (items.found != closet->save->data.items.found) {
                closet_keep_items(closet, &items);           /* a new one: his from this moment, whatever happens to the game */
            }
            audio_set_music(audio, music_track_for_game(game));     /* the house, the cave, the forest */
            fx_update(&fx, game);
            sfx_update(&sfx, game);
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            audio_set_loop(audio, &sfx.loop);
            audio_set_loop(audio, &sfx.engine);
            audio_set_loop(audio, &sfx.wind);
            if (game_stage_over(game)) {
                end = RUN_CLEARED;
                running = false;
            }
            if (game->seed != announced_seed) {
                announced_seed = game->seed;
                printf("level seed: %u\n", (unsigned)announced_seed);
            }
        }

        render_game(platform->renderer, closet->sheet, game, &fx, debug_overlay);
        if (paused) {
            render_pause(platform->renderer, closet->sheet, &pause);
        }
        if (fade_in && since_start < GAME_FADE_IN_SECONDS) {
            render_fade(platform->renderer, platform->view.width,
                        (float)(1.0 - since_start / GAME_FADE_IN_SECONDS));
        }
        if (game_stage_cleared(game) && housewalk_darkness(walk) == 0.0f) {      /* (the plane flying on has the dithered fade instead) */
            render_fade(platform->renderer, platform->view.width, game_stage_fade(game));
        }
        draw_transition(platform->renderer, platform->view.width, housewalk_darkness(walk));
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);   /* do not spin a core when vsync is unavailable */
        }
    }
    audio_silence_loops(audio);
    return end;
}

/* ---- The world map ------------------------------------------------------------------ */

typedef enum MapEnd {
    MAP_END_ENTER,      /* a stage was chosen */
    MAP_END_MENU,       /* back to the start menu */
    MAP_END_QUIT        /* the window was closed */
} MapEnd;

/* The map, until a stage is chosen, Esc goes back to the menu, or the window closes. */
static MapEnd run_map(Platform *platform, const SpriteSheet *sheet, Audio *audio,
                      WorldMap *map, const WorldMapArt *art, uint32_t seed)
{
    audio_set_music(audio, MUSIC_TRACK_MAP);
    Fx fx;
    fx_init(&fx, platform->view.width, seed);
    fx.money_shown = map->world.money;      /* the counter shows what he has from the first frame */
    Sfx sfx;
    sfx_init(&sfx, seed);
    Clock clock;
    clock_start(&clock);
    /* A key still held from before (the one that chose START, or the stage) is not a press. */
    AttackPad attack = { 0u, 0 };
    Input input = { read_buttons(&attack, NULL), 0, 0 };
    bool escape = false;
    bool window_closed = false;
    double since_start = 0.0;

    while (map->outcome == WORLDMAP_OUTCOME_NONE && !window_closed) {
        clock_advance(&clock);
        const PlatformEvents events = platform_poll_events();
        window_closed = events.quit;
        escape = escape || events.escape;

        while (clock_tick(&clock)) {
            since_start += (double)TICK_DT;
            input_update(&input, read_buttons(&attack, NULL));
            worldmap_update(map, &input, escape);
            escape = false;
            fx_update(&fx, &map->world);
            sfx_update(&sfx, &map->world);         /* his hop: the jump */
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            SoundEvent sounds[SFX_MAX_EVENTS];
            const int heard = worldmap_event_sounds(map->events, sounds, SFX_MAX_EVENTS);
            for (int i = 0; i < heard; i++) {
                audio_play(audio, &sounds[i]);
            }
        }

        render_worldmap(platform->renderer, sheet, map, &fx, art);
        if (since_start < GAME_FADE_IN_SECONDS) {
            render_fade(platform->renderer, platform->view.width,
                        (float)(1.0 - since_start / GAME_FADE_IN_SECONDS));
        }
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);
        }
    }
    if (window_closed) {
        return MAP_END_QUIT;
    }
    return map->outcome == WORLDMAP_OUTCOME_ENTER ? MAP_END_ENTER : MAP_END_MENU;
}

static void keep_progress(SaveFile *save, const Progress *progress)
{
    save->data.progress = *progress;
    store_save(save);
}

/* His money, the items he has found (and the one in his hand), and his sister and his dog once he has found them, are his for good: written every time he leaves a place to play, so the next session has them. */
static void keep_carry(SaveFile *save, const Carry *carry)
{
    save->data.money = carry->money;
    save->data.claire = save->data.claire || carry->claire;
    save->data.barney = save->data.barney || carry->barney;
    save->data.items = carry->items;
    store_save(save);
}

/* What he brings to a game he starts from the menu: the money he has, the items he has found with the one in his hand, and his sister and his dog if he has found them. */
static Carry carry_from_save(const SaveFile *save)
{
    return (Carry){ .money = save->data.money, .items = save->data.items, .claire = save->data.claire, .barney = save->data.barney };
}

/* ---- The house ---------------------------------------------------------------------- */

/*
 * A game that was left for the map (the pause menu's MAP) and is kept, as it was, until he chooses the stage he is in again
 * (the user, 2026-12-13: "take them back to the game exactly where they are; DO NOT start a new game at that stage"). Choosing
 * any other stage, the menu, or quitting, lets it go.
 */
typedef struct Session {
    Game game;
    HouseWalk walk;
    const Stage *stage;     /* the stage the map shows him in (the one he entered, or the one a plane carried him on into) */
    bool live;              /* `game` is kept */
    const char *part;       /* a test run: the part of the ending to jump to, once (finale_parts.h) */
} Session;

static void session_drop(Session *session)
{
    if (session->live) {
        game_free(&session->game);
        session->live = false;
    }
}

/*
 * Plays the session's game until it ends, from where it stands. Leaves `carry` with what he has and `ended` with the stage he leaves
 * from. A game left for the map (RUN_MAP) is kept in the session; any other end frees it.
 */
static RunEnd session_run(Platform *platform, const Closet *closet, Audio *audio, Session *session, Carry *carry,
                          bool fade_in, bool has_map, const Stage **ended)
{
    const RunEnd end = run(platform, closet, &session->game, audio, fade_in, has_map, &session->walk);
    *carry = carry_of(&session->game);
    if (session->game.stage != NULL) {
        *ended = session->game.stage;
    }
    session->stage = *ended;
    session->live = end == RUN_MAP;
    if (!session->live) {
        game_free(&session->game);
    }
    return end;
}

/*
 * The house, from the playroom (the first stage on the map, `--stage house`): he walks about its rooms, and out of the
 * kitchen's door into the first stage (housewalk.h); `has_map`: the pause menu offers the map. Ends as `run` does, or RUN_FAILED when
 * the house cannot be built; `carry` is what he has (and what he brings in).
 */
static RunEnd run_house(Platform *platform, const Closet *closet, Audio *audio, uint32_t seed,
                        Carry *carry, Session *session, bool has_map, const Stage **ended)
{
    if (!game_init_room(&session->game, platform->view.width, HOUSE_PLAYROOM)) {
        fprintf(stderr, "failed to build the house\n");
        return RUN_FAILED;
    }
    carry_apply(&session->game, carry);
    housewalk_init(&session->walk, seed);
    return session_run(platform, closet, audio, session, carry, true, has_map, ended);
}

/*
 * One stage from its start, with what he carries. The first stage begins in the house when `via_house` (the map's way in; `--stage` plays the forest itself). `ended`
 * is the stage he was in when it ended: not `stage` when a plane carried him on (the lake into the sky).
 */
static RunEnd play_stage(Platform *platform, const Closet *closet, Audio *audio, const Stage *stage, uint32_t house_seed,
                         Session *session, Carry *carry, bool via_house, bool fade_in, bool has_map, const Stage **ended)
{
    *ended = stage;
    session_drop(session);                  /* (a game left for the map, and not chosen again) */
    if (via_house && strcmp(stage->key, HOUSE_FIRST_STAGE_KEY) == 0) {
        /* The first stage always begins in the house, in the playroom (cleared or not); its kitchen door leads out to the forest. */
        *ended = stage;
        return run_house(platform, closet, audio, house_seed, carry, session, has_map, ended);
    }
    if (!game_init_stage(&session->game, platform->view.width, stage, fresh_seed())) {
        fprintf(stderr, "failed to build the level\n");
        return RUN_FAILED;
    }
    carry_apply(&session->game, carry);
    finale_part_apply(&session->game, session->part);
    session->part = NULL;                   /* the stages after it are played from their starts */
    printf("stage: %s\n", stage->name);
    housewalk_init(&session->walk, fresh_seed());            /* (the lake's plane flies on into the sky: housewalk.h) */
    return session_run(platform, closet, audio, session, carry, fade_in, has_map, ended);
}

/*
 * The map and the stages chosen on it, until the player goes back to the menu
 * (true) or quits (false). Clearing a stage is saved at once. `carry` is what he
 * brings to it (his money and what is in his hand), and keeps from stage to stage.
 */
static bool run_world_map(Platform *platform, const Closet *closet, Audio *audio,
                          uint32_t seed, Carry carry)
{
    SaveFile *save = closet->save;
    const StageList stages = stage_list();
    const WorldDef *world = world_get(0);
    WorldMap map;
    WorldMapArt art;
    if (world == NULL || !worldmap_art_create(&art, platform->renderer, world, platform->view.width)) {
        return true;
    }
    if (!worldmap_init(&map, world, &stages, &save->data.progress, platform->view.width)) {
        worldmap_art_destroy(&art);
        fprintf(stderr, "failed to build the map\n");
        return true;
    }
    bool to_menu = false;
    bool quit = false;
    Session session = { .live = false };       /* the game he left for the map, if he did */
    while (!to_menu && !quit) {
        worldmap_set_money(&map, carry.money);
        (void)worldmap_art_dress(&art, platform->renderer, &save->data.outfit);     /* (he may have changed in a stage's pause menu) */
        const MapEnd end = run_map(platform, closet->sheet, audio, &map, &art, seed);
        if (end == MAP_END_QUIT) {
            quit = true;
        } else if (end == MAP_END_MENU) {
            to_menu = true;
        } else {
            /* The stage he chose, and then the next one each time he clears one (the user, 2026-12-11: "upon finishing one stage, the player should
             * immediately start the next one"): the map comes back only from the pause menu, or after the last stage that is built. */
            const Stage *stage = stage_at(&stages, worldmap_stage(&map));
            RunEnd result = RUN_FAILED;
            /* The stage he is already playing, chosen again: back into that game, exactly where he left it, not a new one. */
            bool resume = session.live && strcmp(session.stage->key, stage->key) == 0;
            while (stage != NULL) {
                const int index = stage_find(&stages, stage->key);
                const Stage *ended = stage;         /* the stage he leaves from: not the one he entered when a plane carried him on */
                if (resume) {
                    resume = false;
                    result = session_run(platform, closet, audio, &session, &carry, false, true, &ended);
                } else {
                    result = play_stage(platform, closet, audio, stage, seed, &session, &carry, true, true, true, &ended);
                }
                if (result == RUN_FAILED) {
                    break;
                }
                keep_carry(save, &carry);
                if (ended != stage) {
                    /* A plane carried him on into the next stage: the one he took off from is won, whatever comes of the flight. */
                    worldmap_stage_cleared(&map, index);
                    keep_progress(save, worldmap_progress(&map));
                    worldmap_stage_reached(&map, stage_find(&stages, ended->key));     /* and he comes back to the map on the node of the one he flew into */
                }
                stage = NULL;
                if (result == RUN_CLEARED) {
                    worldmap_stage_cleared(&map, stage_find(&stages, ended->key));
                    keep_progress(save, worldmap_progress(&map));
                    stage = stage_next(&stages, ended);
                    if (stage != NULL) {
                        worldmap_stage_reached(&map, stage_find(&stages, stage->key));  /* the map, if he asks for it, shows him at the stage he is in */
                    }
                }
            }
            if (result == RUN_FAILED || result == RUN_MAP) {
                worldmap_resume(&map);
            } else if (result != RUN_CLEARED) {         /* (a stage cleared with no other after it: the map, with the arrival of what it opened) */
                to_menu = result == RUN_MAIN_MENU;
                quit = result == RUN_QUIT;
            }
        }
    }
    session_drop(&session);
    worldmap_free(&map);
    worldmap_art_destroy(&art);
    return !quit;
}

/* Reads the save file beside the executable (making it, with the defaults, if it is not there). */
static void load_save_file(SaveFile *save)
{
    save_defaults(&save->data);
    if (!platform_path_beside_exe(SAVEFILE_NAME, save->path, sizeof save->path)) {
        fprintf(stderr, "no place to keep %s: progress will not be saved\n", SAVEFILE_NAME);
        return;
    }
    const StageList stages = stage_list();
    switch (save_load(save->path, &stages, &save->data)) {
    case SAVE_LOADED:
        break;
    case SAVE_MISSING:
        (void)save_store(save->path, &stages, &save->data);     /* so the setting can be found */
        break;
    case SAVE_UNREADABLE: {
        /* Not valid JSON: keep what is there for the player to mend, and start afresh. */
        char kept[1100];
        (void)snprintf(kept, sizeof kept, "%s.bad", save->path);
        fprintf(stderr, "%s is not valid; moved to %s and starting afresh\n", save->path, kept);
        (void)rename(save->path, kept);
        (void)save_store(save->path, &stages, &save->data);
        break;
    }
    }
}

int main(int argc, char **argv)
{
    Options options = { .difficulty = DEFAULT_DIFFICULTY };

    if (!parse_args(argc, argv, &options)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (options.show_help) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }
    if (!options.have_seed) {
        options.seed = fresh_seed();
    }
    /* A level asked for by its seed is a random one: it has no place on the map. */
    SaveFile save;
    load_save_file(&save);
    const bool use_map = !options.have_seed &&
        (options.world_map == MAP_SWITCH_ON ||
         (options.world_map == MAP_SWITCH_CONFIG && save.data.world_map));

    int status = EXIT_FAILURE;
    Platform platform;
    SpriteSheet sheet;
    Game game;
    Audio audio;

    if (!platform_init(&platform)) {
        return EXIT_FAILURE;
    }
    SDL_Surface *icon = draw_icon_create(ICON_WINDOW_SIZE);     /* Bernie, for the taskbar and Alt-Tab; no icon, no harm */
    if (icon != NULL) {
        SDL_SetWindowIcon(platform.window, icon);
        SDL_FreeSurface(icon);
    }
    (void)audio_init(&audio);     /* no sound card: play in silence */
    if (sprites_create(&sheet, platform.renderer, platform.view.width)) {
        const LevelParams params =
            level_params_for_difficulty(options.difficulty);
        /* The menu, a game, and (from the pause menu) the menu again, until quit. */
        const bool testing_a_stage = options.in_house || options.stage != NULL;
        bool show_menu = !options.skip_menu && !testing_a_stage;
        bool stage_first = testing_a_stage;     /* the first game is that stage */
        const Closet closet = { &sheet, &save };
        (void)sprites_dress(&sheet, platform.renderer, &save.data.outfit);      /* what he had on last time */
        status = EXIT_SUCCESS;
        for (bool again = true; again;) {
            if (show_menu && !run_menu(&platform, &closet, &audio, options.seed)) {
                break;
            }
            Carry carry = carry_from_save(&save);   /* his money; what he takes from the house to the map comes back in it */
            if (stage_first) {
                stage_first = false;
                RunEnd end = RUN_FAILED;
                Session session = { .live = false, .part = options.part };      /* (a test run has no map to leave for: never kept) */
                if (options.in_house) {
                    const Stage *entered = NULL;
                    end = run_house(&platform, &closet, &audio, options.seed, &carry, &session, false, &entered);
                } else {
                    /* The stage asked for, and the next one each time he clears one, as on the map. */
                    const StageList stages = stage_list();
                    const Stage *stage = options.stage;
                    bool fade_in = false;
                    while (stage != NULL) {
                        const Stage *ended;
                        end = play_stage(&platform, &closet, &audio, stage, options.seed, &session, &carry, false, fade_in, false, &ended);
                        stage = end == RUN_CLEARED ? stage_next(&stages, ended) : NULL;
                        fade_in = true;
                    }
                }
                if (end == RUN_FAILED) {
                    status = EXIT_FAILURE;
                    break;
                }
                keep_carry(&save, &carry);
                again = end == RUN_MAIN_MENU || end == RUN_CLEARED;     /* (won: the menu, as after any game) */
                show_menu = true;
                continue;
            }
            if (use_map) {
                /* The map, and the stages on it, until the menu is asked for again. */
                again = run_world_map(&platform, &closet, &audio, options.seed, carry);
                show_menu = true;
                continue;
            }
            if (!game_init(&game, platform.view.width, options.seed, &params)) {
                fprintf(stderr, "failed to build the level\n");
                status = EXIT_FAILURE;
                break;
            }
            carry_apply(&game, &carry);
            again = run(&platform, &closet, &game, &audio, show_menu, false, NULL) == RUN_MAIN_MENU;
            const Carry left = carry_of(&game);
            keep_carry(&save, &left);
            game_free(&game);
            show_menu = true;
            if (!options.have_seed) {
                options.seed = fresh_seed();        /* the next game is a new level */
            }
        }
        sprites_destroy(&sheet);
    }
    audio_shutdown(&audio);
    platform_shutdown(&platform);
    return status;
}
