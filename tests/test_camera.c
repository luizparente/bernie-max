#include "core/camera.h"
#include "test.h"
#include "core/tuning.h"

#define VIEW_W 480
#define WORLD_W 10000

/* Where on screen a world x falls, with the camera as it is. */
static float screen_x(const Camera *camera, float world_x)
{
    return world_x - camera->x;
}

static void test_snap_clamps_at_the_start(void)
{
    Camera camera;
    camera_snap(&camera, 56.0f, VIEW_W, WORLD_W);
    CHECK_NEAR(camera.x, 0.0f, 0.001f);         /* cannot show before x = 0 */
}

static void test_snap_places_target_at_the_right_edge_of_the_zone(void)
{
    Camera camera;
    camera_snap(&camera, 5000.0f, VIEW_W, WORLD_W);
    CHECK_NEAR(screen_x(&camera, 5000.0f), 216.0f, 0.001f);     /* 45% of 480 */
}

static void test_dead_zone_does_not_move_the_camera(void)
{
    Camera camera;
    camera_snap(&camera, 5000.0f, VIEW_W, WORLD_W);
    const float before = camera.x;

    camera_follow(&camera, 5000.0f - 40.0f, VIEW_W, WORLD_W);   /* inside */
    CHECK_NEAR(camera.x, before, 0.001f);
    camera_follow(&camera, 5000.0f - 70.0f, VIEW_W, WORLD_W);   /* 146: inside */
    CHECK_NEAR(camera.x, before, 0.001f);
}

static void test_walking_right_scrolls_and_target_holds_its_place(void)
{
    Camera camera;
    camera_snap(&camera, 3000.0f, VIEW_W, WORLD_W);

    float x = 3000.0f;
    for (; x < 3600.0f; x += 1.7f) {
        camera_follow(&camera, x, VIEW_W, WORLD_W);
        CHECK(screen_x(&camera, x) <= 216.0f + 0.01f);
    }
    CHECK_NEAR(screen_x(&camera, x - 1.7f), 216.0f, 0.01f);   /* held at the edge */
    CHECK(camera.x > 3000.0f - 216.0f);                       /* it did scroll */
}

static void test_walking_left_scrolls_back(void)
{
    Camera camera;
    camera_snap(&camera, 3000.0f, VIEW_W, WORLD_W);

    for (float x = 3000.0f; x > 2400.0f; x -= 1.3f) {
        camera_follow(&camera, x, VIEW_W, WORLD_W);
        CHECK(screen_x(&camera, x) >= 144.0f - 0.01f);          /* 30% of 480 */
    }
}

static void test_clamps_at_the_end_of_the_world(void)
{
    Camera camera;
    camera_snap(&camera, 9990.0f, VIEW_W, WORLD_W);
    CHECK_NEAR(camera.x, (float)(WORLD_W - VIEW_W), 0.001f);
    camera_follow(&camera, 9999.0f, VIEW_W, WORLD_W);
    CHECK_NEAR(camera.x, (float)(WORLD_W - VIEW_W), 0.001f);
}

static void test_narrow_world_is_centred(void)
{
    Camera camera;
    camera_snap(&camera, 100.0f, 480, 256);
    CHECK_NEAR(camera.x, -112.0f, 0.001f);                      /* (480-256)/2 */
    camera_follow(&camera, 200.0f, 480, 256);
    CHECK_NEAR(camera.x, -112.0f, 0.001f);

    camera_snap(&camera, 100.0f, 256, 256);                     /* exact fit */
    CHECK_NEAR(camera.x, 0.0f, 0.001f);
}

static void test_zone_edges_are_whole_pixels(void)
{
    /* A 455px view: 30% and 45% are 136.5 and 204.75; both are floored, so a
     * target at a whole x keeps a whole screen x while the camera tracks it. */
    Camera camera;
    camera_snap(&camera, 3000.0f, 455, WORLD_W);
    for (float x = 3000.0f; x < 3200.0f; x += 1.0f) {
        camera_follow(&camera, x, 455, WORLD_W);
    }
    const float on_screen = screen_x(&camera, 3199.0f);
    CHECK_NEAR(on_screen, 204.0f, 0.001f);
}

void test_camera(void)
{
    test_snap_clamps_at_the_start();
    test_snap_places_target_at_the_right_edge_of_the_zone();
    test_dead_zone_does_not_move_the_camera();
    test_walking_right_scrolls_and_target_holds_its_place();
    test_walking_left_scrolls_back();
    test_clamps_at_the_end_of_the_world();
    test_narrow_world_is_centred();
    test_zone_edges_are_whole_pixels();
}
