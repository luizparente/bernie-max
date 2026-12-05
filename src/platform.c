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

bool platform_init(Platform *platform, int scale)
{
    platform->window = NULL;
    platform->renderer = NULL;
    platform->vsync = false;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

    platform->window = SDL_CreateWindow(
        GAME_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W * scale, SCREEN_H * scale, SDL_WINDOW_RESIZABLE);
    if (platform->window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        platform_shutdown(platform);
        return false;
    }
    SDL_SetWindowMinimumSize(platform->window, SCREEN_W, SCREEN_H);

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

    SDL_RenderSetLogicalSize(platform->renderer, SCREEN_W, SCREEN_H);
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
    PlatformEvents result = { false, false, false };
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
            case SDL_SCANCODE_F11:
                result.toggle_fullscreen = true;
                break;
            default:
                break;
            }
        }
    }
    return result;
}

void platform_toggle_fullscreen(Platform *platform)
{
    const Uint32 flags = SDL_GetWindowFlags(platform->window);
    const bool is_fullscreen = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(platform->window,
                            is_fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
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
