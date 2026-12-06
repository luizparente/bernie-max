#include "snowman.h"

#include <math.h>
#include <string.h>

#include "enemy.h"

/* Solid colours only, and none of them Bernie's red and white. */
static const uint32_t k_scarf_rgb[SNOWMAN_SCARF_COLOURS] = {
    0x2f6fd6,   /* blue */
    0x2fa04a,   /* green */
    0xf2c230,   /* yellow */
    0xf07a22,   /* orange */
    0x8a4fd0,   /* purple */
    0xe86aa8,   /* pink */
    0x25b5b0,   /* teal */
    0x7b4a2a,   /* brown */
};

void snowmen_clear(SnowmanField *snowmen)
{
    memset(snowmen, 0, sizeof *snowmen);
}

static int clamp_int(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

bool snowmen_add(SnowmanField *snowmen, Vec2 base, bool mirrored, int look,
                 int scarf_colour)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        if (!snowmen->items[i].active) {
            snowmen->items[i] = (Snowman){
                true, base, mirrored, clamp_int(look, 0, SNOWMAN_LOOKS - 1),
                clamp_int(scarf_colour, 0, SNOWMAN_SCARF_COLOURS - 1) };
            return true;
        }
    }
    return false;
}

int snowmen_count(const SnowmanField *snowmen)
{
    int count = 0;
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        count += snowmen->items[i].active ? 1 : 0;
    }
    return count;
}

int snowman_height(void)
{
    return (int)floorf(enemy_height(ENEMY_SIZES - 1) * SNOWMAN_SCALE + 0.5f);
}

int snowman_body_diameter(void)
{
    return (int)floorf((float)snowman_height() * SNOWMAN_BODY_SHARE + 0.5f);
}

int snowman_head_diameter(void)
{
    return (int)floorf((float)snowman_height() * SNOWMAN_HEAD_SHARE + 0.5f);
}

int snowman_hat_height(void)
{
    /* The brim sits 2 rows into the head, which sits 2 rows into the bottom ball. */
    return snowman_height() - snowman_body_diameter() - snowman_head_diameter() + 4;
}

Vec2 snowman_neck(const Snowman *snowman)
{
    const float back = snowman->mirrored ? 1.0f : -1.0f;
    return (Vec2){ snowman->base.x + back * 5.0f,
                   snowman->base.y - (float)snowman_body_diameter() + 2.5f };
}

uint32_t snowman_scarf_rgb(int colour)
{
    return k_scarf_rgb[clamp_int(colour, 0, SNOWMAN_SCARF_COLOURS - 1)];
}
