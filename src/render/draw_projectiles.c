/*
 * draw_projectiles.[ch] - Snowballs and thrown candy canes in flight (Bernie's
 *   and the snowmen's pools).
 */
#include "render/draw_projectiles.h"

#include "render/draw_util.h"

/* A flying cane tumbles end over end in quarter turns, the way it was thrown. */
static void draw_thrown_cane(SDL_Renderer *renderer, const SpriteSheet *sheet,
                             const Projectile *p, int origin_x)
{
    const SDL_Rect *src = &sheet->rects[SPRITE_CANE_SPIN];
    const float dir = p->body.vel.x < 0.0f ? -1.0f : 1.0f;
    const int quarter = (int)(p->timer * 14.0f) % 4;
    const SDL_Rect dst = {
        origin_x + to_pixel(p->body.pos.x + p->body.size.x / 2.0f) - src->w / 2,
        to_pixel(p->body.pos.y + p->body.size.y / 2.0f) - src->h / 2,
        src->w, src->h };
    SDL_RenderCopyEx(renderer, sheet->atlas, src, &dst,
                     (double)(dir * 90.0f * (float)quarter), NULL,
                     dir < 0.0f ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, dst.x + src->w / 2,
                  dst.y + src->h / 2, 70);
}

void draw_projectiles(SDL_Renderer *renderer, const SpriteSheet *sheet,
                      const ProjectilePool *pool, int origin_x)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &pool->items[i];
        if (p->state == PROJECTILE_INACTIVE) {
            continue;
        }

        if (p->kind == PROJECTILE_CANE) {
            draw_thrown_cane(renderer, sheet, p, origin_x);
            continue;
        }

        if (p->kind == PROJECTILE_FOE_BALL) {
            /* A snowman's: the biggest packed ball, with a red ember's glow. */
            const SpriteId ball = sprite_snowman_ball(SNOWMAN_BALL_SIZES - 1);
            const SDL_Rect *r = &sheet->rects[ball];
            const int cx = origin_x + to_pixel(p->body.pos.x + p->body.size.x / 2.0f);
            const int cy = to_pixel(p->body.pos.y + p->body.size.y / 2.0f);
            if (p->state == PROJECTILE_BURST) {
                draw_sprite(renderer, sheet,
                            p->timer < SNOWBALL_BURST_TIME / 2.0f ? SPRITE_BURST_0
                                                                  : SPRITE_BURST_1,
                            cx - 4, cy - 4, false);
            } else {
                draw_sprite(renderer, sheet, ball, cx - r->w / 2, cy - r->h / 2,
                            false);
                lighting_glow(renderer, &sheet->lighting, GLOW_EVIL_EYE, cx, cy,
                              90);
            }
            continue;
        }

        /* The 8px art is centred on the 6px hitbox. */
        const int x = origin_x +
                      to_pixel(p->body.pos.x + p->body.size.x / 2.0f) - 4;
        const int y = to_pixel(p->body.pos.y + p->body.size.y / 2.0f) - 4;
        SpriteId id = SPRITE_SNOWBALL;
        if (p->state == PROJECTILE_BURST) {
            id = p->timer < SNOWBALL_BURST_TIME / 2.0f ? SPRITE_BURST_0
                                                       : SPRITE_BURST_1;
        }
        draw_sprite(renderer, sheet, id, x, y, false);
        if (p->state == PROJECTILE_FLYING) {
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x + 4, y + 4,
                          110);
        }
    }
}
