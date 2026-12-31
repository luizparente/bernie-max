/*
 * draw_chamber.c - See draw_chamber.h.
 */
#include "render/draw_chamber.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/backdrop_catacombs.h"
#include "render/draw_cage.h"
#include "render/draw_crypt_props.h"
#include "render/draw_darkness.h"
#include "render/draw_santa.h"
#include "render/draw_util.h"

#define ARCH_COL 14                 /* the great arch stands behind this column of the chamber */
#define SANTA_UP 3                  /* on the cage's floor */
#define SHAKE_PX 3.0f
#define SHAKE_HZ 60.0f
#define DARK_DEPTH 264              /* of 256, on the mine's dark: about half as much of the scenery shows where no light falls (264, not 268: the user, 2026-12-23, "increase lighting only by 5%")... */
#define DARK_RGB 0x020306u          /* ...and the dark itself is half as bright: the unlit parts come out half what they were (the user, 2026-12-23: "50% darker") */
#define MAX_LIGHTS 64
#define BERNIE_LIGHT 62.0f
#define CLAIRE_LIGHT 34.0f
#define BARNEY_LIGHT 30.0f
#define TORCH_LIGHT 76.0f
#define OFF_SCREEN 100              /* a light this far off still spills on */

void draw_chamber_wall(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    const int arch = to_pixel(f->left) + ARCH_COL * TILE_SIZE - camera_px;
    draw_catacomb_backdrop(renderer, camera_px, view_w, time, arch < view_w + 200 && arch > -200 ? arch : CATACOMB_NO_ARCH);
    draw_secret_passage(renderer, to_pixel(f->passage_x) - camera_px, to_pixel(f->floor_y), f->passage_open, time);
    for (int i = 0; i < f->prop_count; i++) {
        const FinaleProp *p = &f->props[i];
        const int x = to_pixel(p->x) - camera_px;
        if (x < -OFF_SCREEN || x > view_w + OFF_SCREEN) {
            continue;
        }
        if (p->kind == FPROP_TORCH) {
            draw_pole_torch(renderer, x, to_pixel(p->y), time, p->look);
        }
    }
}

static int shake_of(const Finale *f)
{
    return to_pixel(sinf(f->clock * SHAKE_HZ) * SHAKE_PX * f->cage_shake);
}

static void santa(SDL_Renderer *renderer, const Game *game, int camera_px, int up)
{
    const Finale *f = &game->finale;
    const SantaRig rig = { f->santa_act, f->santa_t, f->clock };
    const bool running = f->santa_act == SANTA_ACT_RUN;
    const int dir = running ? f->santa_dir : (game->player.body.pos.x < f->santa_x ? -1 : 1);
    draw_santa(renderer, &rig, to_pixel(f->santa_x) - camera_px, to_pixel(f->floor_y) - up, (ToonStance){ dir, 1.0f, 1.0f, 0.0f });
}

/* Is he still behind the bars? */
static bool caged(const Finale *f)
{
    return f->cage_broken < 0.5f;
}

void draw_chamber_actors(SDL_Renderer *renderer, const Game *game, int camera_px, float time)
{
    const Finale *f = &game->finale;
    for (int i = 0; i < f->prop_count; i++) {
        const FinaleProp *p = &f->props[i];
        if (p->kind == FPROP_SKULL) {
            draw_floor_skull(renderer, to_pixel(p->x) - camera_px, to_pixel(p->y), p->look);
        }
    }
    const int cage = to_pixel(f->cage_x) - camera_px + shake_of(f);
    draw_cage_back(renderer, cage, to_pixel(f->floor_y), f->cage_broken, 0);
    if (!f->santa_gone && caged(f)) {
        santa(renderer, game, camera_px, SANTA_UP);
    }
    draw_cage_front(renderer, cage, to_pixel(f->floor_y), f->cage_broken, time, 0);
    if (!f->santa_gone && !caged(f)) {
        santa(renderer, game, camera_px, 0);
    }
}

static int add_light(MineLight *lights, int count, float x, float y, float radius, float core, float strength)
{
    if (count < MAX_LIGHTS) {
        lights[count++] = (MineLight){ x, y, radius, core, strength };
    }
    return count;
}

void draw_chamber_dark(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time)
{
    const Finale *f = &game->finale;
    const float left = (float)camera_px;
    MineLight lights[MAX_LIGHTS];
    int n = 0;
    const Body *him = &game->player.body;
    n = add_light(lights, n, him->pos.x + him->size.x / 2.0f - left, him->pos.y + him->size.y - 14.0f, BERNIE_LIGHT, 0.3f, 0.9f);
    if (game->claire.present) {
        const Body *her = &game->claire.player.body;
        n = add_light(lights, n, her->pos.x + her->size.x / 2.0f - left, her->pos.y + her->size.y / 2.0f, CLAIRE_LIGHT, 0.3f, 0.7f);
    }
    if (game->barney.present) {
        n = add_light(lights, n, game->barney.feet.x - left, game->barney.feet.y - BARNEY_HEIGHT / 2.0f, BARNEY_LIGHT, 0.3f, 0.7f);
    }
    for (int i = 0; i < f->prop_count; i++) {
        const FinaleProp *p = &f->props[i];
        if (p->kind == FPROP_TORCH && p->x - left > -OFF_SCREEN && p->x - left < (float)(view_w + OFF_SCREEN)) {
            n = add_light(lights, n, p->x - left, p->y - (float)TORCH_FLAME_UP, TORCH_LIGHT + 3.0f * sinf(time * 9.0f + (float)p->look), 0.25f, 0.92f);
        }
    }
    if (!f->santa_gone) {
        n = add_light(lights, n, f->santa_x - left, f->floor_y - 30.0f, 66.0f, 0.4f, 0.95f);
    }
    if (witch_boss_present(&f->witch)) {
        n = add_light(lights, n, f->witch.pos.x - left, f->witch.pos.y - 8.0f, 64.0f, 0.35f, 0.9f);
    }
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        if (f->witch.hexes[i].active) {
            n = add_light(lights, n, f->witch.hexes[i].pos.x - left, f->witch.hexes[i].pos.y, 26.0f, 0.4f, 0.95f);
        }
    }
    for (int i = 0; i < MAX_BOSS_SKULLS; i++) {
        const BossSkull *s = &f->witch.skulls[i];
        if (s->active) {
            n = add_light(lights, n, s->x - left, s->y, 18.0f, 0.4f, 0.8f);
        }
    }
    if (f->passage_open > 0.0f) {
        n = add_light(lights, n, f->passage_x - left, f->floor_y - 24.0f, 62.0f * f->passage_open, 0.3f, 1.0f);
    }
    if (fireball_present(&game->fireball)) {
        const Rect ball = fireball_rect(&game->fireball);
        n = add_light(lights, n, ball.x + ball.w / 2.0f - left, ball.y + ball.h / 2.0f, 44.0f, 0.4f, 0.95f);
    }
    draw_darkness(renderer, lights, n, view_w, DARK_DEPTH, DARK_RGB);
    for (int i = 0; i < f->prop_count; i++) {                  /* the torches' own glow, over the dark */
        const FinaleProp *p = &f->props[i];
        const int x = to_pixel(p->x) - camera_px;
        if (p->kind == FPROP_TORCH && x > -OFF_SCREEN && x < view_w + OFF_SCREEN) {
            draw_pole_torch_glow(renderer, x, to_pixel(p->y), time, p->look);
        }
    }
}
