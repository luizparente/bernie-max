#include "render/render_menu.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/paint.h"
#include "render/render.h"
#include "render/text.h"

/* ---- Colours ------------------------------------------------------------------- */

#define INK         0x0a1230u
#define GOLD        0xffd23fu
#define CREAM       0xfff6e9u
#define CYAN        0x3ff2ffu
#define RED         0xc4122fu
#define DARK_RED    0x6e0a22u

/* ---- Small helpers --------------------------------------------------------------- */

static void fill(SDL_Renderer *renderer, int x, int y, int w, int h, uint32_t rgb,
                 int alpha)
{
    SDL_SetRenderDrawBlendMode(renderer, alpha < 255 ? SDL_BLENDMODE_BLEND
                                                     : SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb),
                           (Uint8)rgb_b(rgb), (Uint8)alpha);
    const SDL_Rect box = { x, y, w, h };
    SDL_RenderFillRect(renderer, &box);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* Fraction of `seconds` since `start` has passed, 0..1. */
static float progress(float now, float start, float seconds)
{
    return clampf((now - start) / seconds, 0.0f, 1.0f);
}

/* A blinking thing is on for half of each `period`. */
static bool blink_on(float time, float period)
{
    return fmodf(time, period) < period / 2.0f;
}

/* Fills a style's rows from the top colour to the bottom one. */
static TextStyle gradient(const uint32_t rows[FONT_H], uint32_t outline,
                          uint32_t extrude, int depth)
{
    TextStyle style = { .top = 0, .top_edge = false, .outline = outline,
                        .outlined = true, .extrude = extrude, .depth = depth,
                        .alpha = 255 };
    for (int row = 0; row < FONT_H; row++) {
        style.face[row] = rows[row];
    }
    return style;
}

/* A bordered panel: a gold line, a dark one and a red one outside, like the arcade's. */
static void draw_panel(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    fill(renderer, x - 3, y - 3, w + 6, h + 6, RED, 255);
    fill(renderer, x - 2, y - 2, w + 4, h + 4, INK, 255);
    fill(renderer, x - 1, y - 1, w + 2, h + 2, GOLD, 255);
    fill(renderer, x, y, w, h, INK, 255);
}

/* ---- The title ------------------------------------------------------------------- */

static const uint32_t k_gold_rows[FONT_H] = { 0xfff3a0, 0xfff3a0, 0xffd23f, 0xffd23f,
                                              0xffc02f, 0xff9e2c, 0xff9e2c };

/* The letters' height, by how wide the screen is. */
static int title_height_for(int view_w)
{
    return view_w >= 440 ? 38 : (view_w >= 320 ? 34 : 28);
}

bool menu_art_create(MenuArt *art, SDL_Renderer *renderer, int view_w)
{
    memset(art, 0, sizeof *art);
    art->view_w = view_w;
    if (!title_build(&art->title, title_height_for(view_w))) {
        return false;
    }
    size_t biggest = 0;
    for (int i = 0; i < art->title.count; i++) {
        const TitleLetter *letter = &art->title.letters[i];
        const size_t cells = (size_t)letter->w * (size_t)letter->h;
        biggest = cells > biggest ? cells : biggest;
        art->letters[i] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                            SDL_TEXTUREACCESS_STATIC, letter->w, letter->h);
        if (art->letters[i] == NULL ||
            SDL_UpdateTexture(art->letters[i], NULL, letter->argb, letter->w * 4) != 0) {
            menu_art_destroy(art);
            return false;
        }
        SDL_SetTextureBlendMode(art->letters[i], SDL_BLENDMODE_BLEND);
    }
    art->scratch = malloc(biggest * sizeof *art->scratch);
    if (art->scratch == NULL) {
        menu_art_destroy(art);
        return false;
    }
    return true;
}

void menu_art_destroy(MenuArt *art)
{
    for (int i = 0; i < TITLE_MAX_LETTERS; i++) {
        if (art->letters[i] != NULL) {
            SDL_DestroyTexture(art->letters[i]);
        }
    }
    free(art->scratch);
    title_free(&art->title);
    memset(art, 0, sizeof *art);
}

/* How far above its place a letter is `t` seconds after it was let go: it drops
 * and bounces twice, each lower. */
static int drop_offset(float t, int fall)
{
    if (t < 0.0f) {
        return -fall;
    }
    if (t < 0.40f) {
        const float u = 1.0f - t / 0.40f;
        return -(int)(u * u * (float)fall);
    }
    if (t < 0.62f) {
        return -(int)(sinf((t - 0.40f) / 0.22f * 3.14159265f) * 9.0f);
    }
    if (t < 0.76f) {
        return -(int)(sinf((t - 0.62f) / 0.14f * 3.14159265f) * 3.0f);
    }
    return 0;
}

/* A four-point glint of white, `size` pixels long each way. */
static void draw_glint(SDL_Renderer *renderer, int x, int y, int size, int alpha)
{
    fill(renderer, x, y, 1, 1, 0xffffff, alpha);
    for (int k = 1; k <= size; k++) {
        const int a = alpha * (size + 1 - k) / (size + 1);
        fill(renderer, x - k, y, 1, 1, 0xffffff, a);
        fill(renderer, x + k, y, 1, 1, 0xffffff, a);
        fill(renderer, x, y - k, 1, 1, 0xffffff, a);
        fill(renderer, x, y + k, 1, 1, 0xffffff, a);
    }
}

/* Where the subtitle goes (its top), under a title that starts at `top`. */
static int subtitle_y(const MenuArt *art, int top)
{
    return top + art->title.height + (int)lroundf((float)art->title.height * 0.15f) + 5;
}

static void draw_title(SDL_Renderer *renderer, MenuArt *art, int view_w, float time)
{
    const Title *title = &art->title;
    const int top = 9;
    const int x0 = (view_w - title->width) / 2;

    for (int i = 0; i < title->count; i++) {
        const TitleLetter *letter = &title->letters[i];
        const float t = time - 0.10f - (float)i * 0.085f;       /* since this one was let go */
        if (t < 0.0f) {
            continue;
        }
        /* The shine, touched into the texture only while it is passing. */
        const bool touched = title_letter_at(title, i, time, art->scratch);
        if (touched) {
            SDL_UpdateTexture(art->letters[i], NULL, art->scratch, letter->w * 4);
            art->lit[i] = true;
        } else if (art->lit[i]) {
            SDL_UpdateTexture(art->letters[i], NULL, letter->argb, letter->w * 4);
            art->lit[i] = false;
        }
        const SDL_Rect dst = { x0 + letter->x, top + letter->y + drop_offset(t, 90),
                               letter->w, letter->h };
        SDL_RenderCopy(renderer, art->letters[i], NULL, &dst);

        /* Where it lands: a burst of snow flung out along the ground of the letter. */
        if (t >= 0.40f && t < 0.80f) {
            const float u = (t - 0.40f) / 0.40f;
            const int base_y = top + title->height + 3;
            const int middle = x0 + letter->x + letter->face_x + (letter->w - 2 * letter->face_x) / 2;
            for (int k = -3; k <= 3; k++) {
                if (k == 0) {
                    continue;
                }
                const int dx = (int)((float)k * (5.0f + 9.0f * u));
                const int dy = -(int)(sinf(u * 3.14159265f) * (float)(4 + abs(k) * 2));
                fill(renderer, middle + dx, base_y + dy, 2, 2, 0xffffff,
                     (int)((1.0f - u) * 230.0f));
            }
        }
    }

    /* Glints twinkling on the letters' tops, each in its own rhythm. */
    if (time > 1.4f) {
        for (int i = 0; i < title->count; i++) {
            const TitleLetter *letter = &title->letters[i];
            const float period = 2.3f + 0.37f * (float)i;
            const float phase = fmodf(time + 0.9f * (float)i, period) / period;
            if (phase > 0.22f) {
                continue;
            }
            const float b = sinf(phase / 0.22f * 3.14159265f);
            const int gx = x0 + letter->x + letter->face_x + 3 + (i * 7) % (letter->w - 2 * letter->face_x - 4);
            const int gy = top + 2 + (i % 3) * 3;
            draw_glint(renderer, gx, gy, 1 + (int)(b * 4.0f), (int)(b * 255.0f));
        }
    }

    /* "and the Rescue of Santa Claus": slanted gold, climbing a little to the right,
     * rising into place under the title a moment after it has landed. */
    const float rise = progress(time, 1.0f, 0.4f);
    if (rise <= 0.0f) {
        return;
    }
    const char *const small_text = "AND THE";
    const char *const big_text = "RESCUE OF SANTA CLAUS";
    const int big = (text_width(small_text, 1) + 7 + text_width(big_text, 2) + 16 <= view_w)
                        ? 2 : 1;
    const int small_w = text_width(small_text, 1);
    const int big_w = text_width(big_text, big);
    const int gap = 4 * big;
    const int sx = (view_w - (small_w + gap + big_w)) / 2;
    const int sy = subtitle_y(art, top) + (int)((1.0f - rise) * 10.0f);
    const int climb = big_w / 56;                                /* the tilt, in pixels */

    TextStyle small = text_style_plain(INK, CREAM, 0xffffff);
    small.alpha = (int)(rise * 255.0f);
    small.depth = 1;
    small.extrude = DARK_RED;
    small.slant = 0.3f;
    TextStyle gold = gradient(k_gold_rows, INK, DARK_RED, big > 1 ? 2 : 1);
    gold.alpha = small.alpha;
    gold.slant = 0.3f;
    const int length = (int)strlen(big_text);
    for (int i = 0; small_text[i] != '\0'; i++) {
        text_draw_glyph(renderer, small_text[i], sx + i * FONT_ADVANCE,
                        sy + (FONT_H * big - FONT_H) + climb + 1, 1.0f, &small);
    }
    for (int i = 0; i < length; i++) {
        const int lift = climb * (i + 1) / length;
        text_draw_glyph(renderer, big_text[i], sx + small_w + gap + i * FONT_ADVANCE * big,
                        sy + climb - lift, (float)big, &gold);
    }
}

/* ---- The staircase's labels ------------------------------------------- */

static void draw_labels(SDL_Renderer *renderer, const SpriteSheet *sheet,
                        const Menu *menu, int origin_x, float time)
{
    for (int item = 0; item < MENU_ITEM_COUNT; item++) {
        const Rect slab = menu_slab(menu, item);
        const int x = origin_x + (int)slab.x;
        const int y = (int)slab.y;
        const bool selected = item == menu->selected && menu->screen == MENU_SCREEN_MAIN;
        const float shown = progress((float)menu->ticks / (float)TICKS_PER_SECOND,
                                     0.35f + 0.12f * (float)item, 0.25f);
        if (shown <= 0.0f) {
            continue;
        }
        const char *label = menu_label(item);
        const int label_w = text_width(label, 1);
        const int tx = x + ((int)slab.w - label_w) / 2;
        const int ty = y + 5;

        if (selected) {
            /* A warm wash over the brick, and a glow that breathes. */
            const float breathe = 0.5f + 0.5f * sinf(time * 4.0f);
            fill(renderer, x, y, (int)slab.w, (int)slab.h, GOLD, 34 + (int)(26.0f * breathe));
            lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x + (int)slab.w / 2,
                          y + 8, 110 + (int)(60.0f * breathe));
        }
        TextStyle style = selected
            ? text_style_plain(0x2a0a14, GOLD, 0xfff3a8)
            : text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
        style.alpha = (int)(shown * 255.0f);
        text_draw(renderer, label, tx, ty, 1, &style);

        if (selected && blink_on(time, 0.8f)) {
            const TextStyle arrow = text_style_plain(0x2a0a14, 0xff3b52, 0xff8a8a);
            text_draw_glyph(renderer, '>', x + 5, ty, 1.0f, &arrow);
            text_draw_glyph(renderer, '<', x + (int)slab.w - 5 - FONT_W, ty, 1.0f, &arrow);
        }
    }
}

/* ---- The controls page ------------------------------------------ */

static void draw_how_to_play(SDL_Renderer *renderer, const Menu *menu, int view_w,
                             float time)
{
    const float open = clampf((float)menu->page_ticks / 10.0f, 0.0f, 1.0f);
    fill(renderer, 0, 0, view_w, SCREEN_H, 0x02040c, (int)(open * 170.0f));

    int keys_w = 0;
    int action_w = 0;
    for (int line = 0; line < MENU_HELP_LINES; line++) {
        const char *keys;
        const char *action;
        menu_help_line(line, &keys, &action);
        keys_w = (int)fmaxf((float)keys_w, (float)text_width(keys, 1));
        action_w = (int)fmaxf((float)action_w, (float)text_width(action, 1));
    }
    const int pitch = 12;
    const int gap = 14;
    const int pad = 12;
    const int title_h = 22;
    const int w = keys_w + gap + action_w + 2 * pad;
    const int full_h = title_h + MENU_HELP_LINES * pitch + 22 + pad;
    const int h = 8 + (int)((float)(full_h - 8) * open);
    const int x = (view_w - w) / 2;
    const int y = (SCREEN_H - full_h) / 2;
    draw_panel(renderer, x, y + (full_h - h) / 2, w, h);
    if (open < 1.0f) {
        return;
    }

    const char *heading = "HOW TO PLAY";
    TextStyle head = gradient(k_gold_rows, INK, DARK_RED, 1);
    text_draw(renderer, heading, (view_w - text_width(heading, 2)) / 2, y + 8, 2, &head);

    TextStyle keys_style = text_style_plain(INK, GOLD, GOLD);
    keys_style.outlined = false;
    keys_style.top_edge = false;
    TextStyle action_style = keys_style;
    for (int row = 0; row < FONT_H; row++) {
        action_style.face[row] = CREAM;
    }
    for (int line = 0; line < MENU_HELP_LINES; line++) {
        const char *keys;
        const char *action;
        menu_help_line(line, &keys, &action);
        const int ly = y + title_h + 10 + line * pitch;
        text_draw(renderer, keys, x + pad, ly, 1, &keys_style);
        text_draw(renderer, action, x + pad + keys_w + gap, ly, 1, &action_style);
    }
    if (blink_on(time, 1.0f)) {
        TextStyle cyan = keys_style;
        for (int row = 0; row < FONT_H; row++) {
            cyan.face[row] = CYAN;
        }
        const char *back = "ENTER > BACK";
        text_draw(renderer, back, (view_w - text_width(back, 1)) / 2,
                  y + full_h - pad - 4, 1, &cyan);
    }
}

void render_pause(SDL_Renderer *renderer, int view_w, const Pause *pause)
{
    const float time = (float)pause->ticks / (float)TICKS_PER_SECOND;
    const float open = clampf((float)pause->ticks / 8.0f, 0.0f, 1.0f);
    fill(renderer, 0, 0, view_w, SCREEN_H, 0x02040c, (int)(open * 170.0f));

    const int pitch = 16;
    const int w = 128;
    const int full_h = 64 + pitch * (PAUSE_ITEM_COUNT - 1);
    const int h = 8 + (int)((float)(full_h - 8) * open);
    const int x = (view_w - w) / 2;
    const int y = (SCREEN_H - full_h) / 2;
    draw_panel(renderer, x, y + (full_h - h) / 2, w, h);
    if (open < 1.0f) {
        return;
    }

    const char *heading = "PAUSED";
    const TextStyle head = gradient(k_gold_rows, INK, DARK_RED, 1);
    text_draw(renderer, heading, (view_w - text_width(heading, 2)) / 2, y + 8, 2, &head);

    for (int item = 0; item < PAUSE_ITEM_COUNT; item++) {
        const bool selected = item == pause->selected;
        const char *label = pause_label(item);
        const int ly = y + 30 + item * pitch;
        const TextStyle style = selected ? text_style_plain(0x2a0a14, GOLD, 0xfff3a8)
                                         : text_style_plain(0x14204a, 0xe3f1ff, 0xffffff);
        text_draw(renderer, label, (view_w - text_width(label, 1)) / 2, ly, 1, &style);
        if (selected && blink_on(time, 0.8f)) {
            const TextStyle arrow = text_style_plain(0x2a0a14, 0xff3b52, 0xff8a8a);
            text_draw_glyph(renderer, '>', x + 12, ly, 1.0f, &arrow);
            text_draw_glyph(renderer, '<', x + w - 12 - FONT_W, ly, 1.0f, &arrow);
        }
    }
    TextStyle cyan = text_style_plain(INK, CYAN, CYAN);
    cyan.outlined = false;
    cyan.top_edge = false;
    const char *hint = "ESC > CONTINUE";
    if (blink_on(time, 1.0f)) {
        text_draw(renderer, hint, (view_w - text_width(hint, 1)) / 2,
                  y + full_h - 14, 1, &cyan);
    }
}

/* ---- The frame ------------------------------------------------------------------------ */

void render_fade(SDL_Renderer *renderer, int view_w, float amount)
{
    if (amount > 0.0f) {
        fill(renderer, 0, 0, view_w, SCREEN_H, 0x000000,
             (int)(clampf(amount, 0.0f, 1.0f) * 255.0f));
    }
}

void render_menu(SDL_Renderer *renderer, const SpriteSheet *sheet, const Menu *menu,
                 const Fx *fx, MenuArt *art)
{
    const int view_w = sheet->view_w;
    const int origin_x = -(int)lroundf(menu->world.camera.x);
    const float time = fx->time;

    render_world(renderer, sheet, &menu->world, fx);
    draw_labels(renderer, sheet, menu, origin_x, time);
    draw_title(renderer, art, view_w, (float)menu->ticks / (float)TICKS_PER_SECOND);
    if (menu->screen == MENU_SCREEN_HOW_TO_PLAY) {
        draw_how_to_play(renderer, menu, view_w, time);
    }
    render_fade(renderer, view_w, menu_fade(menu));
}
