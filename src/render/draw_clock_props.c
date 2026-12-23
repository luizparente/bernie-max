/*
 * draw_clock_props.[ch] - The tower's still things (see draw_clock_props.h).
 */
#include "render/draw_clock_props.h"

#include "core/config.h"
#include "core/tuning.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/clock_prop_art.h"

#define HALF_WIDEST  42
#define KEY_RATE     4.0f
#define SWING_RATE   1.8f
#define COIN_RATE    7.0f

static const ClockFrame *frame_of(const ClockProp *prop, float time)
{
    static const int k_swing[4] = { 0, 1, 0, 2 };
    switch (prop->kind) {
    case CPROP_SPRING: return &art_prop_spring;
    case CPROP_SCREWS: return &art_prop_screws;
    case CPROP_SPROCKET: return &art_prop_sprocket;
    case CPROP_OILCAN: return &art_prop_oilcan;
    case CPROP_WRENCH: return &art_prop_wrench;
    case CPROP_HAMMER: return &art_prop_hammer;
    case CPROP_SPARE_HAND: return &art_prop_hand;
    case CPROP_VALVE: return &art_prop_valve;
    case CPROP_LEVER: return &art_prop_lever[prop->state != 0 ? 1 : 0];
    case CPROP_WINDKEY: return &art_prop_key[prop->state != 0 ? (int)(time * KEY_RATE) % 4 : 0];       /* wound: it turns */
    case CPROP_TUBE: return &art_prop_tube;
    case CPROP_PANEL: return &art_prop_panel;
    case CPROP_BELL: return &art_prop_bell[prop->state != 0 ? k_swing[(int)(time * SWING_RATE * 2.0f) % 4] : 0];
    case CPROP_COIN: return &art_prop_coin[(int)(time * COIN_RATE) % 4];
    default: return &art_prop_cogs;
    }
}

void draw_clock_prop_at(SDL_Renderer *renderer, const ClockProp *prop, int sx, int floor_y, float time)
{
    const ClockFrame *frame = frame_of(prop, time);
    int left = 1000;
    int right = 0;
    int bottom = 0;
    for (int i = 0; i < frame->count; i++) {                    /* stand it by its own pixels: the middle of its width on sx, its lowest row on the floor */
        const ClockLayer *layer = &frame->layers[i];
        left = layer->x < left ? layer->x : left;
        right = layer->x + layer->art.width > right ? layer->x + layer->art.width : right;
        bottom = layer->y + layer->art.height > bottom ? layer->y + layer->art.height : bottom;
    }
    clock_art_draw(renderer, frame, k_clock_prop_keys, (left + right) / 2, bottom, sx, floor_y);
}

/*
 * A brass panel: as it stands while its doorway is shut, drawn up into the roof (cut off at its underside) while it opens, gone once open.
 */
static void draw_panel(SDL_Renderer *renderer, const Game *game, const ClockProp *prop, int sx, float time)
{
    const ClockPanelField *panels = &game->clocktower.panels;
    int floor_y = to_pixel(prop->floor_y);
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        const ClockPanel *panel = &panels->items[i];
        const Rect door = clock_panel_rect(panel);
        if (!panel->active || prop->x < door.x || prop->x > door.x + door.w) {
            continue;
        }
        if (panel->state == CPANEL_OPEN) {
            return;
        }
        if (panel->state == CPANEL_SLIDING) {
            const SDL_Rect doorway = { sx - HALF_WIDEST, to_pixel(door.y), 2 * HALF_WIDEST, to_pixel(door.h) };
            SDL_RenderSetClipRect(renderer, &doorway);
            floor_y -= (int)(panel->timer / CLOCK_PANEL_SLIDE_TIME * door.h);
            draw_clock_prop_at(renderer, prop, sx, floor_y, time);
            SDL_RenderSetClipRect(renderer, NULL);
            return;
        }
    }
    draw_clock_prop_at(renderer, prop, sx, floor_y, time);
}

void draw_clock_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_CLOCK_PROPS; i++) {
        const ClockProp *prop = &game->clocktower.props.items[i];
        const int sx = origin_x + to_pixel(prop->x);
        if (!prop->active || sx <= -HALF_WIDEST || sx >= view_w + HALF_WIDEST) {
            continue;
        }
        if (prop->kind == CPROP_PANEL) {
            draw_panel(renderer, game, prop, sx, time);
        } else {
            draw_clock_prop_at(renderer, prop, sx, to_pixel(prop->floor_y), time);
        }
    }
}
