/*
 * draw_graveyard.c - See draw_graveyard.h.
 */
#include "render/draw_graveyard.h"

#include <math.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "render/backdrop_cemetery.h"
#include "render/draw_crows.h"
#include "render/draw_crypt_props.h"
#include "render/draw_frozen.h"
#include "render/draw_ghost.h"
#include "render/soft_glow.h"
#include "render/draw_tombs.h"
#include "render/draw_util.h"
#include "render/draw_wanderers.h"
#include "render/draw_zombie.h"
#include "render/tumble.h"

#define PROP_MARGIN 100

void draw_graveyard_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    draw_cemetery_backdrop(renderer, camera_px, view_w, time);
    for (int i = 0; i < f->prop_count; i++) {
        const FinaleProp *p = &f->props[i];
        const int x = to_pixel(p->x) - camera_px, y = to_pixel(p->y);
        if (x < -PROP_MARGIN - p->w || x > view_w + PROP_MARGIN) {
            continue;
        }
        switch ((FinalePropKind)p->kind) {
        case FPROP_TOMB:
            draw_tomb(renderer, (TombKind)p->look, x, y);
            break;
        case FPROP_MAUSOLEUM:
            draw_mausoleum(renderer, x, y, time);
            break;
        case FPROP_TREE:
            draw_dead_tree(renderer, x, y, p->look);
            break;
        default:                                /* FPROP_RAILING: torches and skulls are the catacombs' */
            draw_railing(renderer, x, y, p->w);
            break;
        }
    }
}

/* A little skull falling: what the cemetery's crows let go. */
static void drop_skull(SDL_Renderer *renderer, int sx, int sy, float spin)
{
    tumble_begin(sx, sy, (int)(spin / 1.5707963f) & 3);
    draw_floor_skull(renderer, sx, sy + 5, 0);
    tumble_end();
}

static void draw_crawler(SDL_Renderer *renderer, const Zombie *z, int camera_px)
{
    const int x = to_pixel(z->body.pos.x + z->body.size.x / 2.0f) - camera_px;
    const int y = to_pixel(z->body.pos.y + z->body.size.y);
    const ZombieRig rig = { z->rise, z->crawl, z->clock, z->state == ZOMBIE_FLUNG };
    const SDL_Rect box = { x - 24, y - 36, 50, 36 };
    const float ice = freeze_amount(z->frozen);
    if (z->state == ZOMBIE_FLUNG) {
        tumble_begin(x, y - 10, tumble_quarters(z->timer, z->body.vel.x));
    }
    if (ice > 0.0f) {
        frost_begin(box.x, box.y, ice, z->crawl);
    }
    draw_zombie(renderer, &rig, x, y, z->facing);
    if (ice > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, ice, 31u, z->crawl);
    }
    tumble_end();
}

static void draw_haunt(SDL_Renderer *renderer, const Ghost *g, int camera_px)
{
    const int x = to_pixel(g->body.pos.x + g->body.size.x / 2.0f) - camera_px;
    const int y = to_pixel(g->body.pos.y + g->body.size.y / 2.0f);
    const GhostRig rig = { g->clock, ghost_lunge_amount(g) };
    const SDL_Rect box = { x - 14, y - 18, 28, 32 };
    const float ice = freeze_amount(g->frozen);
    if (g->state == GHOST_FLUNG) {
        tumble_begin(x, y, tumble_quarters(g->timer, g->body.vel.x));
    }
    if (ice > 0.0f) {
        frost_begin(box.x, box.y, ice, g->home.x);
    }
    const SDL_Rect head = { x + 3 * g->facing - 4, y - 12, 8, 8 };
    soft_glow_draw(renderer, head, 18, 0x6c98ffu, 56.0f);        /* it sheds a faint light of its own (soft_glow.h) */
    draw_ghost(renderer, &rig, x, y, g->facing);
    if (ice > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, ice, 41u, g->home.x);
    }
    tumble_end();
}

void draw_graveyard_dead(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    (void)time;
    draw_wanderer_field(renderer, &f->skeletons, -camera_px, view_w);
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (f->zombies.items[i].active) {
            draw_crawler(renderer, &f->zombies.items[i], camera_px);
        }
    }
    draw_crow_field(renderer, &f->crows, -camera_px, view_w, drop_skull);
    for (int i = 0; i < MAX_GHOSTS; i++) {
        if (f->ghosts.items[i].active) {
            draw_haunt(renderer, &f->ghosts.items[i], camera_px);
        }
    }
}
