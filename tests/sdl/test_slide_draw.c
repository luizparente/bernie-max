/*
 * test_slide_draw.c - Glacier Slide painted: the border tests (no obstacle sprite, and no pose of the sledge, puts ink on the edge of the box it is painted in:
 * nothing is cut off), the whole frame in every state that has a branch of its own (the ice block and the snowman breaking, a snowball in the air, powder, a gift box
 * glinting, the speed lines, a flight and its shadow, the finish). (The backdrop's failed builds are in test_draw.c.)
 */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "render/backdrop_slide.h"
#include "render/draw_sledge.h"
#include "render/draw_util.h"
#include "render/draw_slide_avalanche.h"
#include "render/draw_slide_ground.h"
#include "render/draw_slide_scenery.h"
#include "render/sprite_seated.h"
#include "render/draw_slide.h"
#include "render/sprite_slide.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/game_slide.h"
#include "world/game_stage_clear.h"
#include "world/stage.h"

#define BIG_W 480
#define BIG_H 224

typedef struct Big {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    Game game;
    Fx fx;
    bool open;
} Big;

static bool big_open(Big *b, uint32_t seed)
{
    memset(b, 0, sizeof *b);
    b->surface = SDL_CreateRGBSurfaceWithFormat(0, BIG_W, BIG_H, 32, SDL_PIXELFORMAT_ARGB8888);
    b->renderer = b->surface != NULL ? SDL_CreateSoftwareRenderer(b->surface) : NULL;
    if (b->renderer == NULL || !sprites_create(&b->sheet, b->renderer, BIG_W)) {
        return false;
    }
    const StageList stages = stage_list();
    if (!game_init_stage(&b->game, BIG_W, stage_at(&stages, stage_find(&stages, "glacier-slide")), seed)) {
        sprites_destroy(&b->sheet);
        return false;
    }
    fx_init(&b->fx, BIG_W, 1u);
    b->open = true;
    return true;
}

static void big_close(Big *b)
{
    if (b->open) {
        game_free(&b->game);
        sprites_destroy(&b->sheet);
    }
    SDL_DestroyRenderer(b->renderer);
    SDL_FreeSurface(b->surface);
}

/* The sledge on the ground at world x going `speed` m/s, the camera on it. */
static void put(Big *b, float x, float speed)
{
    Slide *slide = &b->game.slide;
    Sledge *sledge = &slide->sledge;
    sledge->pos = (Vec2){ x, slide_ground_y(slide->course, x) };
    sledge->speed = speed;
    sledge->mode = SLEDGE_GROUND;
    sledge->height = 0.0f;
    sledge->tilt = slide_ground_angle(slide->course, x);
    slide->camera.x = x - slide->lead;
    slide->camera.y = sledge->pos.y - (float)SCREEN_H * 0.34f;
}

static uint32_t hash_of(const Big *b)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        h = (h ^ ((const Uint32 *)b->surface->pixels)[i]) * 16777619u;
    }
    return h;
}

static void frame(Big *b)
{
    draw_slide(b->renderer, &b->sheet, &b->game, &b->fx);
}

/* The sprite's outer ring is empty on the left, the right and the top (the bottom row is the foot, standing in the snow), and it has ink inside. */
static void check_sprite_box(SpriteId id, const SpriteDef *def)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, def->w, def->h, 32, SDL_PIXELFORMAT_ARGB8888);
    CHECK(s != NULL);
    if (s == NULL) {
        return;
    }
    SDL_FillRect(s, NULL, 0);
    CHECK(sprites_paint_def(s, (SDL_Rect){ 0, 0, def->w, def->h }, id, def));
    int ink = 0;
    int rim = 0;
    for (int y = 0; y < def->h; y++) {
        for (int x = 0; x < def->w; x++) {
            const bool opaque = (((const Uint32 *)s->pixels)[y * (s->pitch / 4) + x] >> 24) != 0;
            ink += opaque ? 1 : 0;
            rim += opaque && (x == 0 || y == 0 || x == def->w - 1) ? 1 : 0;
        }
    }
    CHECK(ink > 40);
    CHECK(rim == 0);
    SDL_FreeSurface(s);
}

static void test_no_obstacle_is_cut_off_at_the_edge_of_its_sprite(void)
{
    static SpriteDef defs[SPRITE_COUNT];
    memset(defs, 0, sizeof defs);
    slide_sprites_define(defs);
    for (int id = SPRITE_SLIDE_STONE_0; id < SPRITE_SLIDE_SNOWMAN_0 + SLIDE_SNOWMAN_LOOKS * SLIDE_HATS; id++) {
        CHECK(defs[id].w > 0 && defs[id].h > 0);
        check_sprite_box((SpriteId)id, &defs[id]);
    }
}

static void test_no_pose_of_the_sledge_touches_the_edge_of_its_box(void)
{
    Big b;
    CHECK(big_open(&b, 4u));
    if (!b.open) {
        big_close(&b);
        return;
    }
    const SlideView view = { .ox = 0, .oy = 0, .w = BIG_W };
    Sledge *s = &b.game.slide.sledge;
    for (int pose = 0; pose < 16; pose++) {
        put(&b, b.game.slide.course->start_x + 200.0f, pose & 1 ? 19.0f : 8.0f);
        s->squash = pose % 4 == 0 ? 0.2f : 0.0f;
        s->throw_time = pose % 4 == 1 ? 0.2f : 0.0f;
        s->hit_time = pose % 4 == 2 ? 0.3f : 0.0f;
        s->mode = pose % 8 == 3 ? SLEDGE_HOP : pose % 8 == 5 ? SLEDGE_FLIGHT : SLEDGE_GROUND;
        s->tilt = pose % 8 >= 6 ? 0.55f : pose % 8 == 5 ? -0.3f : 0.2f;
        SlideView at = view;
        at.ox = BIG_W / 2 - (int)s->pos.x;
        at.oy = BIG_H / 2 - (int)s->pos.y;
        draw_sledge(b.renderer, &b.sheet, &b.game, &b.fx, &at, 0.1f * (float)pose + 0.3f);
        CHECK(!draw_sledge_touched_edge());
    }
    big_close(&b);
}

/* The rider sprites: nothing painted on the outer ring of the box (so no tilt cuts a rider off), ink inside, and the ones that must differ do. */
static void test_no_rider_is_cut_off_and_each_look_is_its_own(void)
{
    static SpriteDef defs[SPRITE_COUNT];
    memset(defs, 0, sizeof defs);
    seated_sprites_define(defs);
    for (int id = SPRITE_SEATED_0; id < SPRITE_SEATED_0 + SEATED_RIDERS * SEATED_LOOKS * SEATED_TILTS; id++) {
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, SEATED_GRID, SEATED_GRID, 32, SDL_PIXELFORMAT_ARGB8888);
        CHECK(s != NULL);
        if (s == NULL) {
            return;
        }
        SDL_FillRect(s, NULL, 0);
        CHECK(sprites_paint_def(s, (SDL_Rect){ 0, 0, SEATED_GRID, SEATED_GRID }, (SpriteId)id, &defs[id]));
        int ink = 0;
        int ring = 0;
        for (int y = 0; y < SEATED_GRID; y++) {
            for (int x = 0; x < SEATED_GRID; x++) {
                const bool opaque = (((const Uint32 *)s->pixels)[y * (s->pitch / 4) + x] >> 24) != 0;
                ink += opaque ? 1 : 0;
                ring += opaque && (x == 0 || y == 0 || x == SEATED_GRID - 1 || y == SEATED_GRID - 1) ? 1 : 0;
            }
        }
        CHECK(ink > 150);
        CHECK(ring == 0);
        SDL_FreeSurface(s);
    }
    /* The tilt picks the nearest step and never leaves the table. */
    CHECK(sprite_seated(SEATED_BERNIE, SEAT_RIDE, -3.0f) == SPRITE_SEATED_0 + (int)SEAT_RIDE * SEATED_TILTS);
    CHECK(sprite_seated(SEATED_CLAIRE, SEAT_WINCE, 3.0f) == SPRITE_SEATED_0 + (SEATED_LOOKS + (int)SEAT_WINCE) * SEATED_TILTS + SEATED_TILTS - 1);
    CHECK(sprite_seated(SEATED_BERNIE, SEAT_RIDE, 0.0f) != sprite_seated(SEATED_BERNIE, SEAT_RIDE, 0.5f));
    /* The body sits up: it leans a share of the legs' turn, in steps, never past the limit, and not at all on the level. */
    const float limit = (float)SLIDE_RIDER_LEAN_MAX_DEG * 3.14159265f / 180.0f;
    CHECK(sprite_seated_body_lean(0.0f) == 0.0f);
    for (float tilt = -1.0f; tilt <= 1.2f; tilt += 0.05f) {
        const float lean = sprite_seated_body_lean(tilt);
        CHECK(fabsf(lean) <= limit + 0.001f);
        CHECK(fabsf(lean) <= fabsf(tilt) * SLIDE_RIDER_LEAN + 0.06f);
        CHECK(lean * tilt >= 0.0f);
    }
    CHECK(sprite_seated_body_lean(1.0f) > 0.15f && sprite_seated_body_lean(-0.7f) < -0.15f);
    /* A body that only leans keeps the standing sprite's pixels: Bernie level, the eye's white glint is there (it was lost when the body was turned). */
    {
        SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, SEATED_GRID, SEATED_GRID, 32, SDL_PIXELFORMAT_ARGB8888);
        CHECK(surf != NULL);
        if (surf != NULL) {
            SDL_FillRect(surf, NULL, 0);
            const SpriteId id = sprite_seated(SEATED_BERNIE, SEAT_RIDE, 0.35f);
            CHECK(sprites_paint_def(surf, (SDL_Rect){ 0, 0, SEATED_GRID, SEATED_GRID }, id, &defs[id]));
            int white = 0;
            for (int i = 0; i < SEATED_GRID * SEATED_GRID; i++) {
                const Uint32 px = ((const Uint32 *)surf->pixels)[i];
                white += (px >> 24) != 0 && (px & 0xffffffu) == 0xffffffu ? 1 : 0;
            }
            CHECK(white >= 1);
            SDL_FreeSurface(surf);
        }
    }
    for (int look = 1; look < SEATED_LOOKS; look++) {
        CHECK(sprite_seated(SEATED_BERNIE, (SeatedLook)look, 0.2f) != sprite_seated(SEATED_BERNIE, SEAT_RIDE, 0.2f));
        CHECK(sprite_seated(SEATED_CLAIRE, (SeatedLook)look, 0.2f) != sprite_seated(SEATED_BERNIE, (SeatedLook)look, 0.2f));
    }
}

/* The user's second complaint (2026-12-19): "the snow piles in the background don't fill up the background all the way down, so there's this gigantic hole that the player can see through".
 * Paint the far hillside, its pines and the run alone on magenta, at positions all along the course, and ask every column: below the hillside's top edge, is there anything see-through? */
static void test_no_hole_in_the_snow_anywhere_along_the_course(void)
{
    for (uint32_t seed = 1u; seed <= 3u; seed++) {
        Big b;
        CHECK(big_open(&b, seed));
        if (!b.open) {
            big_close(&b);
            return;
        }
        const SlideCourse *course = b.game.slide.course;
        int holes = 0;
        int columns = 0;
        for (float cam = course->start_x - 300.0f; cam < course->end_x + 300.0f; cam += 37.0f) {
            const float mid = cam + (float)BIG_W * 0.5f;
            const SlideView view = { .ox = -(int)cam, .oy = -(int)(slide_run_line_y(course, mid) - (float)SCREEN_H * 0.34f), .w = BIG_W };
            SDL_FillRect(b.surface, NULL, 0xffff00ffu);
            draw_slide_hillside(b.renderer, course, &view);
            draw_slide_hillside_props(b.renderer, &b.sheet, course, &view);
            draw_slide_ground(b.renderer, course, &view, 0.0f);
            SDL_RenderPresent(b.renderer);
            for (int sx = 0; sx < BIG_W; sx++) {
                const float x = (float)(sx - view.ox);
                const int top = to_pixel(slide_run_line_y(course, x)) + view.oy - to_pixel(slide_hillside_height(x));
                for (int y = top < 0 ? 0 : top; y < BIG_H; y++) {
                    holes += ((const Uint32 *)b.surface->pixels)[y * (b.surface->pitch / 4) + sx] == 0xffff00ffu ? 1 : 0;
                }
                columns++;
            }
        }
        CHECK(columns > 2000);
        CHECK(holes == 0);
        big_close(&b);
    }
}

static void test_where_a_flight_will_land(void)
{
    Big b;
    CHECK(big_open(&b, 4u));
    if (!b.open) {
        big_close(&b);
        return;
    }
    const SlideCourse *course = b.game.slide.course;
    const SlideRamp *ramp = &course->ramps[0];
    put(&b, ramp->lip_x - 100.0f, ramp->v_design);
    CHECK(sledge_landing_x(&b.game) == b.game.slide.sledge.pos.x);                  /* on the ground: where it is */
    for (int i = 0; i < 400 && b.game.slide.sledge.mode != SLEDGE_FLIGHT; i++) {
        Input input = { 0 };
        game_update(&b.game, &input);
    }
    CHECK(b.game.slide.sledge.mode == SLEDGE_FLIGHT);
    const float x = sledge_landing_x(&b.game);
    CHECK(x > ramp->lip_x + 100.0f && x < ramp->end_x);                             /* beyond the lip, in the catch slope's reach */
    b.game.slide.sledge.launch_vel = (Vec2){ 100.0f, -4000.0f };                    /* a flight that never comes down within the search: its last guess */
    CHECK(sledge_landing_x(&b.game) > b.game.slide.sledge.launch_pos.x);
    big_close(&b);
}

static void test_the_frame_in_the_states_that_have_a_branch_of_their_own(void)
{
    Big b;
    CHECK(big_open(&b, 5u));
    if (!b.open) {
        big_close(&b);
        return;
    }
    SlideCourse *course = b.game.slide.course;

    /* An ice block and a snowman ahead, breaking: each age paints something different. */
    int ice = -1;
    int man = -1;
    for (int i = 0; i < course->obstacle_count; i++) {
        ice = ice < 0 && course->obstacles[i].kind == OBSTACLE_ICE ? i : ice;
        man = man < 0 && course->obstacles[i].kind == OBSTACLE_SNOWMAN ? i : man;
    }
    CHECK(ice >= 0 && man >= 0);
    put(&b, course->obstacles[ice].x - 60.0f, 14.0f);
    frame(&b);
    const uint32_t standing = hash_of(&b);
    static const float k_ages[] = { 0.03f, 0.2f, 0.5f, 0.9f };
    uint32_t last = standing;
    for (int k = 0; k < 4; k++) {
        course->obstacles[ice].state = OBSTACLE_BROKEN;
        course->obstacles[ice].age = k_ages[k];
        frame(&b);
        CHECK(hash_of(&b) != last);
        last = hash_of(&b);
    }
    put(&b, course->obstacles[man].x - 60.0f, 14.0f);
    for (int k = 0; k < 4; k++) {
        course->obstacles[man].state = OBSTACLE_BROKEN;
        course->obstacles[man].age = k_ages[k];
        frame(&b);
    }

    /* A snowball in the air. */
    put(&b, course->start_x + 600.0f, 12.0f);
    frame(&b);
    const uint32_t without = hash_of(&b);
    b.game.slide.balls[0] = (SlideBall){ true, b.game.slide.sledge.pos.x + 40.0f, 20.0f, 1.0f, 0.0f, 0.0f };
    frame(&b);
    CHECK(hash_of(&b) != without);
    b.game.slide.balls[0].active = false;

    /* Powder underfoot and ice underfoot. */
    for (int surface = SURFACE_ICE; surface <= SURFACE_POWDER; surface++) {
        for (int i = 0; i < course->samples; i++) {
            course->surface[i] = (uint8_t)surface;
        }
        frame(&b);
    }

    /* A gift box in view, glinting at some moment, and the speed lines at many moments (some fall across the sledge, which they skip). */
    int gift = -1;
    for (int i = 0; i < course->coin_count && gift < 0; i++) {
        gift = course->coins[i].kind == COIN_GIFT ? i : gift;
    }
    CHECK(gift >= 0);
    put(&b, course->coins[gift].x - 40.0f, 21.0f);
    uint32_t hashes[2] = { 0, 0 };
    int distinct = 0;
    for (int t = 0; t < 120; t++) {
        b.fx.time = 0.11f * (float)t;
        frame(&b);
        const uint32_t h = hash_of(&b);
        distinct += h != hashes[0] && h != hashes[1] ? 1 : 0;
        hashes[t & 1] = h;
    }
    CHECK(distinct > 100);

    /* Over the finish line, the stage cleared, the camera holding. */
    put(&b, course->finish_x - 40.0f, 22.0f);
    game_finish_stage(&b.game);
    b.game.slide.sledge.pos.x = course->finish_x + 100.0f;
    frame(&b);
    big_close(&b);
}

/* The user's third round (2026-12-19): "the transition is just one straight vertical line". Snow on the left and a chute on the right, painted alone on magenta: the ice's edge must lean away from the
 * surface (further left the deeper it goes), and be broken up by a dither (a row across it changes colour more than once). */
static bool is_ice_pixel(Uint32 px)
{
    return px != 0xffff00ffu && (int)((px >> 8) & 0xffu) - (int)((px >> 16) & 0xffu) >= 0x30;
}

/* The first x of ice in the row, from the left (-1: none). */
static int ice_edge_at(const Big *b, int y)
{
    for (int x = 0; x < BIG_W; x++) {
        if (is_ice_pixel(((const Uint32 *)b->surface->pixels)[y * (b->surface->pitch / 4) + x])) {
            return x;
        }
    }
    return -1;
}

static void test_the_ground_changes_slowly_from_snow_to_ice(void)
{
    Big b;
    CHECK(big_open(&b, 5u));
    if (!b.open) {
        big_close(&b);
        return;
    }
    SlideCourse *course = b.game.slide.course;
    /* A stretch of the real course where plain snow lies 300 px either side (no crevasse's blue in the window). */
    float mid = course->start_x + 200.0f;
    for (; mid < course->end_x; mid += 20.0f) {
        bool plain = true;
        for (float x = mid - 300.0f; x <= mid + 300.0f; x += 4.0f) {
            plain = plain && slide_ground_surface(course, x) == SURFACE_SNOW;
        }
        if (plain) {
            break;
        }
    }
    CHECK(mid < course->end_x);
    const int split = (int)(mid / SLIDE_STEP_PX);
    for (int i = 0; i < course->samples; i++) {
        course->surface[i] = (uint8_t)(i < split ? SURFACE_SNOW : SURFACE_CHUTE);
    }
    const SlideView view = { .ox = -(int)(mid - (float)BIG_W * 0.5f), .oy = -(int)(slide_ground_y(course, mid) - (float)SCREEN_H * 0.2f), .w = BIG_W };
    SDL_FillRect(b.surface, NULL, 0xffff00ffu);
    draw_slide_ground(b.renderer, course, &view, 0.0f);
    SDL_RenderPresent(b.renderer);
    const int top = to_pixel(slide_ground_y(course, mid)) + view.oy;
    const int shallow = ice_edge_at(&b, top + 8);
    const int deep = ice_edge_at(&b, top + 120);
    CHECK(shallow >= 0 && deep >= 0);
    CHECK(deep < shallow - 40);                                                     /* the ice runs out under the snow: a slant, not a wall */
    int changes = 0;
    for (int x = deep - 30; x < deep + 30 && x + 1 < BIG_W; x++) {
        const Uint32 *row = (const Uint32 *)b.surface->pixels + (top + 120) * (b.surface->pitch / 4);
        changes += is_ice_pixel(row[x]) != is_ice_pixel(row[x + 1]) ? 1 : 0;
    }
    CHECK(changes > 4);                                                             /* the two grounds are mixed through a dither across the seam */
    big_close(&b);
}

/* The avalanche is a cloud, not curtains: nothing on the screen while its head is far off; its head leans in first; it covers more as it comes; once its front has passed the camera it covers the screen. */
static int cloud_pixels(Big *b, float front_behind, float dust)
{
    Slide *slide = &b->game.slide;
    slide->avalanche_on = true;
    slide->avalanche_dust = dust;
    slide->avalanche_front = slide->sledge.pos.x - front_behind;
    SDL_FillRect(b->surface, NULL, 0xffff00ffu);
    const SlideView view = { .ox = -(int)slide->camera.x, .oy = -(int)slide->camera.y, .w = BIG_W };
    draw_slide_avalanche(b->renderer, &b->game, &view, 1.0f);
    SDL_RenderPresent(b->renderer);
    int n = 0;
    for (int i = 0; i < BIG_W * BIG_H; i++) {
        n += ((const Uint32 *)b->surface->pixels)[i] != 0xffff00ffu ? 1 : 0;
    }
    return n;
}

static void test_the_avalanche_is_a_cloud_that_builds_and_rolls_in(void)
{
    Big b;
    CHECK(big_open(&b, 5u));
    if (!b.open) {
        big_close(&b);
        return;
    }
    const SlideCourse *course = b.game.slide.course;
    put(&b, course->avalanche_x + 0.5f * (course->finish_x - course->avalanche_x), 18.0f);
    b.game.slide.avalanche_on = false;
    CHECK(cloud_pixels(&b, 900.0f, 0.5f) == 0);                                     /* off: nothing */
    b.game.slide.avalanche_on = true;
    CHECK(cloud_pixels(&b, 2000.0f, 0.0f) == 0);                                    /* far behind: nothing yet */
    CHECK(cloud_pixels(&b, 260.0f, 0.0f) == 0);                                     /* its head not yet over the screen's edge */
    const int rumble = cloud_pixels(&b, 100.0f, 0.0f);
    const int young = cloud_pixels(&b, 20.0f, 0.0f);
    CHECK(rumble > 200);                                                            /* the head leans into the corner first */
    const int closer = cloud_pixels(&b, 20.0f, 1.0f);
    CHECK(closer != young);                                                         /* the rumble changes it (taller, its head less far ahead) */
    CHECK(young > rumble);                                                          /* and covers more of the screen as it comes */
    const int over = cloud_pixels(&b, -150.0f, 1.0f);
    CHECK(over > closer);
    CHECK(over > BIG_W * BIG_H / 3);                                                /* past the camera: the cloud is all round him */
    /* The rumble's haze is drawn only while there is dust. */
    SDL_FillRect(b.surface, NULL, 0xffff00ffu);
    const SlideView view = { .ox = -(int)b.game.slide.camera.x, .oy = -(int)b.game.slide.camera.y, .w = BIG_W };
    b.game.slide.avalanche_dust = 0.0f;
    draw_slide_haze(b.renderer, &b.game, &view);
    SDL_RenderPresent(b.renderer);
    CHECK(((const Uint32 *)b.surface->pixels)[100] == 0xffff00ffu);
    b.game.slide.avalanche_dust = 1.0f;
    draw_slide_haze(b.renderer, &b.game, &view);
    SDL_RenderPresent(b.renderer);
    CHECK(((const Uint32 *)b.surface->pixels)[100] != 0xffff00ffu);
    big_close(&b);
}

void test_the_slide_drawn(void)
{
    test_no_obstacle_is_cut_off_at_the_edge_of_its_sprite();
    test_no_pose_of_the_sledge_touches_the_edge_of_its_box();
    test_no_rider_is_cut_off_and_each_look_is_its_own();
    test_no_hole_in_the_snow_anywhere_along_the_course();
    test_the_ground_changes_slowly_from_snow_to_ice();
    test_the_avalanche_is_a_cloud_that_builds_and_rolls_in();
    test_where_a_flight_will_land();
    test_the_frame_in_the_states_that_have_a_branch_of_their_own();
}
