#include "sdl_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "platform/basepath.h"
#include "player/player_hands.h"
#include "render/map_bernie.h"
#include "render/render_menu.h"
#include "render/render_worldmap.h"
#include "render/sprites.h"
#include "ui/worldmap.h"
#include "ui/menu.h"
#include "platform/audio.h"
#include "platform/gamepad.h"
#include "platform/platform.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/savefile.h"
#include "world/stage.h"
#include "world/worlds.h"

/* ---- The real functions behind the wrapped ones ------------------------------------------- */

int __real_SDL_Init(Uint32 flags);
int __real_SDL_InitSubSystem(Uint32 flags);
SDL_Joystick *__real_SDL_JoystickOpen(int device_index);
SDL_Window *__real_SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags);
SDL_Renderer *__real_SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags);
int __real_SDL_GetRendererInfo(SDL_Renderer *renderer, SDL_RendererInfo *info);
SDL_Surface *__real_SDL_CreateRGBSurfaceWithFormat(Uint32 flags, int w, int h, int depth, Uint32 format);
SDL_Texture *__real_SDL_CreateTextureFromSurface(SDL_Renderer *renderer, SDL_Surface *surface);
SDL_Texture *__real_SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h);
int __real_SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch);
void *__real_SDL_calloc(size_t count, size_t size);
void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
SDL_AudioDeviceID __real_SDL_OpenAudioDevice(const char *device, int iscapture,
                                             const SDL_AudioSpec *desired, SDL_AudioSpec *obtained,
                                             int allowed_changes);
SDL_Thread *__real_SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data);
char *__real_SDL_GetBasePath(void);
void __real_SDL_RenderPresent(SDL_Renderer *renderer);
bool __real_menu_init(Menu *menu, int view_w, uint32_t seed);
bool __real_menu_art_create(MenuArt *art, SDL_Renderer *renderer, int view_w);
bool __real_worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                                int view_w);
bool __real_worldmap_init(WorldMap *map, const WorldDef *def, const StageList *stages,
                          const Progress *progress, int view_w);
bool __real_game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params);
bool __real_game_init_stage(Game *game, int view_w, const Stage *stage, uint32_t seed);
void __real_carry_apply(Game *game, const Carry *carry);
bool __real_game_init_room(Game *game, int view_w, HouseRoom room);
bool __real_sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w);
bool __real_audio_init(Audio *audio);
bool __real_save_store(const char *path, const StageList *stages, const SaveData *data);
const WorldDef *__real_world_get(int index);
const Stage *__real_stage_at(const StageList *list, int index);
bool __real_mini_bernie_paint(SDL_Surface *surface, int x, int y, MiniFrame frame);
void __real_game_update(Game *game, const Input *input);
void __real_SDL_Delay(Uint32 ms);
int __real_SDL_GetRendererOutputSize(SDL_Renderer *renderer, int *w, int *h);

/* ---- Failures --------------------------------------------------------------------------------- */

static long g_calls[FAULT_COUNT];
static long g_countdown[FAULT_COUNT];       /* -1: not armed */
static int g_fired[FAULT_COUNT];
static int g_always[FAULT_COUNT];
static int g_silent;
static int g_size_calls;

void fault_reset(void)
{
    for (int i = 0; i < FAULT_COUNT; i++) {
        g_calls[i] = 0;
        g_countdown[i] = -1;
        g_fired[i] = 0;
        g_always[i] = 0;
    }
}

void fault_arm_always(Fault fault, long nth)
{
    fault_arm(fault, nth);
    g_always[fault] = 1;
}

void silence_audio(int on)
{
    g_silent = on;
}

void real_delay(unsigned ms)
{
    __real_SDL_Delay(ms);
}

void fault_arm(Fault fault, long nth)
{
    g_countdown[fault] = nth;
    g_fired[fault] = 0;
}

long fault_calls(Fault fault)
{
    return g_calls[fault];
}

int fault_fired(Fault fault)
{
    return g_fired[fault];
}

/* True when this call of `fault`'s function is the one to fail. */
static int hit(Fault fault)
{
    g_calls[fault]++;
    if (g_countdown[fault] < 0) {
        return 0;
    }
    if (g_countdown[fault] == 0) {
        g_countdown[fault] = g_always[fault] ? 0 : -1;
        g_fired[fault] = 1;
        return 1;
    }
    g_countdown[fault]--;
    return 0;
}

int __wrap_SDL_Init(Uint32 flags);
int __wrap_SDL_InitSubSystem(Uint32 flags);
SDL_Window *__wrap_SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags);
SDL_Renderer *__wrap_SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags);
int __wrap_SDL_GetRendererInfo(SDL_Renderer *renderer, SDL_RendererInfo *info);
SDL_Surface *__wrap_SDL_CreateRGBSurfaceWithFormat(Uint32 flags, int w, int h, int depth, Uint32 format);
SDL_Texture *__wrap_SDL_CreateTextureFromSurface(SDL_Renderer *renderer, SDL_Surface *surface);
SDL_Texture *__wrap_SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h);
int __wrap_SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch);
void *__wrap_SDL_calloc(size_t count, size_t size);
void *__wrap_malloc(size_t size);
void *__wrap_calloc(size_t count, size_t size);
SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(const char *device, int iscapture,
                                             const SDL_AudioSpec *desired, SDL_AudioSpec *obtained,
                                             int allowed_changes);
SDL_Thread *__wrap_SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data);
char *__wrap_SDL_GetBasePath(void);
bool __wrap_menu_init(Menu *menu, int view_w, uint32_t seed);
bool __wrap_menu_art_create(MenuArt *art, SDL_Renderer *renderer, int view_w);
bool __wrap_worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                                int view_w);
bool __wrap_worldmap_init(WorldMap *map, const WorldDef *def, const StageList *stages,
                          const Progress *progress, int view_w);
bool __wrap_game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params);
bool __wrap_game_init_stage(Game *game, int view_w, const Stage *stage, uint32_t seed);
bool __wrap_game_init_room(Game *game, int view_w, HouseRoom room);
bool __wrap_sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w);
bool __wrap_audio_init(Audio *audio);
bool __wrap_save_store(const char *path, const StageList *stages, const SaveData *data);
const WorldDef *__wrap_world_get(int index);
const Stage *__wrap_stage_at(const StageList *list, int index);
bool __wrap_mini_bernie_paint(SDL_Surface *surface, int x, int y, MiniFrame frame);

int __wrap_SDL_Init(Uint32 flags)
{
    return hit(FAULT_SDL_INIT) ? -1 : __real_SDL_Init(flags);
}

int __wrap_SDL_InitSubSystem(Uint32 flags)
{
    return hit(FAULT_SDL_INIT_SUBSYSTEM) ? -1 : __real_SDL_InitSubSystem(flags);
}

SDL_Window *__wrap_SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags)
{
    return hit(FAULT_CREATE_WINDOW) ? NULL : __real_SDL_CreateWindow(title, x, y, w, h, flags);
}

int __wrap_SDL_GetRendererInfo(SDL_Renderer *renderer, SDL_RendererInfo *info)
{
    return hit(FAULT_RENDERER_INFO) ? -1 : __real_SDL_GetRendererInfo(renderer, info);
}

SDL_Renderer *__wrap_SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags)
{
    return hit(FAULT_CREATE_RENDERER) ? NULL : __real_SDL_CreateRenderer(window, index, flags);
}

SDL_Surface *__wrap_SDL_CreateRGBSurfaceWithFormat(Uint32 flags, int w, int h, int depth, Uint32 format)
{
    return hit(FAULT_SURFACE) ? NULL
                              : __real_SDL_CreateRGBSurfaceWithFormat(flags, w, h, depth, format);
}

SDL_Texture *__wrap_SDL_CreateTextureFromSurface(SDL_Renderer *renderer, SDL_Surface *surface)
{
    return hit(FAULT_TEXTURE_FROM_SURFACE) ? NULL
                                           : __real_SDL_CreateTextureFromSurface(renderer, surface);
}

SDL_Texture *__wrap_SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h)
{
    return hit(FAULT_CREATE_TEXTURE) ? NULL
                                     : __real_SDL_CreateTexture(renderer, format, access, w, h);
}

int __wrap_SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch)
{
    return hit(FAULT_UPDATE_TEXTURE) ? -1 : __real_SDL_UpdateTexture(texture, rect, pixels, pitch);
}

void *__wrap_SDL_calloc(size_t count, size_t size)
{
    return hit(FAULT_SDL_CALLOC) ? NULL : __real_SDL_calloc(count, size);
}

void *__wrap_malloc(size_t size)
{
    return hit(FAULT_MALLOC) ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t count, size_t size)
{
    return hit(FAULT_CALLOC) ? NULL : __real_calloc(count, size);
}

SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(const char *device, int iscapture,
                                             const SDL_AudioSpec *desired, SDL_AudioSpec *obtained,
                                             int allowed_changes)
{
    return hit(FAULT_OPEN_AUDIO) ? 0
        : __real_SDL_OpenAudioDevice(device, iscapture, desired, obtained, allowed_changes);
}

SDL_Thread *__wrap_SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data)
{
    return hit(FAULT_CREATE_THREAD) ? NULL : __real_SDL_CreateThread(fn, name, data);
}

char *__wrap_SDL_GetBasePath(void)
{
    return hit(FAULT_BASE_PATH) ? NULL : __real_SDL_GetBasePath();
}

bool __wrap_menu_init(Menu *menu, int view_w, uint32_t seed)
{
    return hit(FAULT_MENU_INIT) ? false : __real_menu_init(menu, view_w, seed);
}

bool __wrap_menu_art_create(MenuArt *art, SDL_Renderer *renderer, int view_w)
{
    return hit(FAULT_MENU_ART) ? false : __real_menu_art_create(art, renderer, view_w);
}

bool __wrap_worldmap_art_create(WorldMapArt *art, SDL_Renderer *renderer, const WorldDef *world,
                                int view_w)
{
    return hit(FAULT_WORLDMAP_ART) ? false : __real_worldmap_art_create(art, renderer, world, view_w);
}

bool __wrap_worldmap_init(WorldMap *map, const WorldDef *def, const StageList *stages,
                          const Progress *progress, int view_w)
{
    return hit(FAULT_WORLDMAP_INIT) ? false
                                    : __real_worldmap_init(map, def, stages, progress, view_w);
}

bool __wrap_game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params)
{
    return hit(FAULT_GAME_INIT) ? false : __real_game_init(game, view_w, seed, params);
}

bool __wrap_game_init_stage(Game *game, int view_w, const Stage *stage, uint32_t seed)
{
    return hit(FAULT_GAME_INIT_STAGE) ? false : __real_game_init_stage(game, view_w, stage, seed);
}

bool __wrap_game_init_room(Game *game, int view_w, HouseRoom room)
{
    return hit(FAULT_GAME_INIT_ROOM) ? false : __real_game_init_room(game, view_w, room);
}

bool __wrap_sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w)
{
    return hit(FAULT_SPRITES_CREATE) ? false : __real_sprites_create(sheet, renderer, view_w);
}

bool __wrap_audio_init(Audio *audio)
{
    if (g_silent) {
        memset(audio, 0, sizeof *audio);
        return false;
    }
    return hit(FAULT_AUDIO_INIT) ? false : __real_audio_init(audio);
}

bool __wrap_save_store(const char *path, const StageList *stages, const SaveData *data)
{
    return hit(FAULT_SAVE_STORE) ? false : __real_save_store(path, stages, data);
}

const WorldDef *__wrap_world_get(int index)
{
    return hit(FAULT_WORLD_GET) ? NULL : __real_world_get(index);
}

bool __wrap_mini_bernie_paint(SDL_Surface *surface, int x, int y, MiniFrame frame)
{
    return hit(FAULT_MINI_PAINT) ? false : __real_mini_bernie_paint(surface, x, y, frame);
}

const Stage *__wrap_stage_at(const StageList *list, int index)
{
    return hit(FAULT_STAGE_AT) ? NULL : __real_stage_at(list, index);
}

/* ---- The controllers --------------------------------------------------------------------------- */

SDL_Joystick *__wrap_SDL_JoystickOpen(int device_index);

/*
 * Only the controllers the script plugs in (virtual ones) can be opened: a real controller on the machine that runs the
 * tests (the player's own, say) is never read, so that its buttons cannot press anything in a test.
 */
SDL_Joystick *__wrap_SDL_JoystickOpen(int device_index)
{
    return SDL_JoystickIsVirtual(device_index) ? __real_SDL_JoystickOpen(device_index) : NULL;
}

/* ---- The clock and the keyboard ------------------------------------------------------------ */

Uint64 __wrap_SDL_GetPerformanceCounter(void);
void __wrap_SDL_Delay(Uint32 ms);
const Uint8 *__wrap_SDL_GetKeyboardState(int *numkeys);
void __wrap_SDL_RenderPresent(SDL_Renderer *renderer);
void __wrap_game_update(Game *game, const Input *input);

static Uint64 g_counter;
static Uint8 g_keys[SDL_NUM_SCANCODES];

/* Each look at the clock is a frame's time (a hair over a 60th of a second). */
Uint64 __wrap_SDL_GetPerformanceCounter(void)
{
    g_counter += (Uint64)((double)SDL_GetPerformanceFrequency() * (1.0 / 60.0) * 1.001);
    return g_counter;
}

void __wrap_SDL_Delay(Uint32 ms)
{
    (void)ms;                       /* the script has all the time in the world */
}

const Uint8 *__wrap_SDL_GetKeyboardState(int *numkeys)
{
    if (numkeys != NULL) {
        *numkeys = SDL_NUM_SCANCODES;
    }
    return g_keys;
}

/*
 * Some window managers (Wayland) make a window fullscreen a moment after it is
 * created: its first size is the placeholder's. The first look at it here shows
 * that, and every later one the real size, so the wait for it to settle is run.
 */
int __wrap_SDL_GetRendererOutputSize(SDL_Renderer *renderer, int *w, int *h);
int __wrap_SDL_GetRendererOutputSize(SDL_Renderer *renderer, int *w, int *h)
{
    if (g_size_calls++ == 0) {
        *w = MIN_SCREEN_W;
        *h = SCREEN_H;
        return 0;
    }
    return __real_SDL_GetRendererOutputSize(renderer, w, h);
}

/* ---- The script ------------------------------------------------------------------------------ */

static const Step *g_steps;
static int g_step_count;
static int g_next_step;
static int g_frame;
static int g_limit;
static int g_overran;
static int g_release_at = -1;       /* a TAP's key goes up at this frame */
static int g_release_key;
static int g_teleport;
static int g_give_money;            /* what a STEP_GIVE_* will put in his pockets or hand, next tick */
static int g_give_cane;
static int g_give_boomerang;
static int g_enter_room;            /* a room to be taken into, plus one (0: none) */
static int g_place_x = -1;          /* where his feet are to be put (-1: nowhere) */
static unsigned g_buttons_seen;
static long g_game_ticks;
static float g_player_x;

#define PADS_MAX 24
static SDL_Joystick *g_pads[PADS_MAX];      /* the controllers the script has plugged in (virtual ones), our own handles */
static int g_pad_devices[PADS_MAX];
static int g_pad_count;
static int g_tap_pad_button = -1;
static int g_tap_pad_release_at = -1;

#define CARRY_LOG_MAX 16
static Carry g_carry_log[CARRY_LOG_MAX];
static int g_carry_count;

void script_set(const Step *steps, int count, int limit)
{
    g_steps = steps;
    g_step_count = count;
    g_next_step = 0;
    g_frame = 0;
    g_limit = limit;
    g_overran = 0;
    g_release_at = -1;
    g_teleport = 0;
    g_give_money = g_give_cane = g_give_boomerang = 0;
    g_enter_room = 0;
    g_place_x = -1;
    g_buttons_seen = 0u;
    g_game_ticks = 0;
    g_tap_pad_button = g_tap_pad_release_at = -1;
    g_pad_count = 0;                        /* (the last game's controllers went with SDL_Quit) */
    g_carry_count = 0;
    g_size_calls = 0;
    memset(g_keys, 0, sizeof g_keys);
}

unsigned script_buttons_seen(void)
{
    return g_buttons_seen;
}

long script_game_ticks(void)
{
    return g_game_ticks;
}

float script_player_x(void)
{
    return g_player_x;
}

int script_pads_open(void)
{
    return gamepad_count();
}

static void pad_plug(int buttons)
{
    if (g_pad_count < PADS_MAX) {
        const int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 4, buttons, 1);
        g_pad_devices[g_pad_count] = device;
        g_pads[g_pad_count++] = SDL_JoystickOpen(device);
    }
}

static void pad_unplug(void)
{
    if (g_pad_count > 0) {
        g_pad_count--;
        SDL_JoystickClose(g_pads[g_pad_count]);
        (void)SDL_JoystickDetachVirtual(g_pad_devices[g_pad_count]);
    }
}

/* The controller plugged in last (the script never presses one that is not there). */
static SDL_Joystick *last_pad(void)
{
    return g_pads[g_pad_count - 1];
}

static void pad_axis(int code)
{
    const int values[] = { -32768, 0, 32767 };
    (void)SDL_JoystickSetVirtualAxis(last_pad(), code / 4, (Sint16)values[code % 4]);
}

int script_frame(void)
{
    return g_frame;
}

int script_overran(void)
{
    return g_overran;
}

static void push_key_event(SDL_Scancode scancode)
{
    SDL_Event event;
    memset(&event, 0, sizeof event);
    event.type = SDL_KEYDOWN;
    event.key.keysym.scancode = scancode;
    event.key.repeat = 0;
    SDL_PushEvent(&event);
}

static void push_quit(void)
{
    SDL_Event event;
    memset(&event, 0, sizeof event);
    event.type = SDL_QUIT;
    SDL_PushEvent(&event);
}

void __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
{
    __real_SDL_RenderPresent(renderer);
    g_frame++;
    if (g_release_at >= 0 && g_frame >= g_release_at) {
        g_keys[g_release_key] = 0;
        g_release_at = -1;
    }
    if (g_tap_pad_release_at >= 0 && g_frame >= g_tap_pad_release_at && g_pad_count > 0) {
        (void)SDL_JoystickSetVirtualButton(last_pad(), g_tap_pad_button, 0);
        g_tap_pad_release_at = -1;
    }
    while (g_next_step < g_step_count && g_steps[g_next_step].frame <= g_frame) {
        const Step *step = &g_steps[g_next_step++];
        switch (step->kind) {
        case STEP_KEY_DOWN:
            g_keys[step->arg] = 1;
            break;
        case STEP_KEY_UP:
            g_keys[step->arg] = 0;
            break;
        case STEP_TAP:
            g_keys[step->arg] = 1;
            g_release_key = step->arg;
            g_release_at = g_frame + 2;
            break;
        case STEP_ESCAPE:
            push_key_event(SDL_SCANCODE_ESCAPE);
            break;
        case STEP_F1:
            push_key_event(SDL_SCANCODE_F1);
            break;
        case STEP_QUIT:
            push_quit();
            break;
        case STEP_KEY_EVENT:
            push_key_event((SDL_Scancode)step->arg);
            break;
        case STEP_STALL:
            g_counter += SDL_GetPerformanceFrequency();
            break;
        case STEP_TELEPORT:
            g_teleport = 1;
            break;
        case STEP_GIVE_MONEY:
            g_give_money += step->arg;
            break;
        case STEP_GIVE_CANE:
            g_give_cane = 1;
            break;
        case STEP_GIVE_BOOMERANG:
            g_give_boomerang = 1;
            break;
        case STEP_ENTER_ROOM:
            g_enter_room = step->arg + 1;
            break;
        case STEP_PLACE:
            g_place_x = step->arg;
            break;
        case STEP_PAD_PLUG:
            pad_plug(step->arg);
            break;
        case STEP_PAD_UNPLUG:
            pad_unplug();
            break;
        case STEP_PAD_DOWN:
            (void)SDL_JoystickSetVirtualButton(last_pad(), step->arg, 1);
            break;
        case STEP_PAD_UP:
            (void)SDL_JoystickSetVirtualButton(last_pad(), step->arg, 0);
            break;
        case STEP_PAD_TAP:
            (void)SDL_JoystickSetVirtualButton(last_pad(), step->arg, 1);
            g_tap_pad_button = step->arg;
            g_tap_pad_release_at = g_frame + 2;
            break;
        case STEP_PAD_AXIS:
            pad_axis(step->arg);
            break;
        case STEP_PAD_HAT:
            (void)SDL_JoystickSetVirtualHat(last_pad(), 0, (Uint8)step->arg);
            break;
        }
    }
    if (g_limit > 0 && g_frame >= g_limit) {
        g_overran = 1;
        push_quit();
    }
}

/* A teleport puts Bernie just before the pole, on the ground: the tick after, he has won. */
void __wrap_game_update(Game *game, const Input *input)
{
    if (g_teleport) {
        g_teleport = 0;
        game->player.body.pos = (Vec2){ game_goal_x(game) + 1.0f - game->player.body.size.x / 2.0f,
                                        (float)(game->goal_row * TILE_SIZE) -
                                        game->player.body.size.y };
        game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    }
    if (g_enter_room > 0) {
        (void)game_enter_room(game, (HouseRoom)(g_enter_room - 1), (Vec2){ 40.0f, 192.0f }, FACING_RIGHT);
        g_enter_room = 0;
    }
    if (g_place_x >= 0) {
        game_place_player(game, (Vec2){ (float)g_place_x, 192.0f }, FACING_RIGHT);
        g_place_x = -1;
    }
    g_buttons_seen |= input->held;
    g_game_ticks++;
    game->money += g_give_money;
    g_give_money = 0;
    if (g_give_cane) {
        g_give_cane = 0;
        player_hold_item(&game->player, STAGE_ITEM_NONE);       /* (his hand is emptied first, as when he picks a thing up) */
        game->player.sword_hits = 3;
    }
    if (g_give_boomerang) {
        g_give_boomerang = 0;
        player_hold_item(&game->player, STAGE_ITEM_BOOMERANG);
        game->player.boomerang.flying = true;       /* in the air as he leaves */
        game->player.boomerang.pos = game->player.body.pos;
    }
    __real_game_update(game, input);
    g_player_x = game->player.body.pos.x;
}

/* ---- What was carried over ----------------------------------------------------------------------- */

void __wrap_carry_apply(Game *game, const Carry *carry);

void __wrap_carry_apply(Game *game, const Carry *carry)
{
    if (carry != NULL && g_carry_count < CARRY_LOG_MAX) {
        g_carry_log[g_carry_count++] = *carry;
    }
    __real_carry_apply(game, carry);
}

int carry_log_count(void)
{
    return g_carry_count;
}

Carry carry_log_at(int index)
{
    return g_carry_log[index];
}

/* ---- The save file ------------------------------------------------------------------------------ */

const char *save_file_path(void)
{
    static char path[1024];
    if (!platform_path_beside_exe(SAVEFILE_NAME, path, sizeof path)) {
        path[0] = '\0';
    }
    return path;
}

void remove_save_file(void)
{
    const char *path = save_file_path();
    if (path[0] != '\0') {
        (void)remove(path);
        char bad[1100];
        (void)snprintf(bad, sizeof bad, "%s.bad", path);
        (void)remove(bad);
    }
}
