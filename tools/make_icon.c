/*
 * make_icon.c - Writes Bernie's icon as a Windows .ico (several sizes in one file), painted by the game's own code (render/draw_icon.c): there is no
 * icon file in the repository. The Windows build runs this and links the result into the executable, so it is the icon Explorer and the taskbar show for
 * the file. Usage: make-icon OUT.ico
 */
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "render/draw_icon.h"

#define SIZE_COUNT 6

static const int k_sizes[SIZE_COUNT] = { 16, 32, 48, 64, 128, 256 };

static void put16(uint8_t *p, unsigned v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
}

static void put32(uint8_t *p, unsigned long v)
{
    put16(p, (unsigned)(v & 0xffff));
    put16(p + 2, (unsigned)((v >> 16) & 0xffff));
}

/* One image as an ICO entry holds it: a BITMAPINFOHEADER (the height doubled for the mask), the pixels bottom row first as BGRA, then an all-zero 1-bit mask (the alpha does the cutting). */
static size_t entry_bytes(int size)
{
    const size_t mask_row = (size_t)((size + 31) / 32) * 4;
    return 40 + (size_t)size * (size_t)size * 4 + mask_row * (size_t)size;
}

static void write_entry(uint8_t *out, SDL_Surface *icon, int size)
{
    memset(out, 0, entry_bytes(size));
    put32(out, 40);
    put32(out + 4, (unsigned long)size);
    put32(out + 8, (unsigned long)size * 2);
    put16(out + 12, 1);
    put16(out + 14, 32);
    put32(out + 20, (unsigned long)size * (unsigned long)size * 4);
    uint8_t *pixels = out + 40;
    for (int y = 0; y < size; y++) {
        const uint32_t *row = (const uint32_t *)((const uint8_t *)icon->pixels + (size_t)y * (size_t)icon->pitch);
        uint8_t *dest = pixels + (size_t)(size - 1 - y) * (size_t)size * 4;
        for (int x = 0; x < size; x++) {
            Uint8 r;
            Uint8 g;
            Uint8 b;
            Uint8 a;
            SDL_GetRGBA(row[x], icon->format, &r, &g, &b, &a);
            dest[x * 4 + 0] = b;
            dest[x * 4 + 1] = g;
            dest[x * 4 + 2] = r;
            dest[x * 4 + 3] = a;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s OUT.ico\n", argv[0]);
        return EXIT_FAILURE;
    }
    size_t total = 6 + 16 * SIZE_COUNT;
    for (int i = 0; i < SIZE_COUNT; i++) {
        total += entry_bytes(k_sizes[i]);
    }
    uint8_t *file = calloc(1, total);
    if (file == NULL) {
        return EXIT_FAILURE;
    }
    put16(file + 2, 1);                     /* an icon, not a cursor */
    put16(file + 4, SIZE_COUNT);
    size_t offset = 6 + 16 * SIZE_COUNT;
    for (int i = 0; i < SIZE_COUNT; i++) {
        SDL_Surface *icon = draw_icon_create(k_sizes[i]);
        if (icon == NULL) {
            free(file);
            return EXIT_FAILURE;
        }
        uint8_t *dir = file + 6 + 16 * i;
        dir[0] = (uint8_t)(k_sizes[i] >= 256 ? 0 : k_sizes[i]);      /* 0 means 256 */
        dir[1] = dir[0];
        put16(dir + 4, 1);
        put16(dir + 6, 32);
        put32(dir + 8, (unsigned long)entry_bytes(k_sizes[i]));
        put32(dir + 12, (unsigned long)offset);
        write_entry(file + offset, icon, k_sizes[i]);
        offset += entry_bytes(k_sizes[i]);
        SDL_FreeSurface(icon);
    }
    FILE *f = fopen(argv[1], "wb");
    const int ok = f != NULL && fwrite(file, 1, total, f) == total;
    if (f != NULL && fclose(f) != 0) {
        free(file);
        return EXIT_FAILURE;
    }
    free(file);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
