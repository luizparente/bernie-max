#include "render/draw_map_caption.h"

#include <math.h>
#include <stdio.h>

#include "render/menu_style.h"
#include "render/text.h"
#include "world/progress.h"
#include "world/stage.h"

enum {
    PANEL_Y = 195,
    PANEL_H = 26,
    MEDAL_R = 9,                /* the medallion's radius, px */
    FLAKES = 5
};

#define CLEARED_GREEN   0x6bff9au
#define SOON_GREY       0xb3bdd8u
#define FLAKE_OFF       0x2c3a6cu

/* A disc of radius `r` at (cx, cy), in whole pixels, row by row. */
static void draw_disc(SDL_Renderer *renderer, int cx, int cy, int r, uint32_t rgb)
{
    for (int dy = -r; dy <= r; dy++) {
        const int half = (int)sqrtf((float)r * (float)r + (float)r - (float)(dy * dy) + 0.25f);   /* round, flat at top and bottom */
        menu_fill(renderer, cx - half, cy + dy, 2 * half + 1, 1, rgb, 255);
    }
}

/* A little snowflake: a plus with a bright heart. */
static void draw_flake(SDL_Renderer *renderer, int x, int y, bool lit)
{
    const uint32_t face = lit ? 0xcdf4ff : FLAKE_OFF;
    menu_fill(renderer, x - 2, y, 5, 1, face, 255);
    menu_fill(renderer, x, y - 2, 1, 5, face, 255);
    if (lit) {
        menu_fill(renderer, x, y, 1, 1, 0xffffff, 255);
    }
}

void draw_map_caption(SDL_Renderer *renderer, const WorldMap *map, float time)
{
    const int node = worldmap_focus_node(map);
    const MapNode *at = &map->def->nodes[node];
    const Stage *stage = stage_at(&map->stages, at->stage);

    char line[48];
    const char *status = "";
    uint32_t status_colour = MENU_CYAN;
    bool blink = true;
    int flakes = 0;
    if (stage == NULL) {
        (void)snprintf(line, sizeof line, "%s", map->def->name);
    } else {
        (void)snprintf(line, sizeof line, "%s", stage->name);
        if (stage->coming_soon) {
            status = "COMING SOON";
            status_colour = SOON_GREY;
            blink = false;
        } else {
            flakes = 1 + (int)(stage->difficulty * (float)(FLAKES - 1) + 0.5f);
            if (progress_cleared(&map->progress, at->stage)) {
                status = "CLEARED";
                status_colour = CLEARED_GREEN;
                blink = false;
            } else {
                status = "ENTER > PLAY";
            }
        }
    }
    const bool numbered = stage != NULL;
    const int medal = numbered ? 2 * MEDAL_R + 6 : 0;
    const int wide = text_width(line, 1);
    const int hint = text_width("ENTER > PLAY", 1) + (flakes > 0 ? 6 * FLAKES + 6 : 0);
    const int w = (wide > hint ? wide : hint) + 24 + medal;
    const int x = (map->view_w - w) / 2;
    menu_panel(renderer, x, PANEL_Y, w, PANEL_H);
    const int text_x = x + 12 + medal;

    if (numbered) {
        /* The medallion hangs over the panel's left edge: gold ring, dark face, the stage's number. */
        const int cx = x + MEDAL_R + 2;
        const int cy = PANEL_Y + PANEL_H / 2;
        draw_disc(renderer, cx, cy + 1, MEDAL_R + 1, MENU_RED);
        draw_disc(renderer, cx, cy, MEDAL_R + 1, MENU_GOLD);
        draw_disc(renderer, cx, cy, MEDAL_R - 1, MENU_INK);
        const float glow = 0.5f + 0.5f * sinf(time * 3.0f);
        menu_fill(renderer, cx - MEDAL_R + 2, cy - MEDAL_R + 3, 3, 1, 0xffffff, (int)(120.0f + 110.0f * glow));
        char number[16];
        (void)snprintf(number, sizeof number, "%d", at->stage + 1);
        const TextStyle number_style = text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8);
        text_draw(renderer, number, cx - text_width(number, 1) / 2, cy - FONT_H / 2, 1, &number_style);
    }

    const TextStyle name_style = text_style_plain(0x2a0a14, MENU_GOLD, 0xfff3a8);
    text_draw(renderer, line, text_x, PANEL_Y + 5, 1, &name_style);
    const bool show = !blink || menu_blink_on(time, 1.0f);
    if (status[0] != '\0' && show && map->to == MAP_NO_NODE) {
        TextStyle status_style = text_style_plain(MENU_INK, status_colour, status_colour);
        status_style.outlined = false;
        status_style.top_edge = false;
        text_draw(renderer, status, text_x, PANEL_Y + 16, 1, &status_style);
    }
    /* How hard it is, in snowflakes, at the right of the state. */
    for (int i = 0; flakes > 0 && i < FLAKES; i++) {
        draw_flake(renderer, x + w - 12 - 6 * (FLAKES - 1 - i), PANEL_Y + PANEL_H - 7, i < flakes);
    }
}
