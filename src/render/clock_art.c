/*
 * clock_art.[ch] - The Clocktower's composed art into the shape canvas (see clock_art.h).
 */
#include "render/clock_art.h"

#include <stddef.h>

#include "render/shape_canvas.h"

void clock_art_stamp(const ClockFrame *frame, const WreckKey *keys, int mid, int up, int mid_up, int dir)
{
    if (frame == NULL || keys == NULL) {
        return;
    }
    for (int i = 0; i < frame->count; i++) {
        const ClockLayer *layer = &frame->layers[i];
        shape_art_stamp(&layer->art, keys, mid_up, dir, layer->x - mid, up - layer->y, 0.0f, frame->count - 1 - i, i);
    }
    const int r = frame->joint_r;
    for (int dy = -r; r > 0 && dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) {                                    /* the front layer's root: its line stays open there */
                const int ahead = frame->joint_x + dx - mid;
                shape_joint(dir > 0 ? ahead : -ahead - 1, mid_up - (up - (frame->joint_y + dy)), frame->count - 1);
            }
        }
    }
}

void clock_art_draw(SDL_Renderer *renderer, const ClockFrame *frame, const WreckKey *keys, int mid, int up, int sx, int floor_y)
{
    const int mid_up = up / 2;
    int radius = mid_up + 3;                                    /* the card's height, and as wide as its widest layer needs */
    for (int i = 0; frame != NULL && i < frame->count; i++) {
        const ClockLayer *layer = &frame->layers[i];
        const int left = mid - layer->x + 2;
        const int right = layer->x + layer->art.width - mid + 2;
        radius = left > radius ? left : radius;
        radius = right > radius ? right : radius;
    }
    shape_begin(radius);
    clock_art_stamp(frame, keys, mid, up, mid_up, 1);
    shape_end(renderer, sx, floor_y - mid_up, CLOCK_INK, CLOCK_RIM);
}
