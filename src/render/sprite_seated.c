/*
 * sprite_seated.[ch] - The riders on the sledge (see sprite_seated.h).
 */
#include "render/sprite_seated.h"

#include <math.h>
#include <string.h>

#include "core/tuning.h"
#include "render/paint.h"
#include "render/sprite_armor.h"
#include "render/sprite_bernie.h"
#include "render/sprite_claire.h"

enum { LOOK_COUNT = SEATED_LOOKS, TILT_STEP_DEG = 6, TILT_MIN_DEG = -42, BODY_STEP_DEG = 3 };

void seated_clear(SeatedGrid grid)
{
    memset(grid, '.', sizeof(SeatedGrid));
}

void seated_put(SeatedGrid grid, const Bitmap *bitmap, int x, int y)
{
    const int width = (int)strlen(bitmap->lines[0]);
    for (int row = 0; row < bitmap->rows; row++) {
        for (int col = 0; col < width; col++) {
            const char glyph = bitmap->lines[row][col];
            if (glyph != '.') {
                grid[y + row][x + col] = glyph;
            }
        }
    }
}

void seated_put_arm_up(SeatedGrid grid, const Bitmap *bitmap, int x, int y, int to_y)
{
    seated_put(grid, bitmap, x, y);
    const int width = (int)strlen(bitmap->lines[0]);
    for (int row = y + bitmap->rows; row <= to_y; row++) {
        for (int col = 0; col < width; col++) {
            const char glyph = bitmap->lines[bitmap->rows - 1][col];
            if (glyph != '.') {
                grid[row][x + col] = glyph;
            }
        }
    }
}

/* The far leg is the near one in the darker khaki, boot and sole (the same swap the gait's frames make). */
static char far_glyph(char glyph)
{
    switch (glyph) {
    case 'T': return 'U';
    case 'B': return 'F';
    case 'b': return 'f';
    case 'S': return 's';       /* hers: skin, shoe and sole in the shades of the far leg */
    case 'R': return 'r';
    case 'r': return 'g';
    default: return glyph;
    }
}

void seated_put_leg(SeatedGrid grid, const Bitmap *bitmap, int first_col, int cols, int x, int y, bool far)
{
    for (int row = 0; row < bitmap->rows; row++) {
        for (int col = 0; col < cols; col++) {
            const char glyph = bitmap->lines[row][first_col + col];
            if (glyph != '.') {
                grid[y + (cols - 1 - col)][x + row] = far ? far_glyph(glyph) : glyph;
            }
        }
    }
}

/*
 * Turning a sprite without wrecking its pixels (the way "RotSprite" does, the pixel artists' own method): the grid is first enlarged four times with the EPX rule (a pixel
 * takes the colour of two neighbours that agree on a corner, so every diagonal becomes a clean step and no new colour appears), then each pixel of the result takes the
 * most common glyph of the sixteen points that fall in it when the enlarged grid is turned. A single nearest-pixel sample, which this used to be, tears eyes, outlines and
 * the hair into broken dots at every angle that is not a quarter turn. At no turn at all the grid is copied exactly, so it is the very art of the standing sprites.
 */
enum { ENLARGE = 4, BIG_GRID = SEATED_GRID * ENLARGE, SAMPLES = 4 };

static char g_big[BIG_GRID][BIG_GRID];
static char g_half[BIG_GRID / 2][BIG_GRID / 2];

/* One EPX pass: `src` (n x n) to `dst` (2n x 2n). */
static void epx(const char *src, int n, char *dst)
{
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            const char p = src[y * n + x];
            const char a = y > 0 ? src[(y - 1) * n + x] : p;
            const char b = x < n - 1 ? src[y * n + x + 1] : p;
            const char c = x > 0 ? src[y * n + x - 1] : p;
            const char d = y < n - 1 ? src[(y + 1) * n + x] : p;
            char *o = dst + (2 * y) * (2 * n) + 2 * x;
            o[0] = (c == a && c != d && a != b) ? a : p;
            o[1] = (a == b && a != c && b != d) ? b : p;
            o[2 * n] = (d == c && d != b && c != a) ? c : p;
            o[2 * n + 1] = (b == d && b != a && d != c) ? d : p;
        }
    }
}

/* The glyph a pixel of the turned picture takes: the commonest of its sixteen samples (the empty glyph only if it is the majority, so thin outlines survive). */
static char turned_glyph(int px, int py, float c, float sn)
{
    char seen[SAMPLES * SAMPLES];
    int count[SAMPLES * SAMPLES];
    int kinds = 0;
    int empty = 0;
    for (int j = 0; j < SAMPLES; j++) {
        for (int i = 0; i < SAMPLES; i++) {
            const float u = (float)px + ((float)i + 0.5f) / (float)SAMPLES - (float)SEATED_HIP_X;
            const float v = (float)py + ((float)j + 0.5f) / (float)SAMPLES - (float)SEATED_HIP_Y;
            const int col = (int)floorf((u * c + v * sn + (float)SEATED_HIP_X) * (float)ENLARGE);
            const int row = (int)floorf((-u * sn + v * c + (float)SEATED_HIP_Y) * (float)ENLARGE);
            const char glyph = (col < 0 || col >= BIG_GRID || row < 0 || row >= BIG_GRID) ? '.' : g_big[row][col];
            if (glyph == '.') {
                empty++;
                continue;
            }
            int k = 0;
            while (k < kinds && seen[k] != glyph) {
                k++;
            }
            if (k == kinds) {
                seen[kinds] = glyph;
                count[kinds++] = 0;
            }
            count[k]++;
        }
    }
    if (kinds == 0 || empty > SAMPLES * SAMPLES / 2) {
        return '.';
    }
    int best = 0;
    for (int k = 1; k < kinds; k++) {
        best = count[k] > count[best] ? k : best;
    }
    return seen[best];
}

/* The body's lean for legs turned `leg_degrees`: a share of it, in whole steps, held to the limit. */
static int body_degrees(int leg_degrees)
{
    int degrees = (int)lroundf(SLIDE_RIDER_LEAN * (float)leg_degrees / (float)BODY_STEP_DEG) * BODY_STEP_DEG;
    degrees = degrees > SLIDE_RIDER_LEAN_MAX_DEG ? SLIDE_RIDER_LEAN_MAX_DEG : degrees < -SLIDE_RIDER_LEAN_MAX_DEG ? -SLIDE_RIDER_LEAN_MAX_DEG : degrees;
    return degrees;
}

/* One part of a rider over what is already painted: turned `degrees` about the hip (the legs), or only leaned (the body): leaning slides each row above the hip sideways by whole pixels,
 * the way pixel artists lean a figure, so not one pixel of the art changes (a glint in an eye, a stripe of the scarf) and it is exactly the standing sprites' own. */
static void paint_part(SDL_Surface *s, int x, int y, const SeatedGrid grid, int degrees, bool lean_only)
{
    if (degrees != 0 && !lean_only) {
        epx(&grid[0][0], SEATED_GRID, &g_half[0][0]);
        epx(&g_half[0][0], SEATED_GRID * 2, &g_big[0][0]);
    }
    const float angle = (float)degrees * (3.14159265f / 180.0f);
    const float c = cosf(angle);
    const float sn = sinf(angle);
    const float lean = tanf(angle);
    for (int py = 0; py < SEATED_GRID; py++) {
        const int shift = py < SEATED_HIP_Y ? (int)lroundf((float)(SEATED_HIP_Y - py) * lean) : 0;
        for (int px = 0; px < SEATED_GRID; px++) {
            char glyph;
            if (degrees == 0) {
                glyph = grid[py][px];
            } else if (lean_only) {
                glyph = px - shift >= 0 && px - shift < SEATED_GRID ? grid[py][px - shift] : '.';
            } else {
                glyph = turned_glyph(px, py, c, sn);
            }
            uint32_t rgb;
            if (glyph != '.' && palette_lookup(glyph, &rgb)) {
                paint_put(s, x + px, y + py, rgb, 255);
            }
        }
    }
}

static void paint_seated(SDL_Surface *s, int x, int y, int arg)
{
    const int which = arg % ARMOR_ARG;
    const int step = which % SEATED_TILTS;
    const int look = (which / SEATED_TILTS) % LOOK_COUNT;
    const SeatedRider rider = (SeatedRider)(which / (SEATED_TILTS * LOOK_COUNT));
    const int leg_degrees = TILT_MIN_DEG + step * TILT_STEP_DEG;
    for (int part = SEAT_PART_FAR_LEG; part <= SEAT_PART_NEAR_LEG; part++) {
        SeatedGrid grid;
        if (rider == SEATED_BERNIE) {
            bernie_seated_grid(grid, (SeatedLook)look, (SeatedPart)part, arg >= ARMOR_ARG);
        } else {
            claire_seated_grid(grid, (SeatedLook)look, (SeatedPart)part);
        }
        paint_part(s, x, y, (const char (*)[SEATED_GRID])grid, part == SEAT_PART_BODY ? body_degrees(leg_degrees) : leg_degrees, part == SEAT_PART_BODY);
    }
}

void seated_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < SEATED_RIDERS * LOOK_COUNT * SEATED_TILTS; i++) {
        sprite_define(defs, SPRITE_SEATED_0 + i, SEATED_GRID, SEATED_GRID, paint_seated, i);
    }
}

SpriteId sprite_seated(SeatedRider rider, SeatedLook look, float tilt)
{
    const int degrees = (int)lroundf(tilt * (180.0f / 3.14159265f));
    int step = (int)lroundf((float)(degrees - TILT_MIN_DEG) / (float)TILT_STEP_DEG);
    step = step < 0 ? 0 : step >= SEATED_TILTS ? SEATED_TILTS - 1 : step;
    return (SpriteId)(SPRITE_SEATED_0 + ((int)rider * LOOK_COUNT + (int)look) * SEATED_TILTS + step);
}

float sprite_seated_body_lean(float tilt)
{
    const int degrees = (int)lroundf(tilt * (180.0f / 3.14159265f));
    int step = (int)lroundf((float)(degrees - TILT_MIN_DEG) / (float)TILT_STEP_DEG);
    step = step < 0 ? 0 : step >= SEATED_TILTS ? SEATED_TILTS - 1 : step;
    return (float)body_degrees(TILT_MIN_DEG + step * TILT_STEP_DEG) * (3.14159265f / 180.0f);
}
