/*
 * game_halls_panels.[ch] - See game_halls_panels.h.
 */
#include "world/game_halls_panels.h"

#include "world/game_thing_blows.h"

static int strike_levers(void *game, Rect box, int dir)
{
    (void)dir;
    Game *g = game;
    const int thrown = portcullises_strike(&g->halls.bars, &g->map, box);
    if (thrown > 0) {
        halls_event(&g->halls, HEV_LEVER, (Vec2){ box.x, box.y });
    }
    return thrown;
}

void game_update_halls_panels(Game *game)
{
    Halls *halls = &game->halls;
    portcullises_update(&halls->bars, &game->map, body_rect(&game->player.body));
    for (int i = 0; i < halls->panel_count; i++) {
        const Portcullis *gate = &halls->bars.items[i];
        const HallsProp *prop = &halls->props.items[halls->panels[i].prop];
        const Vec2 at = { prop->x, prop->y };
        if (gate->events & PORTCULLIS_EVENT_WARN) {
            halls_event(halls, HEV_PANEL_WARN, at);
        }
        if (gate->events & PORTCULLIS_EVENT_SLAM) {
            halls_event(halls, HEV_PANEL_SLAM, at);
        }
        if (gate->events & PORTCULLIS_EVENT_RISE) {
            halls_event(halls, HEV_PANEL_OPEN, at);
        }
    }
    game_strike_things(game, strike_levers, game);
    for (int i = 0; i < halls->panel_count; i++) {
        const Portcullis *gate = &halls->bars.items[i];
        HallsProp *panel = &halls->props.items[halls->panels[i].prop];
        panel->state = gate->state == PORTCULLIS_SHUT ? 0 : (gate->state == PORTCULLIS_WARNING ? 1 : 2);
        panel->age = portcullis_drop(gate);         /* how far across the way it is in the picture: it slides, it never pops */
        panel->anchor = 1.0f;                       /* (in play) */
        halls->props.items[halls->panels[i].lever].state = gate->held ? 1 : 0;
    }
}
