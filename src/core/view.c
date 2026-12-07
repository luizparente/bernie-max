#include "core/view.h"

#include "core/config.h"

ViewSize view_fit(int screen_w, int screen_h)
{
    int scale = screen_h / SCREEN_H;
    if (screen_w / MIN_SCREEN_W < scale) {
        scale = screen_w / MIN_SCREEN_W;
    }
    if (scale < 1) {
        scale = 1;
    }

    int width = screen_w / scale;
    if (width < MIN_SCREEN_W) {
        width = MIN_SCREEN_W;
    }
    if (width > MAX_SCREEN_W) {
        width = MAX_SCREEN_W;
    }
    return (ViewSize){ scale, width };
}
