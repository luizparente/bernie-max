#include "core/config.h"
#include "test.h"
#include "core/view.h"

static void check_fit(int screen_w, int screen_h, int scale, int width)
{
    const ViewSize view = view_fit(screen_w, screen_h);
    CHECK(view.scale == scale);
    CHECK(view.width == width);
}

static void test_common_displays(void)
{
    check_fit(1920, 1080, 4, 480);   /* full HD, 16:9: fills exactly */
    check_fit(2560, 1440, 6, 426);   /* 1440p: 2 px left over, under a pixel */
    check_fit(3840, 2160, 9, 426);   /* 4K */
    check_fit(1366, 768, 3, 455);    /* common laptop panel */
    check_fit(1280, 800, 3, 426);    /* 16:10 */
    check_fit(1024, 768, 3, 341);    /* 4:3 */
    check_fit(3440, 1440, 6, 573);   /* ultrawide */
}

static void test_never_smaller_than_the_design_screen(void)
{
    check_fit(SCREEN_H, SCREEN_H, 1, MIN_SCREEN_W);     /* tiny and square */
    check_fit(MIN_SCREEN_W, SCREEN_H, 1, MIN_SCREEN_W); /* exactly the design */
    check_fit(100, 100, 1, MIN_SCREEN_W);
    check_fit(0, 0, 1, MIN_SCREEN_W);                   /* nonsense input */
}

static void test_width_is_capped(void)
{
    check_fit(8000, 1000, 4, MAX_SCREEN_W);
}

/* Across many display sizes the picture fills the width without distortion. */
static void test_fills_the_width_with_whole_pixels(void)
{
    for (int h = SCREEN_H; h <= 2400; h += 37) {
        for (int w = MIN_SCREEN_W; w <= 4000; w += 53) {
            const ViewSize view = view_fit(w, h);

            CHECK(view.scale >= 1);
            CHECK(view.width >= MIN_SCREEN_W && view.width <= MAX_SCREEN_W);
            /* Fits the display... */
            CHECK(view.width * view.scale <= w);
            CHECK(SCREEN_H * view.scale <= h);
            /* ...and leaves less than one scaled pixel unused (unless capped). */
            if (view.width < MAX_SCREEN_W) {
                CHECK(w - view.width * view.scale < view.scale);
            }
            /* Never leaves room for a bigger whole scale. */
            CHECK((view.scale + 1) * SCREEN_H > h ||
                  (view.scale + 1) * MIN_SCREEN_W > w);
        }
    }
}

void test_view(void)
{
    test_common_displays();
    test_never_smaller_than_the_design_screen();
    test_width_is_capped();
    test_fills_the_width_with_whole_pixels();
}
