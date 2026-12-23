/*
 * draw_zombie.[ch] - See draw_zombie.h. Back to front: the far arm, the trunk, the head, the near arm, then the earth it came out of. The head, trunk and hands are
 * hand-pixelled (zombie_art.h); the arms are jointed limbs, so that it hauls itself along smoothly. The forest's evil red eyes.
 */
#include "render/draw_zombie.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/zombie_art.h"

#define OUTLINE 0x14101c
#define RIM 50
#define RADIUS 40
#define RISE 17.0f

#define SKIN 0x8fc47a
#define SKIN_DEEP 0x5c8a62
#define COAT 0x8a5a3c
#define COAT_DEEP 0x60382c
#define EARTH 0x1c1222
#define EARTH_MID 0x2c1c2e
#define EARTH_LIT 0x46303e

#define NECK_X 6.0f             /* the neck, ahead of and above the ground under its shoulders */
#define NECK_Y (-11.0f)
#define BLINK_EVERY 2.6f
#define BLINK_FOR 0.14f

#define P(x, y) toon_pt((x), (y))

/* The point, never under the ground. */
static ToonPt over(float x, float y)
{
    return P(x, minf(y, -1.0f));
}

static void part(ZombiePart which, float x, float y, int group)
{
    toon_stamp(zombie_art(which), P(x, y), false, group);
}

/* An arm reaching along the ground: `reach` 0 drawn back under its chest .. 1 flung out ahead, lifting as it goes; the far one is in shadow. */
static void arm(float shoulder_x, float shoulder_y, float reach, float lift, bool far)
{
    const float base = far ? 10.0f : 8.0f, span = far ? 9.0f : 11.0f;
    const float wrist_x = base + span * reach, wrist_y = minf(-3.0f - lift, -3.0f);
    const ToonPt shoulder = over(shoulder_x, shoulder_y);
    const ToonPt elbow = over((shoulder_x + wrist_x) / 2.0f - 2.5f, (shoulder_y + wrist_y) / 2.0f - 5.0f);
    toon_limb(shoulder, elbow, 3.4f, 2.6f, far ? COAT_DEEP : COAT, TOON_ROUND, TOON_NEW);
    toon_gap_tip(shoulder, elbow, 3.4f);
    toon_limb(elbow, over(wrist_x, wrist_y), 2.1f, 1.7f, far ? SKIN_DEEP : SKIN, TOON_ROUND, TOON_NEW);
    toon_limb(elbow, P(elbow.x + 1.0f, elbow.y + 1.0f), 2.8f, 2.6f, far ? COAT_DEEP : COAT, TOON_ROUND, TOON_JOIN);      /* the ragged cuff */
    toon_gap_tip(elbow, over(wrist_x, wrist_y), 2.8f);
    part(far ? ZOMBIE_HAND_FAR : ZOMBIE_HAND, wrist_x, wrist_y, TOON_NEW);
    toon_gap(over(wrist_x, wrist_y), 1.6f);
}

/* The head: skull, jaw, the great eye and the small, a heavy brow, a nose, an ear and a mat of hair. */
static void head(float x, float y, float clock, float loll)
{
    const float chew = 0.5f + 0.5f * sinf(clock * 5.0f) + 0.2f * loll;
    const float blink = clock - BLINK_EVERY * floorf(clock / BLINK_EVERY);
    part(ZOMBIE_SKULL, x, y, TOON_NEW);
    part(chew > 0.72f ? ZOMBIE_JAW_GAPE : (chew > 0.3f ? ZOMBIE_JAW_OPEN : ZOMBIE_JAW_SHUT), x, y, TOON_JOIN);
    part(blink < BLINK_FOR ? ZOMBIE_EYES_BLINK : ZOMBIE_EYES, x, y, TOON_JOIN);
    part(ZOMBIE_BROW, x, y, TOON_JOIN);
    part(ZOMBIE_NOSE, x, y, TOON_NEW);
    part(ZOMBIE_EAR, x, y, TOON_NEW);
    part(ZOMBIE_HAIR, x, y, TOON_NEW);
}

static void earth(float rise, float clock)
{
    const float heave = rise < 1.0f ? sinf(clock * 30.0f) * 0.7f : 0.0f;
    toon_ellipse(P(-6.0f, 0.5f), 15.0f + heave, 4.6f, 0.0f, EARTH_MID, TOON_FLAT, TOON_NEW);
    toon_ellipse(P(4.0f, 0.5f), 10.0f, 3.6f + heave, 0.0f, EARTH_MID, TOON_FLAT, TOON_JOIN);
    static const float k_pebble[7][2] = { { -15.0f, -1.5f }, { -10.0f, -2.5f }, { -9.0f, -2.5f }, { -2.0f, -1.5f }, { 3.0f, -2.5f }, { 8.0f, -1.5f }, { -5.0f, -3.5f } };
    for (int i = 0; i < 7; i++) {
        toon_dot(P(k_pebble[i][0], k_pebble[i][1]), i % 2 == 0 ? EARTH_LIT : EARTH, TOON_JOIN);
    }
    static const float k_clod[5][3] = { { -21.0f, -1.5f, 2.2f }, { -17.0f, -4.0f, 1.3f }, { 13.0f, -1.5f, 2.0f }, { -12.0f, -6.0f, 1.2f }, { 12.0f, -7.0f, 1.1f } };
    for (int i = 0; i < (rise < 1.0f ? 5 : 2); i++) {                    /* thrown about while it digs, two left lying */
        const float up = rise < 1.0f ? fabsf(sinf(clock * 17.0f + (float)i * 2.0f)) * 6.0f * (1.0f - rise) : 0.0f;
        toon_ball(P(k_clod[i][0], (rise < 1.0f ? k_clod[i][1] : -1.5f) - up), k_clod[i][2], EARTH_LIT, TOON_NEW);
    }
}

void draw_zombie(SDL_Renderer *renderer, const ZombieRig *zombie, int x, int y, int dir)
{
    const float rise = clampf(zombie->rise, 0.0f, 1.0f);
    const float sink = (1.0f - rise) * 24.0f;               /* how far it still is under */
    const float pull = 0.5f + 0.5f * sinf(zombie->crawl), other = 1.0f - pull;
    const float bob = -1.6f * fabsf(cosf(zombie->crawl));
    toon_begin(RADIUS, RISE, (ToonStance){ dir, 1.0f, 1.0f, 0.0f });
    if (rise > 0.45f) {
        arm(0.0f, -13.0f + sink + bob, other * rise, 3.0f * fabsf(cosf(zombie->crawl)), true);
    } else if (rise > 0.1f) {
        /* At first only a hand, groping up out of the earth. */
        const float up = 4.0f + 22.0f * rise + 1.5f * sinf(zombie->clock * 12.0f);
        const float wave = 1.5f * sinf(zombie->clock * 7.0f);
        toon_limb(over(8.0f, -1.0f), over(8.0f + wave, -up), 2.6f, 2.0f, SKIN, TOON_ROUND, TOON_NEW);
        part(ZOMBIE_HAND_UP, 8.0f + wave, -up, TOON_JOIN);
    }
    if (rise > 0.25f) {
        part(ZOMBIE_TATTERS, 0.0f, sink, TOON_NEW);                          /* the torn end it drags, the knob of its spine */
        part(ZOMBIE_TRUNK, 0.0f, sink + bob * 0.5f, TOON_NEW);
        const float loll = sinf(zombie->crawl * 0.5f + 1.0f);
        head(NECK_X, NECK_Y + sink + bob, zombie->clock, loll);
        arm(-4.0f, -11.0f + sink + bob, pull * rise, 3.0f * fabsf(sinf(zombie->crawl)), false);
    }
    if (zombie->loose) {
        toon_end(renderer, x, y, OUTLINE, RIM);
        return;
    }
    earth(rise, zombie->clock);
    /* It stands on the floor: neither the heap nor its ink goes below the ground line. */
    const SDL_Rect above = { x - 2 * RADIUS, y - 4 * RADIUS, 4 * RADIUS, 4 * RADIUS };
    SDL_RenderSetClipRect(renderer, &above);
    toon_end(renderer, x, y, OUTLINE, RIM);
    SDL_RenderSetClipRect(renderer, NULL);
}
