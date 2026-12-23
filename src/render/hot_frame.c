/*
 * hot_frame.[ch] - Stamping a Hot Springs creature's frame (see hot_frame.h).
 */
#include "render/hot_frame.h"

#include <stddef.h>

void hot_art_draw(SDL_Renderer *renderer, const HotArt *art, const WreckKey *keys, int x, int y, bool flip, uint32_t ink)
{
    if (renderer == NULL || art == NULL || keys == NULL) {
        return;
    }
    const int left = flip ? x - (art->width - 1 - art->ax) : x - art->ax;
    wreck_art_draw_inked(renderer, left, y - art->ay, art->rows, art->height, flip, keys, ink);
}

void hot_frame_stamp(const HotFrame *frame, const WreckKey *keys, int mid_up, int dx, int dy)
{
    if (frame == NULL || keys == NULL) {
        return;
    }
    shape_art_stamp(&frame->art, keys, mid_up, 1, frame->x0 + dx, frame->up - dy, 0.0f, 0, 0);
}
