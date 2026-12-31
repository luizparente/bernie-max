/*
 * check_creatures.c - Every creature of tests/foes.h is asked every class rule the user has stated: his blow and his sister's strike it, he bounces and it is
 * heard, a snowball (where there is snow), the boomerang and a fireball strike it, the Icy Sword freezes it, and unless it is listed as one that stays, it is thrown at once and never
 * vanishes on screen. And every header in include/npc/ is a creature of that table or is named below with the reason it is not.
 */
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../foes.h"
#include "../test.h"
#include "checks.h"
#include "core/tuning.h"
#include "items/boomerang.h"
#include "items/fireball.h"
#include "painters.h"
#include "player/projectile.h"
#include "sound/sfx.h"
#include "sound/synth.h"
#include "world/game_claire.h"
#include "world/levelgen.h"

/* include/npc/ headers that are not a creature he can strike. */
static const struct {
    const char *name;
    const char *why;
} k_exempt[] = {
    { "bird", "it strikes the plane; he does not strike it" },
    { "witch", "a cameo with no hit box" },
    { "claire", "his sister" },
    { "companion", "what those who go along with him share" },
    { "dog_path", "the way his dog takes" },
    { "barney_frame", "the pictures of his dog" },
    { "barney", "his dog" },
    { "villager", "the trapped friends: freed, not struck (every captive is in check_props.c)" },
    { "snowman", "scenery that throws: it cannot be struck" },
    { "tank", "a boss with rules of its own (tests/test_tank.c)" },
    { "witch_boss", "a boss with rules of its own: a blow counts while she is dizzy, else her ward rings it off (tests/test_finale.c)" },
    { "bone_ground", "a helper" }, { "enemy_ramp", "a helper" }, { "fling", "a helper" }, { "freeze", "a helper" },
    { "skeleton_fall", "a helper" }, { "wake", "a helper" }, { "worm_colour", "a helper" },
};

/* Creatures his one punch does not throw off the screen; every other one is watched leaving. */
static const char *const k_stays[] = {
    "golem", "ice_knight", "brute", "walrus", "crusher", "cannoneer", "chugger", "gargoyle", "geyser_toad", "glass_sentinel",       /* several blows */
    "wanderer", "swordsman", "archer",                                                /* skeletons: they break up and get up again */
    "burrower", "sealion", "jumper", "roller",                                        /* goes under, is stunned where it is, goes back in its box, pops */
};

#define THROWN_WITHIN_TICKS 8                  /* "at once" */
#define THROWN_MIN_PX 6
#define THROWN_WATCH_TICKS 600
#define EDGE_PX 16                             /* a picture last seen this close to an edge left the screen */

typedef enum Blow { BLOW_FIST, BLOW_CLAIRE, BLOW_SNOWBALL, BLOW_BOOMERANG, BLOW_FIREBALL, BLOW_SWORD } Blow;

#define SWING_TIMER (PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f)

/* A world with the creature standing right where his fist (or, for her, hers) will be; `box` is that place. Nobody is swinging yet. */
static void stand_up(Game *game, int kind, Blow blow, bool with_foe, Rect *box)
{
    foe_world(game, kind);
    Player *striker = blow == BLOW_CLAIRE ? &game->claire.player : &game->player;
    game->claire.present = blow == BLOW_CLAIRE;
    striker->facing = FACING_RIGHT;
    if (blow == BLOW_SWORD) {
        game->player.sword_hits = ICY_SWORD_HITS;
    }
    striker->punch_timer = SWING_TIMER;
    if (blow == BLOW_CLAIRE) {
        (void)game_claire_fist(game, box, NULL);
    } else {
        (void)player_fist_rect(striker, box);
    }
    striker->punch_timer = 0.0f;
    if (with_foe) {
        put_foe_under_fist(game, kind, *box);
    }
}

/* Lands the blow and runs a few ticks: was the creature ever struck? */
static bool land(Game *game, int kind, Blow blow, Rect box)
{
    if (blow == BLOW_SNOWBALL || blow == BLOW_BOOMERANG || blow == BLOW_FIREBALL) {
        game->player.body.pos.x -= 80.0f;                   /* out of the way: only what flies can reach it */
    }
    switch (blow) {
    case BLOW_SNOWBALL:
        (void)projectile_spawn(&game->projectiles, &game->map, &game->debris, (Vec2){ box.x, box.y + box.h / 2.0f - 2.0f }, FACING_RIGHT);
        break;
    case BLOW_BOOMERANG:
        game->player.has_boomerang = true;
        boomerang_launch(&game->player.boomerang, (Vec2){ box.x - 8.0f, box.y + box.h / 2.0f }, 1);
        break;
    case BLOW_FIREBALL:
        (void)fireball_launch(&game->fireball, (Vec2){ box.x - 8.0f, box.y }, 1);
        break;
    case BLOW_CLAIRE: game->claire.player.punch_timer = SWING_TIMER; break;
    default: game->player.punch_timer = SWING_TIMER; break;
    }
    bool struck = false;
    for (int i = 0; i < 8 && !struck; i++) {
        game_update(game, &(Input){ 0 });
        struck = blow != BLOW_SWORD && foe_struck(game, kind);
    }
    return struck;
}

static float frozen_of(const Game *game, int kind)
{
    switch (kind) {
    case FOE_PENGUIN: return game->penguins.items[0].frozen;
    case FOE_BAT: return game->bats.items[0].frozen;
    case FOE_BURROWER: return game->burrowers.items[0].frozen;
    case FOE_GULL: return game->gulls.items[0].frozen;
    case FOE_SEALION: return game->sealions.items[0].frozen;
    case FOE_GRUNT: return game->grunts.items[0].frozen;
    case FOE_SNIPER: return game->snipers.items[0].frozen;
    case FOE_CRUSHER: return game->crushers.items[0].frozen;
    case FOE_WANDERER: return game->pass.wanderers.items[0].frozen;
    case FOE_SWORDSMAN: return game->pass.swordsmen.items[0].frozen;
    case FOE_ARCHER: return game->pass.archers.items[0].frozen;
    case FOE_SCUTTLER: return game->wreck.scuttlers.items[0].frozen;
    case FOE_PARROT: return game->wreck.parrots.items[0].frozen;
    case FOE_CANNONEER: return game->wreck.cannoneers.items[0].frozen;
    case FOE_GREMLIN: return game->mine.gremlins.items[0].frozen;
    case FOE_SWOOPER: return game->mine.swoopers.items[0].frozen;
    case FOE_GOLEM: return game->mine.golems.items[0].frozen;
    case FOE_SNOWLING: return game->fort.snowlings.items[0].frozen;
    case FOE_KITE: return game->fort.kites.items[0].frozen;
    case FOE_KNIGHT: return game->fort.knights.items[0].frozen;
    case FOE_SCARECROW: return game->stables.scarecrows.items[0].frozen;
    case FOE_CROW: return game->stables.crows.items[0].frozen;
    case FOE_BRUTE: return game->stables.brutes.items[0].frozen;
    case FOE_TROOPER: return game->falls.troopers.items[0].frozen;
    case FOE_PIRANHA: return game->falls.piranhas.items[0].frozen;
    case FOE_WALRUS: return game->falls.walruses.items[0].frozen;
    case FOE_MACAQUE: return game->hotsprings.macaques.items[0].frozen;
    case FOE_WISP: return game->hotsprings.wisps.items[0].frozen;
    case FOE_TOAD: return game->hotsprings.toads.items[0].frozen;
    case FOE_COURTIER: return game->halls.courtiers.items[0].frozen;
    case FOE_PRISM_SPRITE: return game->halls.prisms.items[0].frozen;
    case FOE_GLASS_SENTINEL: return game->halls.sentinels.items[0].frozen;
    case FOE_ZOMBIE: return game->finale.zombies.items[0].frozen;
    case FOE_GHOST: return game->finale.ghosts.items[0].frozen;
    case FOE_TRUNDLER: return game->workshop.trundlers.items[0].frozen;
    case FOE_JUMPER: return game->workshop.jumpers.items[0].frozen;
    case FOE_CHUGGER: return game->workshop.chuggers.items[0].frozen;
    case FOE_BEETLE: return game->clocktower.beetles.items[0].frozen;
    case FOE_CUCKOO: return game->clocktower.cuckoos.items[0].frozen;
    case FOE_GARGOYLE: return game->clocktower.gargoyles.items[0].frozen;
    default: return 0.0f;
    }
}

/* The sounds of two ticks of a world, with or without the creature and with or without his punch, one bit a sound. */
static void heard(int kind, bool with_foe, bool punch, bool sounds[SOUND_COUNT])
{
    Game game;
    Rect box;
    stand_up(&game, kind, BLOW_FIST, with_foe, &box);
    Sfx sfx;
    sfx_init(&sfx, 1u);
    sfx_update(&sfx, &game);                                /* (what is already so is not news) */
    game.player.punch_timer = punch ? SWING_TIMER : 0.0f;
    memset(sounds, 0, SOUND_COUNT * sizeof *sounds);
    for (int tick = 0; tick < 2; tick++) {
        game_update(&game, &(Input){ 0 });
        sfx.count = 0;
        sfx_update(&sfx, &game);
        for (int i = 0; i < sfx.count; i++) {
            sounds[sfx.events[i].sound] = true;
        }
    }
    game_free(&game);
}

/* A voice of its own: something is heard that neither the punch alone nor the creature left alone makes, besides the common whack. */
static bool has_a_voice(int kind)
{
    bool struck[SOUND_COUNT], punch_only[SOUND_COUNT], left_alone[SOUND_COUNT];
    heard(kind, true, true, struck);
    heard(kind, false, true, punch_only);
    heard(kind, true, false, left_alone);
    for (int i = 0; i < SOUND_COUNT; i++) {
        if (i != SOUND_BLOW && struck[i] && !punch_only[i] && !left_alone[i]) {
            return true;
        }
    }
    return false;
}

static void ask(int kind, const char *rule, bool ok, const char *why)
{
    char id[96];
    snprintf(id, sizeof id, "creature:%s:%s", foe_info(kind)->name, rule);
    check_rule(id, ok, why);
}

/* Is there snow to scoop up in the creature's own stage? (asked of the game itself) */
static bool snow_at_home(int kind)
{
    Game game;
    foe_world(&game, kind);
    game.params.theme = foe_info(kind)->home;
    game_update(&game, &(Input){ 0 });
    const bool snowy = !game.player.snowless;
    game_free(&game);
    return snowy;
}

/* Every weapon that is not a bare fist, used with the buttons he uses: the user's rule is that each works on every enemy of every stage. */
typedef enum Arm { ARM_LANTERN, ARM_CANNON, ARM_YOYO, ARM_BELL, ARM_BOW, ARM_TORCH, ARM_SHIELD, ARM_REINS, ARM_HARPOON, ARM_FAN, ARM_MIRROR, ARM_CANE, ARMS } Arm;

static const char *const k_arm_names[ARMS] = { "lantern", "cannon", "yoyo", "bell", "bow", "torch", "shield", "reins", "harpoon", "fan", "mirror", "cane" };

static void take(Player *p, Arm arm)
{
    p->has_lantern = arm <= ARM_MIRROR;
    p->lantern_is_cannon = arm == ARM_CANNON;   p->lantern_is_yoyo = arm == ARM_YOYO;     p->lantern_is_bell = arm == ARM_BELL;
    p->lantern_is_bow = arm == ARM_BOW;         p->lantern_is_torch = arm == ARM_TORCH;   p->lantern_is_shield = arm == ARM_SHIELD;
    p->lantern_is_reins = arm == ARM_REINS;     p->lantern_is_harpoon = arm == ARM_HARPOON; p->lantern_is_fan = arm == ARM_FAN;
    p->lantern_is_mirror = arm == ARM_MIRROR;
    p->sword_hits = arm == ARM_CANE ? PLAYER_SWORD_HITS : 0;
}

static void stop_time(Game *game, Rect at)
{
    game->clocktower.pulse_at = (Vec2){ at.x + at.w / 2.0f, at.y + at.h / 2.0f };
    game->clocktower.pulse_wide = true;
    game->clocktower.stop_left = 30.0f;
}

/* One use of `arm` with the creature just ahead: tapped, then held (and, for the shield, run in with). Was it struck? */
static bool arm_strikes(int kind, Arm arm, int how)
{
    static Game game;
    Rect box;
    stand_up(&game, kind, BLOW_FIST, true, &box);
    take(&game.player, arm);
    stop_time(&game, box);                              /* (it stands where it is put, so each weapon is asked the same question) */
    const uint32_t press = arm == ARM_CANE ? BUTTON_PUNCH : (BUTTON_FIRE | BUTTON_SNOW);
    Input input = { 0, 0, 0 };
    bool struck = false;
    for (int t = 0; t < 120 && !struck; t++) {
        input_update(&input, t >= 1 && t < (how != 0 ? 80 : 2) ? press | (how == 2 ? BUTTON_RIGHT : 0u) : 0u);
        game_update(&game, &input);
        struck = foe_struck(&game, kind);
    }
    game_free(&game);
    return struck;
}

/* The Chrono Pocket Watch, in the creature's own stage: it stands exactly as it was, it cannot hurt him, and it can still be struck. */
static void check_watch(int kind)
{
    static Game game;
    Rect box;
    stand_up(&game, kind, BLOW_FIST, true, &box);
    size_t size = 0;
    const void *item = foe_item(&game, kind, &size);
    static unsigned char before[4096];
    CHECK(size <= sizeof before);
    memcpy(before, item, size);
    stop_time(&game, box);
    for (int t = 0; t < 120; t++) {
        game_update(&game, &(Input){ 0 });
    }
    ask(kind, "watch-stops", memcmp(before, item, size) == 0, "the pocket watch's ring does not stop it dead");
    game.player.body.pos = (Vec2){ box.x - game.player.body.size.x / 2.0f, box.y };
    bool hurt = false;
    for (int t = 0; t < 30; t++) {
        game_update(&game, &(Input){ 0 });
        hurt = hurt || game.player.stagger_timer > 0.0f || game.respawn_ticks > 0;
    }
    ask(kind, "watch-harmless", !hurt, "it hurts him while time is stopped");
    game_free(&game);

    stand_up(&game, kind, BLOW_FIST, true, &box);
    stop_time(&game, box);
    ask(kind, "watch-fist", land(&game, kind, BLOW_FIST, box), "stopped, his punch no longer strikes it");
    game_free(&game);
}

static void check_one(int kind)
{
    static const struct { Blow blow; const char *rule; const char *why; } k_blows[] = {
        { BLOW_FIST, "fist", "his punch does nothing to it" },
        { BLOW_CLAIRE, "claire", "his sister's punch does nothing to it" },
        { BLOW_SNOWBALL, "snowball", "a snowball goes through it" },
        { BLOW_BOOMERANG, "boomerang", "the golden boomerang goes through it" },
        { BLOW_FIREBALL, "fireball", "the lantern's fireball goes through it" },
    };
    for (size_t i = 0; i < sizeof k_blows / sizeof k_blows[0]; i++) {
        if (k_blows[i].blow == BLOW_SNOWBALL && !snow_at_home(kind)) {
            continue;
        }
        Game game;
        Rect box;
        stand_up(&game, kind, k_blows[i].blow, true, &box);
        const bool struck = land(&game, kind, k_blows[i].blow, box);
        ask(kind, k_blows[i].rule, struck, k_blows[i].why);
        if (k_blows[i].blow == BLOW_FIST) {
            ask(kind, "bounce", game.player.blow_landed || game.player.body.vel.y < 0.0f, "he does not bounce off it when his blow lands");
        }
        game_free(&game);
    }
    if (kind != FOE_ROLLER) {                               /* (a rolling marble is not a creature: there is no ice for it) */
        Game game;
        Rect box;
        stand_up(&game, kind, BLOW_SWORD, true, &box);
        (void)land(&game, kind, BLOW_SWORD, box);
        ask(kind, "freeze", frozen_of(&game, kind) > 0.0f, "the Icy Sword does not freeze it");
        game_free(&game);
    }
    ask(kind, "voice", has_a_voice(kind), "struck, it makes no sound of its own");
}

static bool stays(int kind)
{
    for (size_t i = 0; i < sizeof k_stays / sizeof k_stays[0]; i++) {
        if (strcmp(k_stays[i], foe_info(kind)->name) == 0) {
            return true;
        }
    }
    return false;
}

/* Punched, is it on its way within THROWN_WITHIN_TICKS, and painted all the way until it leaves by an edge of the screen? */
static void check_thrown(Shot *shot, int kind)
{
    static Mask mask;
    Game game;
    Rect box;
    stand_up(&game, kind, BLOW_FIST, true, &box);
    game.player.punch_timer = SWING_TIMER;
    for (int i = 0; i < THROWN_WITHIN_TICKS && !foe_struck(&game, kind); i++) {
        game_update(&game, &(Input){ 0 });
    }
    creature_on_screen(shot, kind, &game, &mask);
    bool seen = !mask_empty(&mask), at_once = false, vanished = !seen, left = false;
    const SDL_Rect start = seen ? mask_bounds(&mask) : (SDL_Rect){ 0 };
    SDL_Rect last = start;
    for (int tick = 0; tick < THROWN_WATCH_TICKS && seen; tick++) {
        game_update(&game, &(Input){ 0 });
        creature_on_screen(shot, kind, &game, &mask);
        if (mask_empty(&mask)) {
            vanished = last.x > EDGE_PX && last.y > EDGE_PX && last.x + last.w < SHOT_W - EDGE_PX && last.y + last.h < SHOT_H - EDGE_PX;
            left = !vanished;
            break;
        }
        last = mask_bounds(&mask);
        const float moved = hypotf((float)(2 * last.x + last.w - 2 * start.x - start.w), (float)(2 * last.y + last.h - 2 * start.y - start.h)) / 2.0f;
        at_once = at_once || (tick < THROWN_WITHIN_TICKS && moved >= THROWN_MIN_PX);
    }
    game_free(&game);
    ask(kind, "thrown", at_once && left,
        !at_once ? "punched, it does not fly off at once" : (vanished ? "it vanishes in the middle of the screen" : "it never leaves the screen"));
}

static const char *exempt_reason(const char *name)
{
    for (size_t i = 0; i < sizeof k_exempt / sizeof k_exempt[0]; i++) {
        if (strcmp(k_exempt[i].name, name) == 0) {
            return k_exempt[i].why;
        }
    }
    return NULL;
}

/* Every header of include/npc/ is either in the table or exempt. */
static void check_nothing_is_left_out(void)
{
    DIR *dir = opendir("include/npc");
    check_rule("completeness:npc-folder", dir != NULL, "include/npc cannot be read: run from the repository's root");
    if (dir == NULL) {
        return;
    }
    const struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        char name[64];
        snprintf(name, sizeof name, "%.63s", entry->d_name);
        char *dot = strrchr(name, '.');
        if (dot == NULL || strcmp(dot, ".h") != 0) {
            continue;
        }
        *dot = '\0';
        bool listed = exempt_reason(name) != NULL;
        for (int kind = 0; kind < FOE_ALL && !listed; kind++) {
            listed = strcmp(foe_info(kind)->name, name) == 0;
        }
        char id[96];
        snprintf(id, sizeof id, "completeness:npc:%s", name);
        check_rule(id, listed, "a creature no check asks about: add it to tests/foes.c (or exempt it, with the reason)");
    }
    closedir(dir);
}

void check_creatures(void)
{
    check_nothing_is_left_out();
    static Shot shot;
    const bool open = shot_open(&shot);
    check_rule("completeness:screen", open, "no picture can be painted");
    for (int kind = 0; kind < FOE_ALL; kind++) {
        check_one(kind);
        check_watch(kind);
        for (int arm = 0; arm < ARMS; arm++) {
            char rule[32];
            snprintf(rule, sizeof rule, "with-%s", k_arm_names[arm]);
            ask(kind, rule, arm_strikes(kind, (Arm)arm, 0) || arm_strikes(kind, (Arm)arm, 1) || arm_strikes(kind, (Arm)arm, 2), "this weapon does nothing to it");
        }
        if (open && !stays(kind)) {
            check_thrown(&shot, kind);
        }
    }
    if (open) {
        shot_close(&shot);
    }
}
