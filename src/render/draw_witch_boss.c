/*
 * draw_witch_boss.c - See draw_witch_boss.h.
 */
#include "render/draw_witch_boss.h"

#include <math.h>

#include "core/mathutil.h"
#include "npc/freeze.h"
#include "render/draw_crypt_props.h"
#include "render/draw_frozen.h"
#include "render/draw_hex.h"
#include "render/draw_util.h"
#include "render/draw_witch_rig.h"
#include "render/paint.h"

#define TUMBLE_TURN 7.0f            /* radians a second as she falls */
#define STAR_GOLD 0xffe050u

static WitchAct act_of(const WitchBoss *b)
{
    switch (b->move) {
    case BOSS_ENTER:
    case BOSS_RISE:
    case BOSS_SHAKE:
        return WITCH_ACT_CACKLE;
    case BOSS_CAST:
    case BOSS_SUMMON:
        return WITCH_ACT_CAST;
    case BOSS_HURL:
        return WITCH_ACT_HURL;
    case BOSS_AIM:
    case BOSS_GLARE:
        return WITCH_ACT_GLARE;
    case BOSS_SWOOP:
        return WITCH_ACT_SWOOP;
    case BOSS_SINKING:
    case BOSS_DIZZY:
    case BOSS_HURT:
    case BOSS_FALL:
        return WITCH_ACT_HURT;
    case BOSS_FALLEN:
        return WITCH_ACT_FALLEN;
    case BOSS_FLEE:
        return WITCH_ACT_FLEE;
    default:
        return WITCH_ACT_FLY;
    }
}

/* A four pointed star, its middle at (x, y). */
static void star(SDL_Renderer *renderer, uint32_t colour, int x, int y)
{
    fill_row(renderer, x - 3, y, 7, 0x141020);
    fill_row(renderer, x - 2, y, 5, colour);
    for (int i = 1; i <= 2; i++) {
        fill_square(renderer, colour, x, y - i, 1);
        fill_square(renderer, colour, x, y + i, 1);
    }
    fill_square(renderer, 0xffffff, x, y, 1);
}

/* `count` of them going round a head. */
static void stars(SDL_Renderer *renderer, uint32_t colour, int x, int y, int count, float time)
{
    for (int i = 0; i < count; i++) {
        const float a = time * 4.0f + (float)i * 6.2831853f / (float)count;
        star(renderer, colour, x + to_pixel(cosf(a) * 12.0f), y + to_pixel(sinf(a) * 3.0f));
    }
}

void draw_witch_boss(SDL_Renderer *renderer, const Game *game, int camera_px)
{
    const WitchBoss *b = &game->finale.witch;
    if (!witch_boss_present(b)) {
        return;
    }
    const int x = to_pixel(b->pos.x) - camera_px, y = to_pixel(b->pos.y);
    /* Dizzy, the knock she is reeling from is held and rocked, not played out. */
    const float t = b->move == BOSS_DIZZY || b->move == BOSS_SINKING ? 0.3f + 0.08f * sinf(b->clock * 3.0f) : b->t;
    const WitchRig rig = { .act = act_of(b), .t = t, .clock = b->clock };
    const float turn = b->move == BOSS_FALL ? b->t * TUMBLE_TURN * (float)b->facing : 0.0f;
    const ToonStance stance = { b->facing, 1.0f, 1.0f, turn };
    const SDL_Rect box = { x - 26, y - 40, 52, 52 };
    const float ice = freeze_amount(b->frozen);
    if (ice > 0.0f) {
        frost_begin(box.x, box.y, ice, b->clock);
    }
    draw_witch_rig(renderer, &rig, x, y, stance);
    if (ice > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, ice, 17u, b->clock);
    }
    if (b->move == BOSS_DIZZY) {
        stars(renderer, STAR_GOLD, x, y - 38, 3, b->clock);
    }
}

void draw_witch_shots(SDL_Renderer *renderer, const Game *game, int camera_px)
{
    const Finale *f = &game->finale;
    const WitchBoss *b = &f->witch;
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        const Hex *h = &b->hexes[i];
        if (h->active) {
            draw_hex(renderer, to_pixel(h->pos.x) - camera_px, to_pixel(h->pos.y), atan2f(h->vel.y, h->vel.x), h->age);
        }
    }
    for (int i = 0; i < MAX_BOSS_SKULLS; i++) {
        const BossSkull *s = &b->skulls[i];
        if (!s->active) {
            continue;
        }
        const int x = to_pixel(s->x) - camera_px;
        if (s->warn > 0.0f) {                              /* grit sifting down from the spot it will come from */
            for (int k = 0; k < 6; k++) {
                const float u = fmodf(b->clock * 1.4f + (float)k / 6.0f, 1.0f);
                fill_square(renderer, k % 2 == 0 ? 0xd8ccbc : 0x8a7e9a, x - 4 + (k * 5) % 9, 10 + to_pixel(u * 34.0f), k % 3 == 0 ? 2 : 1);
            }
        }
        draw_floor_skull(renderer, x, to_pixel(s->y) + 5, i % 3);
    }
}
