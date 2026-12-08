/*
 * room_playroom_rainbow.c - The rainbow arch painted on the wall above the cubby unit: a half circle of broad pastel bands,
 *   terracotta outside, then mustard, sage, dusty blue and cream, with the wall showing through the middle.
 */
#include <math.h>

#include "render/room_playroom_painters.h"

#define BAND 6                  /* each band's width, in pixels */

void room_playroom_rainbow_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const uint32_t k_band[5] = { ARCH_RED, ARCH_MUSTARD, ARCH_SAGE, ARCH_BLUE, ARCH_CREAM };
    const float cx = (float)pen->w / 2.0f;
    const float cy = (float)pen->h;                                /* the arch stands on the bottom edge */
    const float outer = (float)pen->h;
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const float r = hypotf((float)x + 0.5f - cx, (float)y + 0.5f - cy);
            const int band = (int)((outer - r) / (float)BAND);
            if (r < outer && band < 5) {
                pen_dot(pen, x, y, r > outer - 1.0f ? ARCH_RIM : k_band[band]);
            }
        }
    }
}
