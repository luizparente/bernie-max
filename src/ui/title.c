#include "ui/title.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/rng.h"

/* ---- The letters, on a design grid 30 high ---------------------------------------- */

#define DESIGN_H 30.0f
#define LETTER_GAP 5.4f
#define SPACE_W 9.0f

typedef enum PrimKind { PRIM_BOX, PRIM_SEG } PrimKind;

/* A rounded box (corners x0, y0 .. x1, y1, corner radius r) or a thick stroke
 * between two points (r its half width, ends round). */
typedef struct Prim {
    PrimKind kind;
    float x0, y0, x1, y1, r;
} Prim;

typedef struct GlyphDef {
    char glyph;
    float width;
    int count;
    Prim prims[8];
} GlyphDef;

#define BOX(x0, y0, x1, y1, r) { PRIM_BOX, x0, y0, x1, y1, r }
#define SEG(x0, y0, x1, y1, r) { PRIM_SEG, x0, y0, x1, y1, r }

static const GlyphDef k_glyphs[] = {
    { 'B', 23.0f, 6, { BOX(0, 0, 6.8f, 30, 1.6f), BOX(0, 0, 16, 7.2f, 3),
                       BOX(14, 2.5f, 22, 16, 4), BOX(0, 11.4f, 17, 18.6f, 3),
                       BOX(14.5f, 14, 23, 27.5f, 4.2f), BOX(0, 22.8f, 17, 30, 3) } },
    { 'E', 20.0f, 4, { BOX(0, 0, 6.8f, 30, 1.6f), BOX(0, 0, 20, 6.8f, 2.4f),
                       BOX(0, 11.6f, 17, 18.4f, 2.4f), BOX(0, 23.2f, 20, 30, 2.4f) } },
    { 'R', 23.0f, 5, { BOX(0, 0, 6.8f, 30, 1.6f), BOX(0, 0, 16, 7.2f, 3),
                       BOX(14, 2.5f, 22.5f, 17.5f, 4.2f), BOX(0, 11.4f, 17, 18.6f, 3),
                       SEG(11.5f, 17, 19.8f, 30, 3.6f) } },
    { 'N', 23.0f, 3, { BOX(0, 0, 6.8f, 30, 1.6f), BOX(16.2f, 0, 23, 30, 1.6f),
                       SEG(3.4f, 3, 19.6f, 27, 4.0f) } },
    { 'I', 9.0f, 1, { BOX(0, 0, 8.6f, 30, 2.2f) } },
    { 'M', 29.0f, 4, { BOX(0, 0, 6.8f, 30, 1.6f), BOX(22.2f, 0, 29, 30, 1.6f),
                       SEG(3.4f, 3, 14.5f, 19, 3.7f), SEG(25.6f, 3, 14.5f, 19, 3.7f) } },
    { 'A', 24.0f, 4, { SEG(3.6f, 28.4f, 9.6f, 3, 3.5f), SEG(20.4f, 28.4f, 14.4f, 3, 3.5f),
                       BOX(7.2f, 0, 16.8f, 7.6f, 3), BOX(5, 17.4f, 19, 24, 2.4f) } },
    { 'X', 24.0f, 2, { SEG(3.8f, 3, 20.2f, 27, 4.0f), SEG(20.2f, 3, 3.8f, 27, 4.0f) } },
};

static const GlyphDef *glyph_for(char c)
{
    for (size_t i = 0; i < sizeof k_glyphs / sizeof k_glyphs[0]; i++) {
        if (k_glyphs[i].glyph == c) {
            return &k_glyphs[i];
        }
    }
    return NULL;
}

static float dist_to_segment(float px, float py, float ax, float ay, float bx, float by)
{
    const float vx = bx - ax;
    const float vy = by - ay;
    const float len2 = vx * vx + vy * vy;
    float t = len2 > 0.0f ? ((px - ax) * vx + (py - ay) * vy) / len2 : 0.0f;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    const float dx = px - (ax + t * vx);
    const float dy = py - (ay + t * vy);
    return sqrtf(dx * dx + dy * dy);
}

static bool inside_prim(const Prim *prim, float x, float y)
{
    if (prim->kind == PRIM_SEG) {
        return dist_to_segment(x, y, prim->x0, prim->y0, prim->x1, prim->y1) <= prim->r;
    }
    const float cx = (prim->x0 + prim->x1) / 2.0f;
    const float cy = (prim->y0 + prim->y1) / 2.0f;
    const float qx = fabsf(x - cx) - ((prim->x1 - prim->x0) / 2.0f - prim->r);
    const float qy = fabsf(y - cy) - ((prim->y1 - prim->y0) / 2.0f - prim->r);
    const float ox = qx > 0.0f ? qx : 0.0f;
    const float oy = qy > 0.0f ? qy : 0.0f;
    const float inner = qx > qy ? qx : qy;
    return sqrtf(ox * ox + oy * oy) + (inner < 0.0f ? inner : 0.0f) - prim->r <= 0.0f;
}

static bool inside_glyph(const GlyphDef *glyph, float x, float y)
{
    for (int i = 0; i < glyph->count; i++) {
        if (inside_prim(&glyph->prims[i], x, y)) {
            return true;
        }
    }
    return false;
}

/* ---- Colours ----------------------------------------------------------------------- */

#define INK 0x0a1230u

static uint32_t mix(uint32_t a, uint32_t b, float t)
{
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    uint32_t out = 0;
    for (int shift = 16; shift >= 0; shift -= 8) {
        const float ca = (float)((a >> shift) & 0xffu);
        const float cb = (float)((b >> shift) & 0xffu);
        out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << shift;
    }
    return out;
}

typedef struct Stop {
    float at;
    uint32_t rgb;
} Stop;

/* A vertical ramp through `count` stops, `u` from 0 (top) to 1 (bottom). */
static uint32_t ramp(const Stop *stops, int count, float u)
{
    if (u <= stops[0].at) {
        return stops[0].rgb;
    }
    int i = 1;
    while (i < count - 1 && u > stops[i].at) {
        i++;
    }
    const float span = stops[i].at - stops[i - 1].at;
    const float t = span > 0.0f ? (u - stops[i - 1].at) / span : 1.0f;
    return mix(stops[i - 1].rgb, stops[i].rgb, t > 1.0f ? 1.0f : t);   /* past the last stop: it */
}

/* The chrome look: bright sky, a hard horizon, a reflection of the ground below. */
static const Stop k_ice_face[] = {
    { 0.00f, 0xffffff }, { 0.28f, 0xe6f4ff }, { 0.50f, 0x9ad0ff },
    { 0.515f, 0x1d3f93 }, { 0.70f, 0x3f86d6 }, { 0.88f, 0x9fe0ff }, { 1.00f, 0xe8fbff }
};
static const Stop k_fire_face[] = {
    { 0.00f, 0xfff4c8 }, { 0.26f, 0xffc04a }, { 0.50f, 0xff5a2a },
    { 0.515f, 0x7a0a2e }, { 0.70f, 0xc81a48 }, { 0.88f, 0xff6a78 }, { 1.00f, 0xffc0b0 }
};
static const Stop k_crimson_side[] = {
    { 0.0f, 0xe0203c }, { 1.0f, 0x6e0a24 }
};
static const Stop k_blue_side[] = {
    { 0.0f, 0x3a5ad0 }, { 1.0f, 0x16206a }
};

/* ---- Building one letter ------------------------------------------------------------ */

#define GLOW_RADIUS 8
#define SNOW_MAX 4
#define ICICLE_MAX 7

typedef struct Canvas {
    int w, h;
    uint8_t *face;      /* the letter */
    uint8_t *snow;      /* snow on its tops */
    uint8_t *side;      /* the extrusion; value k = how far below the face */
    uint8_t *icicle;
    uint8_t *solid;     /* face, snow, extrusion and icicles together */
    uint8_t *outline;
} Canvas;

static int at(const Canvas *c, int x, int y)
{
    return y * c->w + x;
}

static bool has(const uint8_t *plane, const Canvas *c, int x, int y)
{
    return x >= 0 && y >= 0 && x < c->w && y < c->h && plane[at(c, x, y)] != 0;
}

static int bayer(int x, int y)
{
    static const int k_bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 },
                                       { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    return k_bayer[y & 3][x & 3];
}

/* Smooth 1-D noise in 0..1, for the drifts of snow. */
static float noise1(uint32_t seed, float x)
{
    const int i = (int)floorf(x);
    const float f = x - (float)i;
    const float a = (float)(rng_hash(seed + (uint32_t)(i * 7919)) & 255u) / 255.0f;
    const float b = (float)(rng_hash(seed + (uint32_t)((i + 1) * 7919)) & 255u) / 255.0f;
    const float s = f * f * (3.0f - 2.0f * f);
    return a + (b - a) * s;
}

static void build_letter(TitleLetter *letter, const GlyphDef *def, float scale,
                         int height, uint32_t salt)
{
    const int depth = (int)lroundf((float)height * 0.15f);          /* the extrusion */
    const int face_w = (int)ceilf(def->width * scale);
    const int margin_x = GLOW_RADIUS + 3;
    const int margin_top = GLOW_RADIUS + SNOW_MAX + 3;
    const int margin_bottom = GLOW_RADIUS + depth + ICICLE_MAX + 3;
    Canvas c = { .w = face_w + 2 * margin_x, .h = height + margin_top + margin_bottom };
    const size_t cells = (size_t)c.w * (size_t)c.h;
    uint8_t *planes = calloc(cells * 6, 1);
    letter->argb = calloc(cells, sizeof *letter->argb);
    letter->shine = calloc(cells, 1);
    if (planes == NULL || letter->argb == NULL || letter->shine == NULL) {
        free(planes);
        free(letter->argb);
        free(letter->shine);
        letter->argb = NULL;
        letter->shine = NULL;
        return;
    }
    c.face = planes;
    c.snow = planes + cells;
    c.side = planes + 2 * cells;
    c.icicle = planes + 3 * cells;
    c.solid = planes + 4 * cells;
    c.outline = planes + 5 * cells;

    /* The letter itself, sampled at the middle of each pixel. */
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < face_w; x++) {
            if (inside_glyph(def, ((float)x + 0.5f) / scale, ((float)y + 0.5f) / scale)) {
                c.face[at(&c, x + margin_x, y + margin_top)] = 1;
            }
        }
    }

    /* Snow on every top that has open sky above it (not inside a counter). */
    for (int x = 0; x < c.w; x++) {
        for (int y = 0; y < c.h; y++) {
            if (!c.face[at(&c, x, y)] || has(c.face, &c, x, y - 1)) {
                continue;
            }
            bool sky = true;
            for (int k = 1; k <= 9 && sky; k++) {
                sky = !has(c.face, &c, x, y - k);
            }
            if (!sky) {
                continue;
            }
            const float drift = noise1(salt, (float)x * 0.42f);
            const int cap = 1 + (int)(drift * (float)(SNOW_MAX - 1) + 0.5f);
            for (int k = 1; k <= cap; k++) {
                c.snow[at(&c, x, y - k)] = (uint8_t)(k == cap ? 2 : 1);   /* 2: its crown */
            }
        }
    }

    /* The solid side, straight down from the face. */
    for (int x = 0; x < c.w; x++) {
        for (int y = 0; y < c.h; y++) {
            if (!c.face[at(&c, x, y)]) {
                continue;
            }
            for (int k = 1; k <= depth && y + k < c.h; k++) {
                if (!c.face[at(&c, x, y + k)] && c.side[at(&c, x, y + k)] == 0) {
                    c.side[at(&c, x, y + k)] = (uint8_t)k;
                }
            }
        }
    }
    for (size_t i = 0; i < cells; i++) {
        c.solid[i] = (uint8_t)(c.face[i] || c.snow[i] || c.side[i]);
    }

    /* Icicles hanging from what faces down: some columns, two wide, tapering. */
    for (int x = 1; x < c.w - 2; x++) {
        for (int y = 0; y < c.h - 1; y++) {
            if (!c.solid[at(&c, x, y)] || c.solid[at(&c, x, y + 1)] ||
                !c.solid[at(&c, x + 1, y)] || c.solid[at(&c, x + 1, y + 1)]) {
                continue;
            }
            const uint32_t h = rng_hash(salt ^ ((uint32_t)x * 2654435761u));
            if (h % 7u != 0u || has(c.icicle, &c, x - 1, y + 1) ||
                has(c.icicle, &c, x - 2, y + 1)) {
                continue;
            }
            const int length = 3 + (int)((h >> 8) % 5u);
            for (int k = 1; k <= length && y + k < c.h; k++) {
                c.icicle[at(&c, x, y + k)] = 1;
                if (k < length) {
                    c.icicle[at(&c, x + 1, y + k)] = 1;
                }
            }
        }
    }
    for (size_t i = 0; i < cells; i++) {
        c.solid[i] = (uint8_t)(c.solid[i] || c.icicle[i]);
    }

    /* The outline: one pixel all round, corners included. */
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            if (c.solid[at(&c, x, y)]) {
                continue;
            }
            for (int dy = -1; dy <= 1 && !c.outline[at(&c, x, y)]; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    if (has(c.solid, &c, x + dx, y + dy)) {
                        c.outline[at(&c, x, y)] = 1;
                        break;
                    }
                }
            }
        }
    }

    /* Colour. */
    const bool fire = def->glyph == 'M' || def->glyph == 'A' || def->glyph == 'X';
    const Stop *face_ramp = fire ? k_fire_face : k_ice_face;
    const int face_stops = fire ? (int)(sizeof k_fire_face / sizeof k_fire_face[0])
                                : (int)(sizeof k_ice_face / sizeof k_ice_face[0]);
    const uint32_t halo = fire ? 0xff7a3au : 0x5aa8ffu;
    for (int y = 0; y < c.h; y++) {
        for (int x = 0; x < c.w; x++) {
            const int i = at(&c, x, y);
            uint32_t rgb = 0;
            int alpha = 0;
            int shine = 0;
            if (c.face[i]) {
                const float u = ((float)(y - margin_top) + 0.5f) / (float)height;
                rgb = ramp(face_ramp, face_stops, u);
                const bool lit = !has(c.face, &c, x, y - 1) || !has(c.face, &c, x - 1, y);
                const bool shaded = !has(c.face, &c, x, y + 1) || !has(c.face, &c, x + 1, y);
                if (lit) {
                    rgb = mix(rgb, 0xffffff, 0.55f);
                } else if (shaded) {
                    rgb = mix(rgb, INK, 0.38f);
                }
                alpha = 255;
                shine = shaded && !lit ? 110 : 255;
            } else if (c.snow[i]) {
                rgb = c.snow[i] == 2 ? 0xffffff : 0xeaf3ff;
                if (has(c.face, &c, x, y + 1)) {
                    rgb = 0xbcd4f4;                     /* its shadow on the letter */
                }
                alpha = 255;
                shine = 150;
            } else if (c.side[i]) {
                rgb = ramp(fire ? k_blue_side : k_crimson_side, 2,
                           ((float)c.side[i] - 1.0f) / (float)(depth > 1 ? depth - 1 : 1));
                if (!has(c.side, &c, x - 1, y) && !has(c.face, &c, x - 1, y)) {
                    rgb = mix(rgb, 0xffffff, 0.18f);    /* its lit left edge */
                }
                alpha = 255;
            } else if (c.icicle[i]) {
                rgb = !has(c.icicle, &c, x - 1, y) ? 0xffffff
                    : (!has(c.icicle, &c, x + 1, y) ? 0x9cc4f0 : 0xd8ecff);
                alpha = 255;
                shine = 90;
            } else if (c.outline[i]) {
                rgb = INK;
                alpha = 255;
            } else {
                /* The halo: dithered, thinning out with the distance. */
                float nearest = (float)(GLOW_RADIUS + 1);
                for (int dy = -GLOW_RADIUS; dy <= GLOW_RADIUS; dy++) {
                    for (int dx = -GLOW_RADIUS; dx <= GLOW_RADIUS; dx++) {
                        if (has(c.solid, &c, x + dx, y + dy)) {
                            const float d = sqrtf((float)(dx * dx + dy * dy));
                            nearest = d < nearest ? d : nearest;
                        }
                    }
                }
                if (nearest <= (float)GLOW_RADIUS) {
                    const float f = 1.0f - nearest / (float)(GLOW_RADIUS + 1);
                    const float level = f * f * 0.9f;
                    if ((float)bayer(x, y) / 16.0f < level) {
                        rgb = halo;
                        alpha = 120;
                    }
                }
            }
            letter->argb[i] = ((uint32_t)alpha << 24) | rgb;
            letter->shine[i] = (uint8_t)shine;
        }
    }
    letter->w = c.w;
    letter->h = c.h;
    letter->face_x = margin_x;
    letter->face_y = margin_top;
    free(planes);
}

/* ---- The whole title ---------------------------------------------------------------- */

bool title_build(Title *title, int height)
{
    return title_build_text(title, height, "BERNIE MAX");
}

bool title_build_text(Title *title, int height, const char *text)
{
    if (title == NULL) {
        return false;
    }
    memset(title, 0, sizeof *title);
    if (text == NULL) {
        return false;
    }
    title->height = height < TITLE_MIN_HEIGHT ? TITLE_MIN_HEIGHT
                  : (height > TITLE_MAX_HEIGHT ? TITLE_MAX_HEIGHT : height);
    const float scale = (float)title->height / DESIGN_H;

    float pen = 0.0f;
    for (const char *c = text; *c != '\0'; c++) {
        if (*c == ' ') {
            pen += SPACE_W * scale;
            continue;
        }
        const GlyphDef *def = glyph_for(*c);
        if (def == NULL || title->count >= TITLE_MAX_LETTERS) {
            continue;
        }
        TitleLetter *letter = &title->letters[title->count];
        letter->glyph = *c;
        letter->word = *c == 'M' || *c == 'A' || *c == 'X' ? 1 : 0;
        build_letter(letter, def, scale, title->height,
                     rng_hash((uint32_t)(*c) * 40503u + (uint32_t)title->count * 977u));
        if (letter->argb == NULL) {
            title_free(title);
            return false;
        }
        const int x = (int)lroundf(pen);
        letter->x = x - letter->face_x;
        letter->y = -letter->face_y;
        title->count++;
        pen += (def->width + LETTER_GAP) * scale;
        title->width = (int)lroundf(pen - LETTER_GAP * scale);
    }
    title->top = SNOW_MAX + 1;
    title->bottom = (int)lroundf((float)title->height * 0.15f) + ICICLE_MAX + 1;
    return true;
}

void title_free(Title *title)
{
    for (int i = 0; i < title->count; i++) {
        free(title->letters[i].argb);
        free(title->letters[i].shine);
    }
    memset(title, 0, sizeof *title);
}

/* ---- The shine ------------------------------------------------------------------------ */

#define SHINE_FIRST_SECONDS 2.4f    /* the first sweep, after the entrance */
#define SHINE_PERIOD_SECONDS 5.0f   /* then one every so often */
#define SHINE_RUN_SECONDS 1.05f     /* and each takes this long */

float title_shine(const Title *title, float time, int x, int y)
{
    const float since = time - SHINE_FIRST_SECONDS;
    if (since < 0.0f) {
        return 0.0f;
    }
    const float run = SHINE_RUN_SECONDS;
    const float phase = fmodf(since, SHINE_PERIOD_SECONDS);
    if (phase > run) {
        return 0.0f;
    }
    const float span = (float)title->width + 0.8f * (float)title->height + 60.0f;
    const float centre = -30.0f + span * (phase / run);
    const float u = (float)x + 0.8f * (float)y;
    const float main = 1.0f - fabsf(u - centre) / 7.0f;
    const float echo = 0.55f * (1.0f - fabsf(u - (centre - 15.0f)) / 3.0f);
    const float v = main > echo ? main : echo;
    return v > 0.0f ? (v > 1.0f ? 1.0f : v) : 0.0f;
}

bool title_letter_at(const Title *title, int index, float time, uint32_t *out)
{
    const TitleLetter *letter = &title->letters[index];
    const size_t cells = (size_t)letter->w * (size_t)letter->h;
    memcpy(out, letter->argb, cells * sizeof *out);
    bool touched = false;
    for (int y = 0; y < letter->h; y++) {
        for (int x = 0; x < letter->w; x++) {
            const size_t i = (size_t)y * (size_t)letter->w + (size_t)x;
            if (letter->shine[i] == 0) {
                continue;
            }
            const float v = title_shine(title, time, letter->x + x, letter->y + y) *
                            (float)letter->shine[i] / 255.0f;
            if (v > 0.0f) {
                const uint32_t a = out[i] & 0xff000000u;
                out[i] = a | mix(out[i] & 0xffffffu, 0xffffffu, 0.9f * v);
                touched = true;
            }
        }
    }
    return touched;
}
