#include "platform.h"

#include <stdio.h>

#include "config.h"
#include "input.h"

static SDL_Renderer *create_renderer(SDL_Window *window)
{
    SDL_Renderer *renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL) {
        /* No GPU or vsync: fall back to whatever SDL can offer. */
        renderer = SDL_CreateRenderer(window, -1, 0);
    }
    return renderer;
}

/* How long to wait for the window manager to make the window fullscreen. */
#define FULLSCREEN_TIMEOUT_MS 1500
#define FULLSCREEN_POLL_MS 10
#define FULLSCREEN_STABLE_POLLS 5

/*
 * Fullscreen is granted asynchronously on some platforms (Wayland): right
 * after the window is created its size may still be the one we asked for. Wait
 * until the output size has moved away from that and then stopped changing,
 * so the view is fitted to the real display and not the placeholder window.
 */
static void output_size_when_settled(SDL_Renderer *renderer, int *width,
                                     int *height)
{
    int last_w = 0;
    int last_h = 0;
    int stable = 0;
    bool changed = false;

    SDL_GetRendererOutputSize(renderer, &last_w, &last_h);
    const int initial_w = last_w;
    const int initial_h = last_h;

    for (int waited = 0; waited < FULLSCREEN_TIMEOUT_MS;
         waited += FULLSCREEN_POLL_MS) {
        SDL_PumpEvents();
        int w = 0;
        int h = 0;
        SDL_GetRendererOutputSize(renderer, &w, &h);
        changed = changed || w != initial_w || h != initial_h;
        stable = (w == last_w && h == last_h) ? stable + 1 : 0;
        last_w = w;
        last_h = h;
        if (changed && stable >= FULLSCREEN_STABLE_POLLS) {
            break;
        }
        SDL_Delay(FULLSCREEN_POLL_MS);
    }
    *width = last_w;
    *height = last_h;
}

bool platform_init(Platform *platform)
{
    platform->window = NULL;
    platform->renderer = NULL;
    platform->vsync = false;
    platform->view = (ViewSize){ 1, MIN_SCREEN_W };

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

    platform->window = SDL_CreateWindow(
        GAME_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        MIN_SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (platform->window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        platform_shutdown(platform);
        return false;
    }
    SDL_ShowCursor(SDL_DISABLE);

    platform->renderer = create_renderer(platform->window);
    if (platform->renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        platform_shutdown(platform);
        return false;
    }

    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(platform->renderer, &info) == 0) {
        platform->vsync = (info.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
    }

    int output_w = 0;
    int output_h = 0;
    output_size_when_settled(platform->renderer, &output_w, &output_h);
    platform->view = view_fit(output_w, output_h);
    SDL_RenderSetLogicalSize(platform->renderer, platform->view.width,
                             SCREEN_H);
    SDL_RenderSetIntegerScale(platform->renderer, SDL_TRUE);
    return true;
}

void platform_shutdown(Platform *platform)
{
    if (platform->renderer != NULL) {
        SDL_DestroyRenderer(platform->renderer);
        platform->renderer = NULL;
    }
    if (platform->window != NULL) {
        SDL_DestroyWindow(platform->window);
        platform->window = NULL;
    }
    SDL_Quit();
}

PlatformEvents platform_poll_events(void)
{
    PlatformEvents result = { false, false };
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            result.quit = true;
        } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
            switch (event.key.keysym.scancode) {
            case SDL_SCANCODE_ESCAPE:
                result.quit = true;
                break;
            case SDL_SCANCODE_F1:
                result.toggle_debug = true;
                break;
            default:
                break;
            }
        }
    }
    return result;
}

static bool any_key(const Uint8 *keys, const SDL_Scancode *codes, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (keys[codes[i]]) {
            return true;
        }
    }
    return false;
}

#define ANY_KEY(keys, ...)                                                   \
    any_key((keys), (const SDL_Scancode[]){ __VA_ARGS__ },                   \
            sizeof((const SDL_Scancode[]){ __VA_ARGS__ }) /                  \
                sizeof(SDL_Scancode))

uint32_t platform_read_buttons(void)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    uint32_t held = 0;

    if (ANY_KEY(keys, SDL_SCANCODE_LEFT, SDL_SCANCODE_A)) {
        held |= BUTTON_LEFT;
    }
    if (ANY_KEY(keys, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D)) {
        held |= BUTTON_RIGHT;
    }
    if (ANY_KEY(keys, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) {
        held |= BUTTON_DOWN;
    }
    if (ANY_KEY(keys, SDL_SCANCODE_Z, SDL_SCANCODE_SPACE, SDL_SCANCODE_UP,
                SDL_SCANCODE_W)) {
        held |= BUTTON_JUMP;
    }
    if (ANY_KEY(keys, SDL_SCANCODE_X, SDL_SCANCODE_J)) {
        held |= BUTTON_PUNCH;
    }
    if (ANY_KEY(keys, SDL_SCANCODE_C, SDL_SCANCODE_K)) {
        held |= BUTTON_THROW;
    }
    return held;
}
