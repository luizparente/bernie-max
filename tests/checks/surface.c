/*
 * surface.c - See surface.h.
 */
#include <stdio.h>
#include <string.h>

#include "core/config.h"
#include "surface.h"

#define GROUND_A 0xff00ffu
#define GROUND_B 0x00ff00u

bool shot_open(Shot *shot)
{
    memset(shot, 0, sizeof *shot);
    shot->surface = SDL_CreateRGBSurfaceWithFormat(0, SHOT_W, SHOT_H, 32, SDL_PIXELFORMAT_ARGB8888);
    shot->renderer = shot->surface != NULL ? SDL_CreateSoftwareRenderer(shot->surface) : NULL;
    return shot->renderer != NULL && sprites_create(&shot->sheet, shot->renderer, SHOT_W);
}

void shot_close(Shot *shot)
{
    sprites_destroy(&shot->sheet);
    SDL_DestroyRenderer(shot->renderer);
    SDL_FreeSurface(shot->surface);
}

static void paint_over(Shot *shot, uint32_t ground, PaintFn paint, const void *context, uint32_t *out)
{
    SDL_SetRenderDrawBlendMode(shot->renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(shot->renderer, (Uint8)(ground >> 16), (Uint8)(ground >> 8), (Uint8)ground, 255);
    SDL_RenderClear(shot->renderer);
    paint(shot, context);
    SDL_RenderFlush(shot->renderer);
    for (int y = 0; y < SHOT_H; y++) {
        const uint8_t *row = (const uint8_t *)shot->surface->pixels + y * shot->surface->pitch;
        memcpy(out + y * SHOT_W, row, SHOT_W * sizeof *out);
    }
}

void shot_mask(Shot *shot, PaintFn paint, const void *context, Mask *mask)
{
    static uint32_t other[SHOT_W * SHOT_H];
    paint_over(shot, GROUND_A, paint, context, mask->rgb);
    paint_over(shot, GROUND_B, paint, context, other);
    for (int i = 0; i < SHOT_W * SHOT_H; i++) {
        mask->on[i] = (mask->rgb[i] & 0xffffffu) == (other[i] & 0xffffffu);
        const int red = (int)((mask->rgb[i] >> 16) & 0xffu) - (int)((other[i] >> 16) & 0xffu);        /* the grounds are full red and none */
        mask->through[i] = (uint8_t)(red < 0 ? 0 : red);
        mask->paint[i] = (other[i] & 0xff00ffu) | (mask->rgb[i] & 0x00ff00u);      /* each channel from the ground that had none of it */
    }
}

bool mask_empty(const Mask *mask)
{
    for (int i = 0; i < SHOT_W * SHOT_H; i++) {
        if (mask->on[i]) {
            return false;
        }
    }
    return true;
}

SDL_Rect mask_bounds(const Mask *mask)
{
    int left = SHOT_W, right = -1, top = SHOT_H, bottom = -1;
    for (int y = 0; y < SHOT_H; y++) {
        for (int x = 0; x < SHOT_W; x++) {
            if (mask->on[y * SHOT_W + x]) {
                left = x < left ? x : left;
                right = x > right ? x : right;
                top = y < top ? y : top;
                bottom = y > bottom ? y : bottom;
            }
        }
    }
    return (SDL_Rect){ left, top, right - left + 1, bottom - top + 1 };
}

/* Labels every piece; returns the label of the biggest and counts all painted pixels. */
static int label_pieces(const Mask *mask, int *labels, int *biggest_size, int *painted)
{
    static int stack[SHOT_W * SHOT_H];
    int label = 0, biggest = 0;
    *biggest_size = 0;
    *painted = 0;
    memset(labels, 0, SHOT_W * SHOT_H * sizeof *labels);
    for (int start = 0; start < SHOT_W * SHOT_H; start++) {
        if (!mask->on[start] || labels[start] != 0) {
            continue;
        }
        label++;
        int top = 0, size = 0;
        stack[top++] = start;
        labels[start] = label;
        while (top > 0) {
            const int at = stack[--top];
            size++;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    const int x = at % SHOT_W + dx, y = at / SHOT_W + dy;
                    if (x < 0 || y < 0 || x >= SHOT_W || y >= SHOT_H) {
                        continue;
                    }
                    const int next = y * SHOT_W + x;
                    if (mask->on[next] && labels[next] == 0) {
                        labels[next] = label;
                        stack[top++] = next;
                    }
                }
            }
        }
        *painted += size;
        if (size > *biggest_size) {
            *biggest_size = size;
            biggest = label;
        }
    }
    return biggest;
}

int mask_stray(const Mask *mask)
{
    static int labels[SHOT_W * SHOT_H];
    int biggest_size, painted;
    (void)label_pieces(mask, labels, &biggest_size, &painted);
    return painted - biggest_size;
}

void mask_save(const Mask *mask, const char *name)
{
    static int labels[SHOT_W * SHOT_H];
    static uint32_t pixels[SHOT_W * SHOT_H];
    int biggest_size, painted;
    const int biggest = label_pieces(mask, labels, &biggest_size, &painted);
    for (int i = 0; i < SHOT_W * SHOT_H; i++) {
        pixels[i] = !mask->on[i] ? 0xff303848u : (labels[i] == biggest ? mask->rgb[i] | 0xff000000u : 0xffffff00u);
    }
    char path[160];
    snprintf(path, sizeof path, "build/checks/%s.bmp", name);
    for (char *c = path; *c != '\0'; c++) {
        if (*c == ':') {
            *c = '_';
        }
    }
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels, SHOT_W, SHOT_H, 32, SHOT_W * 4, SDL_PIXELFORMAT_ARGB8888);
    if (surface != NULL) {
        (void)SDL_SaveBMP(surface, path);
        SDL_FreeSurface(surface);
    }
}
