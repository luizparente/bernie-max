/*
 * draw_rock_shards.c - A rock that hits the ground blows up in pieces (see draw_rock_shards.h).
 */
#include "render/draw_rock_shards.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_util.h"

#define STONE_LIT   0x7a869c
#define STONE       0x55607a
#define STONE_DARK  0x353d52
#define STONE_INK   0x171b28
#define GOLD        0xd9b44a

#define SHARDS_STALACTITE   12
#define SHARDS_FALLING      11
#define SHARDS_BOULDER      16
#define SHARD_BLINK_TIME    0.3f    /* the last of the time they blink out (no fading: the pixels stay square and solid) */
#define SHARD_BOUNCE        0.38f   /* the share of its speed a piece keeps off the floor */
#define SHARD_SKID          0.7f    /* ...and of its sideways speed */
#define SHARD_REST_SPEED    40.0f   /* slower than this off the floor and it lies still */
#define SHARD_FRICTION      0.82f   /* per tick, while it lies or slides on the floor */

typedef struct Shard {
    float x, y;         /* its top-left, px */
    float vx, vy;       /* px/s */
    int size;           /* 1..4 px square */
    uint32_t colour;    /* STONE, or GOLD for the fleck in it */
} Shard;

int rock_shard_count(RockKind kind)
{
    switch (kind) {
    case ROCK_STALACTITE:
        return SHARDS_STALACTITE;
    case ROCK_FALLING:
        return SHARDS_FALLING;
    case ROCK_BOULDER:
        return SHARDS_BOULDER;
    case ROCK_PEBBLE:
    default:
        return 0;
    }
}

/* Where piece `i` starts and how it leaves: from a spot in the body of the rock, up and out. */
static Shard shard_start(const Rock *rock, int i, float centre_x, float floor_y)
{
    const bool boulder = rock->kind == ROCK_BOULDER;
    const uint32_t h = rng_hash((uint32_t)(rock->variant * 977 + (int)rock->kind * 131 + i * 7919) ^ (uint32_t)(int)rock->body.pos.x * 40503u);
    const float u1 = (float)(h & 0xffu) / 255.0f;
    const float u2 = (float)((h >> 8) & 0xffu) / 255.0f;
    const float u3 = (float)((h >> 16) & 0xffu) / 255.0f;
    const float u4 = (float)((h >> 24) & 0xffu) / 255.0f;
    const int count = rock_shard_count(rock->kind);
    const int chunk = boulder ? 3 : 2;                                                          /* the smallest real chunk of this rock... */
    int size = chunk + (int)(u4 * 1.99f);                                                       /* ...and one bigger */
    if (i < 2) {
        size = boulder ? 6 - i : 5 - i - (rock->kind == ROCK_STALACTITE ? 1 : 0);              /* the two big pieces it breaks into first */
    } else if (i >= count - 3) {
        size = 1 + (i & 1);                                                                     /* and the grit: specks and the odd 2 px */
    }
    const float centre_y = rock->body.pos.y + rock->body.size.y / 2.0f;
    float vx = (15.0f + 55.0f * u1) * (i % 2 == 0 ? 1.0f : -1.0f);
    if (boulder) {
        vx = fabsf(vx) * 1.2f;                                                                  /* it hit a wall on its left: away from it */
    }
    return (Shard){
        .x = centre_x + (u2 - 0.5f) * rock->body.size.x * 0.8f,
        .y = fminf(centre_y + (u3 - 0.5f) * rock->body.size.y * 0.6f, floor_y - (float)size),
        .vx = vx,
        .vy = -(110.0f + 130.0f * u3 * (boulder ? 1.1f : 1.0f)),
        .size = size,
        .colour = (rock->kind == ROCK_STALACTITE && rock->variant == 1 && i == 1) || (boulder && i % 4 == 1) ? GOLD : STONE
    };
}

/* One tick of a piece: gravity, then the floor (it bounces, loses speed, skids and lies still). */
static void shard_step(Shard *shard, float floor_y)
{
    shard->vy += ROCK_GRAVITY * TICK_DT;
    shard->x += shard->vx * TICK_DT;
    shard->y += shard->vy * TICK_DT;
    const float rest = floor_y - (float)shard->size;
    if (shard->y >= rest) {
        shard->y = rest;
        if (shard->vy > SHARD_REST_SPEED) {
            shard->vy = -shard->vy * SHARD_BOUNCE;
            shard->vx *= SHARD_SKID;
        } else {
            shard->vy = 0.0f;
            shard->vx *= SHARD_FRICTION;
        }
    }
}

/* A chunk of stone: lit along its top and right edges (the upper-right light), dark along the bottom and left, inked at the corners; a single pixel is a fleck. */
static void paint_shard(SDL_Renderer *renderer, const Shard *shard, int x, int y)
{
    const int n = shard->size;
    if (n == 1) {
        fill_square(renderer, shard->colour == GOLD ? GOLD : STONE_LIT, x, y, 1);
        return;
    }
    const bool gold = shard->colour == GOLD;
    fill_square(renderer, shard->colour, x, y, n);
    fill_square(renderer, gold ? 0xf3dd8a : STONE_LIT, x + n - 1, y, 1);
    fill_square(renderer, STONE_INK, x, y + n - 1, 1);
    if (n >= 3) {
        fill_row(renderer, x + 1, y, n - 1, gold ? 0xf3dd8a : STONE_LIT);                      /* the lit top... */
        fill_row(renderer, x + 1, y + n - 1, n - 1, gold ? 0xa07c26 : STONE_DARK);             /* the shaded bottom... */
        for (int row = 1; row < n - 1; row++) {
            fill_row(renderer, x + n - 1, y + row, 1, gold ? 0xf3dd8a : STONE_LIT);            /* ...the lit right edge... */
            fill_row(renderer, x, y + row, 1, gold ? 0xa07c26 : STONE_DARK);                    /* ...and the shaded left one */
        }
        fill_square(renderer, STONE_INK, x + n - 1, y + n - 1, 1);
    }
}

void draw_rock_shards(SDL_Renderer *renderer, const Rock *rock, int origin_x)
{
    if (rock->state != ROCK_BROKEN) {
        return;
    }
    const float centre_x = rock->body.pos.x + rock->body.size.x / 2.0f;
    const float floor_y = rock->body.pos.y + rock->body.size.y;
    const int ticks = (int)(rock->timer / TICK_DT + 0.5f);
    if (rock->timer > ROCK_SHATTER_TIME - SHARD_BLINK_TIME && ((int)(rock->timer * 30.0f) & 1) == 1) {
        return;                                                                                 /* blinking out */
    }
    const int count = rock_shard_count(rock->kind);
    for (int i = 0; i < count; i++) {
        Shard shard = shard_start(rock, i, centre_x, floor_y);
        for (int t = 0; t < ticks; t++) {
            shard_step(&shard, floor_y);
        }
        paint_shard(renderer, &shard, origin_x + to_pixel(shard.x), to_pixel(shard.y));
    }
}
