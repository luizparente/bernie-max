/*
 * draw_sledge.[ch] - The sledge and its riders (see draw_sledge.h).
 */
#include "render/draw_sledge.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_slide_util.h"
#include "render/draw_hat.h"
#include "render/draw_tuft.h"
#include "render/draw_util.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/sprite_seated.h"
#include "world/game_slide.h"

#define OUTLINE 0x1b2440u
#define WOOD 0xb9783au
#define WOOD_DARK 0x7a4a28u
#define STEEL 0xcdd5e2u
#define RED 0xd8322eu

/* The groups: parts of one group have no outline between them. */
enum { G_SLEDGE };

/* Where the riders sit, in the sledge's own frame (x forward, up from the runners): the hip of each is on the deck, which is 4.8 up, and the boots of the sprite hang one row below it. */
#define BERNIE_HIP_X 3.0f
#define CLAIRE_HIP_X (-11.0f)
#define HIP_UP 5.8f
#define SQUASH_DROP 1.5f

static float g_last_edge;

/* One pixel of the sledge: the red front board, deck, backrest, struts, runners and curls. Its colour, depth (0 front) and group, or -1. */
static int pixel(float x, float up, int *depth, int *group)
{
    *group = G_SLEDGE;
    if (part_in_rect(x, up, 9.0f, 2.2f, 13.4f, 4.8f)) {
        *depth = 12;
        return (int)part_tone_rect(RED, x, up, 9.0f, 2.2f, 13.4f, 4.8f);
    }
    if (part_in_rect(x, up, -14.0f, 2.2f, 14.0f, 4.8f)) {
        *depth = 13;
        return (int)(fmodf(x + 40.0f, 7.0f) < 0.7f ? WOOD_DARK : part_tone_rect(WOOD, x, up, -14.0f, 2.2f, 14.0f, 4.8f));
    }
    if (part_near_stroke(x, up, -14.6f, 4.6f, -13.2f, 11.0f, 0.9f)) {
        *depth = 13;
        return (int)part_tone(WOOD, x, up, -14.0f, 8.0f, 2.0f, 4.0f);
    }
    if ((part_in_rect(x, up, -11.0f, 0.8f, -10.0f, 2.4f) || part_in_rect(x, up, -0.5f, 0.8f, 0.5f, 2.4f) || part_in_rect(x, up, 10.0f, 0.8f, 11.0f, 2.4f))) {
        *depth = 14;
        return (int)WOOD_DARK;
    }
    if (part_near_stroke(x, up, -15.2f, 0.9f, 12.4f, 0.9f, 0.9f) || part_near_stroke(x, up, 12.4f, 0.9f, 17.2f, 4.4f, 0.9f)) {
        *depth = 15;
        return (int)(up > 1.0f ? 0xf4f8ff : x > 12.0f ? STEEL : 0xa9b4c8);
    }
    return -1;
}

float sledge_landing_x(const Game *game)
{
    const Sledge *sledge = &game->slide.sledge;
    if (sledge->mode != SLEDGE_FLIGHT) {
        return sledge->pos.x;
    }
    const float g = slide_gravity() * SLIDE_PX_PER_M;
    float t = sledge->flight_time;
    float x = sledge->pos.x;
    for (int i = 0; i < 240; i++, t += 1.0f / 30.0f) {
        x = sledge->launch_pos.x + sledge->launch_vel.x * t;
        const float y = sledge->launch_pos.y + sledge->launch_vel.y * t + 0.5f * g * t * t;
        if (t > sledge->flight_time + 0.05f && y >= slide_ground_y(game->slide.course, x)) {
            break;
        }
    }
    return x;
}

void draw_sledge_shadow(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time)
{
    const Sledge *sledge = &game->slide.sledge;
    const SlideCourse *course = game->slide.course;
    if (sledge->mode == SLEDGE_GROUND && sledge->squash <= 0.0f) {
        return;
    }
    const float h = clampf(sledge->height / 5.0f, 0.0f, 1.0f);
    const int w = 26 - (int)(10.0f * h);
    const int sx = to_pixel(sledge->pos.x) + view->ox;
    const int sy = to_pixel(slide_ground_y(course, sledge->pos.x)) + view->oy;
    slide_rect_alpha(renderer, 0x2a3f8a, 120 - (int)(50.0f * h), sx - w / 2, sy, w, 2);
    slide_rect_alpha(renderer, 0x2a3f8a, 90 - (int)(40.0f * h), sx - w / 2 + 3, sy + 2, w - 6, 1);
    if (sledge->mode == SLEDGE_FLIGHT) {
        const float lx = sledge_landing_x(game);
        const int mx = to_pixel(lx) + view->ox;
        const int my = to_pixel(slide_ground_y(course, lx)) + view->oy;
        const int pulse = 14 + (int)(2.0f * sinf(time * 14.0f));
        slide_rect_add(renderer, 0xffe27a, 190, mx - pulse / 2, my - 1, pulse, 1);
        slide_rect_add(renderer, 0xffe27a, 190, mx - pulse / 2, my + 1, pulse, 1);
        slide_rect_add(renderer, 0xffe27a, 150, mx - pulse / 2 - 1, my, 1, 1);
        slide_rect_add(renderer, 0xffe27a, 150, mx + pulse / 2, my, 1, 1);
    }
}

bool draw_sledge_touched_edge(void)
{
    return shape_touched_edge();
}

/* A point of the sledge's frame on the screen, the sledge's own pixel (cx, cy) being its origin and `a` its lean. */
static Vec2 on_screen(float x, float up, float a, int cx, int cy)
{
    return (Vec2){ (float)cx + x * cosf(a) + up * sinf(a), (float)cy + x * sinf(a) - up * cosf(a) };
}

/* How each rides: the look of the moment. */
static SeatedLook look_of(const Sledge *sledge, bool blink, bool is_bernie)
{
    if (sledge->hit_time > 0.0f) {
        return SEAT_WINCE;
    }
    if (sledge->mode == SLEDGE_HOP || sledge->mode == SLEDGE_FLIGHT) {
        return SEAT_UP;
    }
    if (is_bernie && sledge->throw_time > 0.0f) {
        return SEAT_THROW;
    }
    if (sledge->speed / 20.0f > 0.9f) {
        return SEAT_YELL;
    }
    return blink ? SEAT_BLINK : SEAT_RIDE;
}

/* The sledge's wood and steel at (cx, cy), leaning `a`: shapes, one inked outline round the whole. */
static void paint_sledge_body(SDL_Renderer *renderer, int cx, int cy, float a)
{
    const float fx_x = cosf(a);
    const float fx_y = sinf(a);
    const float up_x = sinf(a);
    const float up_y = -cosf(a);
    const int radius = SLEDGE_PICTURE_RADIUS;
    shape_begin(radius);
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            const float x = (float)dx * fx_x + (float)dy * fx_y;
            const float up = (float)dx * up_x + (float)dy * up_y;
            int depth = 0;
            int group = 0;
            const int colour = pixel(x, up, &depth, &group);
            if (colour >= 0) {
                shape_set(dx, dy, colour, depth, group);
            }
        }
    }
    shape_end(renderer, cx, cy, OUTLINE, 90);
    g_last_edge = shape_touched_edge() ? 1.0f : 0.0f;
}

/* The riders are the real Bernie and Claire (sprite_seated.c: their own bitmaps, sitting), turned with the sledge about their hips, Claire first: she is behind him. */
static void paint_riders(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int cx, int cy, float a, float hip_up, SeatedLook look_bernie, SeatedLook look_claire, bool claire)
{
    const Vec2 claire_hip = on_screen(CLAIRE_HIP_X, hip_up, a, cx, cy);
    const Vec2 bernie_hip = on_screen(BERNIE_HIP_X, hip_up, a, cx, cy);
    if (claire) {
        draw_sprite(renderer, sheet, sprite_seated(SEATED_CLAIRE, look_claire, a), to_pixel(claire_hip.x) - SEATED_HIP_X, to_pixel(claire_hip.y) - SEATED_HIP_Y, false);
    }
    const int bx = to_pixel(bernie_hip.x) - SEATED_HIP_X;
    const int by = to_pixel(bernie_hip.y) - SEATED_HIP_Y;
    draw_sprite(renderer, sheet, sprite_seated(SEATED_BERNIE, look_bernie, a), bx, by, false);

    if (outfit_hat(&sheet->outfit) != HAT_NONE) {
        draw_hat_seated(renderer, sheet, outfit_hat(&sheet->outfit), look_bernie, a, bx + SEATED_HIP_X, by + SEATED_HIP_Y);
        return;
    }

    /* His cowlick, on his crown (the crown turns with him): the tuft is drawn in a cell whose head is at its (6, 0). */
    const Vec2 crown = on_screen(1.0f, (float)(SEATED_BERNIE_CROWN - (look_bernie == SEAT_UP ? SEATED_UP_SHRUG : 0)), sprite_seated_body_lean(a), to_pixel(bernie_hip.x), to_pixel(bernie_hip.y));        /* (from his hip, turned as he is) */
    BernieAnim standing = fx->bernie;
    standing.frame = PF_IDLE_0;                          /* (the tuft is placed by the head of the pose it is drawn for: this head is the standing one's) */
    draw_tuft(renderer, &standing, false, to_pixel(crown.x) - 13, to_pixel(crown.y));
}

/* Whether the idle animation is on a blink frame. */
static bool blinking(const Fx *fx)
{
    const PlayerFrame frame = fx->bernie.frame;
    return frame == PF_IDLE_BLINK_0 || frame == PF_IDLE_BLINK_1;
}

void draw_sledge_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fx *fx, int cx, int cy, bool riders, bool claire, float speed)
{
    paint_sledge_body(renderer, cx, cy, 0.0f);
    if (riders) {
        const SeatedLook look = speed > SLEDGE_OFF_YELL_SPEED ? SEAT_YELL : (blinking(fx) ? SEAT_BLINK : SEAT_RIDE);
        paint_riders(renderer, sheet, fx, cx, cy, 0.0f, HIP_UP, look, look, claire);
    }
}

void draw_sledge(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, const SlideView *view, float time)
{
    const Sledge *sledge = &game->slide.sledge;
    if (sledge_blinking(sledge) && ((int)(time * 18.0f) & 1) != 0) {
        return;
    }
    const int shake = sledge->hit_time > 0.0f ? (int)(time * 40.0f) % 3 - 1 : 0;       /* the jolt of a blow */
    const int cx = to_pixel(sledge->pos.x) + view->ox + shake;
    const int cy = to_pixel(sledge->pos.y) + view->oy;
    const float a = sledge->tilt;
    paint_sledge_body(renderer, cx, cy, a);
    const bool blink = blinking(fx);
    const float hip_up = HIP_UP - (sledge->squash > 0.0f ? SQUASH_DROP : 0.0f);
    paint_riders(renderer, sheet, fx, cx, cy, a, hip_up, look_of(sledge, blink, true), look_of(sledge, blink, false), true);     /* (she is always on the sledge, as she always was) */

    /* The jolt of a blow: stars wheel round both heads for its first moments. */
    if (sledge->hit_time > SLIDE_HIT_TIME - 0.3f) {
        const Vec2 head = on_screen(BERNIE_HIP_X, hip_up + 12.0f, a, cx, cy);
        for (int i = 0; i < 5; i++) {
            const float ang = time * 9.0f + (float)i * 1.2566f;
            slide_rect_add(renderer, 0xffe27a, 255, to_pixel(head.x) - 6 + (int)(10.0f * cosf(ang)), to_pixel(head.y) - 12 + (int)(3.0f * sinf(ang)), 2, 2);
        }
    }
}
