/*
 * test_finale.c - The ending, played through: the floor of the Halls giving way, the catacombs, both of the Witch's fights, the sleigh and the last words, with its sounds and effects watching.
 */
#include <stdio.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "world/finale_parts.h"
#include "world/finale_script.h"
#include "world/game_chamber.h"
#include "world/game_claire.h"
#include "world/game_dark_hole.h"
#include "world/game_finale.h"
#include "world/game_stage_clear.h"
#include "world/game_witch_fight.h"
#include "world/sleigh_team.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 398
#define SECOND TICKS_PER_SECOND

typedef struct Rig {
    Game game;
    Fx fx;
    Sfx sfx;
    Input input;
    uint32_t told;          /* every FINEV_* so far */
    bool safe;              /* nothing can touch him */
} Rig;

static Rig rig;

static bool stand_up(const char *stage_key, const char *part)
{
    const StageList stages = stage_list();
    memset(&rig, 0, sizeof rig);
    rig.safe = true;
    if (!game_init_stage(&rig.game, VIEW_W, stage_at(&stages, stage_find(&stages, stage_key)), 11u)) {
        CHECK(!"the stage did not start");
        return false;
    }
    finale_part_apply(&rig.game, part);
    fx_init(&rig.fx, VIEW_W, 1u);
    sfx_init(&rig.sfx, 1u);
    return true;
}

static void tick(uint32_t buttons)
{
    if (rig.safe) {
        rig.game.player.invulnerable_timer = 1.0f;
    }
    input_update(&rig.input, buttons);
    game_update(&rig.game, &rig.input);
    fx_update(&rig.fx, &rig.game);
    sfx_update(&rig.sfx, &rig.game);
    rig.told |= rig.game.finale.events;
}

static void ticks(uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        tick(buttons);
    }
}

/* Walks right, hopping what is in the way, until the ending reaches `phase`. */
static void walk_to(FinalePhase phase)
{
    for (int i = 0; i < 180 * SECOND && rig.game.finale.phase < phase; i++) {
        tick(BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
    }
    CHECK(rig.game.finale.phase >= phase);
}

/* Presses through a talk, or waits, until the ending reaches `phase`. */
static void talk_to(FinalePhase phase)
{
    for (int i = 0; i < 180 * SECOND && rig.game.finale.phase < phase; i++) {
        tick(i % 30 == 0 ? BUTTON_JUMP : 0u);
    }
    CHECK(rig.game.finale.phase >= phase);
}

static void stand_on_floor(float middle_x)
{
    Body *body = &rig.game.player.body;
    body->pos = (Vec2){ middle_x - body->size.x / 2.0f, rig.game.finale.floor_y - body->size.y };
    body->vel = (Vec2){ 0.0f, 0.0f };
}

/* Punches the cage until the ending reaches `phase`. */
static void hit_cage(FinalePhase phase)
{
    stand_on_floor(rig.game.finale.cage_x - 44.0f);
    ticks(0u, 20);
    rig.game.player.facing = FACING_RIGHT;
    for (int i = 0; i < 4 * SECOND && rig.game.finale.phase < phase; i++) {
        tick(i % 20 == 0 ? BUTTON_PUNCH : 0u);
    }
    CHECK(rig.game.finale.phase >= phase);
}

/* Beats her with his own fists: under her when she is dizzy, punching. */
static void beat_the_witch(FinalePhase after)
{
    for (int i = 0; i < 600 * SECOND && rig.game.finale.phase < after; i++) {
        const WitchBoss *witch = &rig.game.finale.witch;
        uint32_t press = 0u;
        if (witch->move == BOSS_DIZZY) {
            if (i % 24 == 0) {
                stand_on_floor(witch->pos.x - 24.0f);
                rig.game.player.facing = FACING_RIGHT;
            }
            press = i % 24 == 12 ? BUTTON_PUNCH : 0u;
        }
        tick(press);
    }
    CHECK(rig.game.finale.phase >= after);
}

static void test_the_halls_floor_gives_way(void)
{
    if (!stand_up("snow-queens-halls", "dark-hole")) {
        return;
    }
    Game *game = &rig.game;
    CHECK(game_ends_in_dark_hole(game));
    CHECK(game_dark_hole_time(game) < 0.0f);
    CHECK(game->claire.present);
    for (int i = 0; i < 30 * SECOND && !game_stage_cleared(game); i++) {
        tick(BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
    }
    CHECK(game_stage_cleared(game));
    float x = 0.0f, w = 0.0f;
    game_dark_hole_span(game, &x, &w);
    CHECK_NEAR(w, DARK_HOLE_COLS * TILE_SIZE, 0.001);
    int cracked = 0, broke = 0;
    for (int i = 0; i < 10 * SECOND && !game_stage_over(game); i++) {
        tick(BUTTON_RIGHT);
        cracked += game_dark_hole_just_cracked(game) ? 1 : 0;
        broke += game_dark_hole_just_broke(game) ? 1 : 0;
    }
    CHECK(cracked == 1);
    CHECK(broke == 1);
    CHECK(game_stage_over(game));
    CHECK(!tilemap_is_solid(&game->map, (int)(x / TILE_SIZE), game->goal_row));
    CHECK(game->player.body.pos.y > (float)(game->goal_row * TILE_SIZE));       /* down he went... */
    CHECK(game->claire.player.body.pos.y > (float)(game->goal_row * TILE_SIZE));/* ...and she with him */
    game_free(game);
}

static void test_the_catacombs_from_the_drop_to_the_passage(void)
{
    if (!stand_up("catacombs", NULL)) {
        return;
    }
    Game *game = &rig.game;
    game_bring_claire(game);
    CHECK(game->finale.kind == FINALE_CATACOMBS);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_CATACOMBS);
    walk_to(FIN_FOUND);
    CHECK(game->finale.locked);
    talk_to(FIN_CAGE);
    ticks(BUTTON_LEFT, 3 * SECOND);
    CHECK(game->player.body.pos.x >= game->finale.left);                        /* no walking back out */
    hit_cage(FIN_ARRIVE);
    CHECK((rig.told & FINEV_CAGE_HIT) != 0);
    talk_to(FIN_FIGHT);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_WITCH);             /* her theme while she is about */
    beat_the_witch(FIN_BEATEN);
    talk_to(FIN_FREE);
    hit_cage(FIN_BREAK);
    CHECK((rig.told & FINEV_CAGE_BREAK) != 0);
    talk_to(FIN_PASSAGE);
    CHECK(game->finale.santa_gone);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_CATACOMBS);        /* and the crypt again when she has gone */
    CHECK((rig.told & (FINEV_SANTA | FINEV_SANTA_RUNS | FINEV_PASSAGE)) == (FINEV_SANTA | FINEV_SANTA_RUNS | FINEV_PASSAGE));
    ticks(0u, (int)(FINALE_PASSAGE_TIME * SECOND) + 2);
    stand_on_floor(game->finale.passage_x - 30.0f);
    for (int i = 0; i < 5 * SECOND && game->finale.phase < FIN_ENTER; i++) {
        tick(BUTTON_RIGHT);
    }
    CHECK(game->finale.phase == FIN_ENTER);
    CHECK((rig.told & FINEV_ENTER) != 0);
    ticks(0u, 20 * SECOND);
    CHECK(game_stage_over(game));
    game_free(game);
}

static void test_a_hex_shoves_him_and_the_shield_takes_it(void)
{
    if (!stand_up("catacombs", "witch-fight")) {
        return;
    }
    Game *game = &rig.game;
    Finale *f = &game->finale;
    CHECK(f->phase == FIN_FIGHT);
    ticks(0u, 30);
    rig.safe = false;
    game->player.invulnerable_timer = 0.0f;
    const float x = game->player.body.pos.x + game->player.body.size.x / 2.0f;
    f->witch.hexes[0] = (Hex){ .active = true, .pos = { x + 2.0f, game->player.body.pos.y + 10.0f }, .vel = { -1.0f, 0.0f } };
    tick(0u);
    CHECK((rig.told & FINEV_CAUGHT) != 0);
    CHECK(game->player.stagger_timer > 0.0f);

    /* The Holly Shield, raised at what comes, takes it: no shove. */
    ticks(0u, 3 * SECOND);
    game->player.has_lantern = true;
    game->player.lantern_is_shield = true;
    game->player.shield_up = true;
    game->player.facing = FACING_RIGHT;
    game->player.invulnerable_timer = 0.0f;
    game->player.stagger_timer = 0.0f;
    f->witch.hexes[0] = (Hex){ .active = true, .pos = { game->player.body.pos.x + 14.0f, game->player.body.pos.y + 10.0f }, .vel = { -1.0f, 0.0f } };
    f->events = 0;
    game_witch_catches_him(game);
    CHECK((f->events & FINEV_CAUGHT) == 0);
    CHECK(game->player.stagger_timer <= 0.0f);

    /* A thrown thing spends itself on her. */
    projectile_pool_clear(&game->projectiles);
    CHECK(projectile_spawn(&game->projectiles, &game->map, &game->debris, f->witch.pos, FACING_RIGHT));
    game_strike_finale_with_projectiles(game);
    CHECK(game->projectiles.items[0].state != PROJECTILE_FLYING);

    /* His somersault onto her head counts, and throws him back up. */
    f->witch.move = BOSS_DIZZY;
    f->witch.dizzy_left = 3.0f;
    f->witch.hits = 0;
    f->witch.pos = (Vec2){ f->witch.pos.x, f->floor_y - BOSS_DIZZY_SEAT };   /* (where a dizzy one hangs) */
    const Rect her = witch_boss_rect(&f->witch);
    game->player.has_lantern = false;
    game->player.on_ground = false;
    game->player.somersaulting = true;
    game->player.body.pos = (Vec2){ her.x + her.w / 2.0f - game->player.body.size.x / 2.0f, her.y - game->player.body.size.y - 1.5f };   /* (his body clear of her) */
    f->witch.clock = 0.0f;                                      /* (her bob at its middle) */
    game->player.body.vel = (Vec2){ 0.0f, 120.0f };
    game_update_witch_fight(game);
    CHECK(f->witch.hits == 1);
    CHECK(game->player.body.vel.y < 0.0f);
    game_free(game);
}

/* The user, 2026-12-22: "Bernie dies sometimes when coming into contact with the witch. this is incorrect". She shoves him, as every creature does, and nothing she does takes him. */
static void test_nothing_of_hers_ever_takes_him(void)
{
    static const char *const k_fights[2][2] = { { "catacombs", "witch-fight" }, { "cold-cemetery", "witch-showdown" } };
    for (int which = 0; which < 2; which++) {
        if (!stand_up(k_fights[which][0], k_fights[which][1])) {
            return;
        }
        Game *game = &rig.game;
        if (which == 1) {
            walk_to(FIN_ARRIVE);
            talk_to(FIN_FIGHT);
        }
        CHECK(game->finale.phase == FIN_FIGHT);
        rig.safe = false;
        const int deaths = game->deaths;
        int shoves = 0, downs = 0;
        bool was_shoved = false;
        for (int i = 0; i < 120 * SECOND; i++) {
            tick(0u);                                           /* he just stands there and takes it */
            const bool shoved = game->player.stagger_timer > 0.0f;
            shoves += shoved && !was_shoved ? 1 : 0;
            downs += game->respawn_ticks > 0 ? 1 : 0;
            was_shoved = shoved;
        }
        CHECK(shoves >= 6);                                     /* she reached him, again and again */
        CHECK(downs == 0);
        CHECK(game->deaths == deaths);
        CHECK(game->finale.phase == FIN_FIGHT);
        game_free(game);
    }
}

/* Every weapon works the same everywhere (the user, 2026-12-21): dizzy, she is hurt by whatever he holds. */
static void test_every_weapon_hurts_her(void)
{
    enum { ARM_FIST, ARM_LANTERN, ARM_CANNON, ARM_YOYO, ARM_BELL, ARM_BOW, ARM_TORCH, ARM_SHIELD, ARM_REINS, ARM_HARPOON, ARM_FAN, ARM_MIRROR, ARM_CANE, ARM_ICY, ARM_BOOMERANG, ARMS };
    static const char *const k_arm_names[ARMS] = { "fist", "lantern", "cannon", "yoyo", "bell", "bow", "torch", "shield", "reins", "harpoon", "fan", "mirror", "cane", "icy sword", "boomerang" };
    for (int arm = 0; arm < ARMS; arm++) {
        bool hurt = false;
        for (int how = 0; how < 3 && !hurt; how++) {                /* tapped, held, held on the run */
            if (!stand_up("catacombs", "witch-fight")) {
                return;
            }
            Game *game = &rig.game;
            WitchBoss *witch = &game->finale.witch;
            ticks(0u, 10);
            witch->move = BOSS_DIZZY;
            witch->dizzy_left = 30.0f;
            witch->hits = 0;
            witch->pos.y = game->finale.floor_y - BOSS_DIZZY_SEAT;
            const Rect her = witch_boss_rect(witch);
            Player *p = &game->player;
            stand_on_floor(her.x - p->body.size.x / 2.0f - 3.0f);
            p->facing = FACING_RIGHT;
            p->has_boomerang = arm == ARM_BOOMERANG;
            p->has_lantern = arm >= ARM_LANTERN && arm <= ARM_MIRROR;
            p->lantern_is_cannon = arm == ARM_CANNON;   p->lantern_is_yoyo = arm == ARM_YOYO;     p->lantern_is_bell = arm == ARM_BELL;
            p->lantern_is_bow = arm == ARM_BOW;         p->lantern_is_torch = arm == ARM_TORCH;   p->lantern_is_shield = arm == ARM_SHIELD;
            p->lantern_is_reins = arm == ARM_REINS;     p->lantern_is_harpoon = arm == ARM_HARPOON; p->lantern_is_fan = arm == ARM_FAN;
            p->lantern_is_mirror = arm == ARM_MIRROR;
            p->sword_hits = arm == ARM_CANE ? PLAYER_SWORD_HITS : (arm == ARM_ICY ? ICY_SWORD_HITS : 0);
            const uint32_t press = arm == ARM_FIST || arm == ARM_CANE || arm == ARM_ICY || arm == ARM_BOOMERANG ? BUTTON_PUNCH : (BUTTON_FIRE | BUTTON_SNOW);
            for (int t = 0; t < 90 && !hurt; t++) {
                tick(t >= 1 && t < (how != 0 ? 60 : 2) ? press | (how == 2 ? BUTTON_RIGHT : 0u) : 0u);
                hurt = witch->hits > 0;
            }
            game_free(game);
        }
        if (!hurt) {
            fprintf(stderr, "she is not hurt by: %s\n", k_arm_names[arm]);
        }
        CHECK(hurt);
    }
}

static void test_the_cage_answers_to_the_blade_and_to_what_is_thrown(void)
{
    if (!stand_up("catacombs", "secret-chamber")) {
        return;
    }
    Game *game = &rig.game;
    walk_to(FIN_FOUND);
    talk_to(FIN_CAGE);
    stand_on_floor(game->finale.cage_x - 120.0f);
    ticks(0u, 10);
    CHECK(game->finale.phase == FIN_CAGE);
    game->player.facing = FACING_LEFT;                          /* a punch the other way touches nothing */
    for (int i = 0; i < SECOND / 2; i++) {
        tick(i == 2 ? BUTTON_PUNCH : 0u);
    }
    CHECK(game->finale.phase == FIN_CAGE);
    const Rect cage = game_cage_rect(game);
    CHECK(projectile_spawn(&game->projectiles, &game->map, &game->debris, (Vec2){ cage.x + 10.0f, cage.y + 40.0f }, FACING_RIGHT));
    tick(0u);
    CHECK(game->finale.phase == FIN_ARRIVE);

    finale_go(&game->finale, FIN_CAGE);
    stand_on_floor(cage.x - 8.0f);
    game->player.facing = FACING_RIGHT;
    game->player.sword_hits = ICY_SWORD_HITS;
    for (int i = 0; i < SECOND && game->finale.phase == FIN_CAGE; i++) {
        tick(i == 2 ? BUTTON_PUNCH : 0u);
    }
    CHECK(game->finale.phase == FIN_ARRIVE);
    game_free(game);
}

static void test_the_cemetery_raises_its_dead(void)
{
    if (!stand_up("cold-cemetery", NULL)) {
        return;
    }
    Game *game = &rig.game;
    Finale *f = &game->finale;
    game_bring_claire(game);
    CHECK(f->kind == FINALE_CEMETERY);
    CHECK(ghosts_count(&f->ghosts) > 0);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_CEMETERY);
    int most_zombies = 0;
    for (int i = 0; i < 180 * SECOND && f->phase == FIN_WALK; i++) {
        tick(BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
        most_zombies = zombies_count(&f->zombies) > most_zombies ? zombies_count(&f->zombies) : most_zombies;
    }
    CHECK(most_zombies > 0);
    CHECK(f->phase == FIN_ARRIVE);

    /* The dead shove him, and his blows and throws send them off. */
    rig.safe = false;
    zombies_clear(&f->zombies);
    ghosts_clear(&f->ghosts);
    wanderers_clear(&f->skeletons);
    stand_on_floor(f->left + 100.0f);
    const float x = f->left + 100.0f;
    CHECK(zombies_add(&f->zombies, (Vec2){ x, f->floor_y }, FACING_LEFT));
    f->zombies.items[0].rise = 1.0f;
    f->zombies.items[0].state = ZOMBIE_CRAWLING;
    game->player.invulnerable_timer = 0.0f;
    game_shove_player_from_finale(game);
    CHECK(game->player.invulnerable_timer > 0.0f);
    zombies_clear(&f->zombies);
    CHECK(ghosts_add(&f->ghosts, (Vec2){ x, f->floor_y - 12.0f }));
    game->player.invulnerable_timer = 0.0f;
    game_shove_player_from_finale(game);
    CHECK(game->player.invulnerable_timer > 0.0f);
    CHECK(wanderers_add(&f->skeletons, (Vec2){ x, f->floor_y }, FACING_LEFT, false));
    game->player.invulnerable_timer = 0.0f;
    game_shove_player_from_finale(game);
    CHECK(projectile_spawn(&game->projectiles, &game->map, &game->debris, (Vec2){ x, f->floor_y - 12.0f }, FACING_LEFT));
    game_strike_finale_with_projectiles(game);
    CHECK(f->ghosts.items[0].state == GHOST_FLUNG);

    /* The Icy Sword holds what its blade meets, and he feels it land. */
    finale_go(f, FIN_FIGHT);                                    /* (while she flies in his hands are not his) */
    ghosts_clear(&f->ghosts);
    rig.safe = true;
    stand_on_floor(x);
    ticks(0u, SECOND);                                          /* (the shoves have worn off) */
    zombies_clear(&f->zombies);
    stand_on_floor(x);
    CHECK(zombies_add(&f->zombies, (Vec2){ x + 16.0f, f->floor_y }, FACING_LEFT));
    f->zombies.items[0].rise = 1.0f;
    f->zombies.items[0].state = ZOMBIE_CRAWLING;
    game->player.facing = FACING_RIGHT;
    game->player.sword_hits = ICY_SWORD_HITS;
    for (int i = 0; i < SECOND && f->zombies.items[0].frozen <= 0.0f; i++) {
        stand_on_floor(x);
        tick(i % 20 == 2 ? BUTTON_PUNCH : 0u);
    }
    CHECK(f->zombies.items[0].frozen > 0.0f);
    zombies_clear(&f->zombies);
    game->player.sword_hits = 0;
    rig.safe = false;

    /* So does a crow, and the horseshoe it lets go. */
    wanderers_clear(&f->skeletons);
    ghosts_clear(&f->ghosts);
    crows_clear(&f->crows);
    const Rect him = body_rect(&game->player.body);
    CHECK(crows_add(&f->crows, (Vec2){ him.x + him.w / 2.0f, him.y + him.h }, FACING_LEFT));
    Crow *crow = &f->crows.items[0];
    crow->state = CROW_FLYING;
    game->player.invulnerable_timer = 0.0f;
    CHECK(crows_touching(&f->crows, him) == 0);
    game_shove_player_from_finale(game);
    CHECK(game->player.invulnerable_timer > 0.0f);
    crow->body.pos.y -= 120.0f;
    crow->shoe_active = true;
    crow->shoe = (Vec2){ him.x + him.w / 2.0f, him.y + 4.0f };
    game->player.invulnerable_timer = 0.0f;
    game_shove_player_from_finale(game);
    CHECK(game->player.invulnerable_timer > 0.0f);
    game_free(game);
}

/* Every seed lays out its graves its own way: no seed may fail, and between them every kind of thing stands somewhere. */
static void test_many_cemeteries(void)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "cold-cemetery"));
    bool seen[FPROP_RAILING + 1] = { false };
    for (uint32_t seed = 1; seed <= 30u; seed++) {
        static Game game;
        CHECK(game_init_stage(&game, VIEW_W, stage, seed));
        for (int i = 0; i < game.finale.prop_count; i++) {
            seen[game.finale.props[i].kind] = true;
        }
        CHECK(crows_count(&game.finale.crows) > 0);
        game_free(&game);
    }
    CHECK(seen[FPROP_TOMB] && seen[FPROP_MAUSOLEUM] && seen[FPROP_TREE] && seen[FPROP_RAILING]);
}

static void test_the_showdown_the_sleigh_and_the_last_words(void)
{
    if (!stand_up("cold-cemetery", "witch-showdown")) {
        return;
    }
    Game *game = &rig.game;
    Finale *f = &game->finale;
    walk_to(FIN_ARRIVE);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_SHOWDOWN);
    talk_to(FIN_THREAT);                                        /* she has her say before the last fight... */
    CHECK(game->dialog.active && music_track_for_game(game) == MUSIC_TRACK_SHOWDOWN);
    int said = 0;
    CHECK(finale_script(TALK_RETURN, &said)[0].speaker == DIALOG_WITCH && said == 2);
    const Vec2 him = game->player.body.pos;
    CHECK(zombies_add(&f->zombies, (Vec2){ him.x + 6.0f, f->floor_y }, FACING_LEFT));       /* ...and nothing shoves him meanwhile */
    f->zombies.items[0].rise = 1.0f;
    f->zombies.items[0].state = ZOMBIE_CRAWLING;
    game->player.invulnerable_timer = 0.0f;
    game_shove_player_from_finale(game);
    CHECK(game->player.invulnerable_timer <= 0.0f);
    zombies_clear(&f->zombies);
    talk_to(FIN_FIGHT);
    int most_dead = 0;
    for (int i = 0; i < 600 * SECOND && f->phase == FIN_FIGHT; i++) {
        uint32_t press = 0u;
        if (f->witch.move == BOSS_DIZZY) {
            if (i % 24 == 0) {
                stand_on_floor(f->witch.pos.x - 24.0f);
                game->player.facing = FACING_RIGHT;
            }
            press = i % 24 == 12 ? BUTTON_PUNCH : 0u;
        }
        tick(press);
        most_dead = zombies_count(&f->zombies) > most_dead ? zombies_count(&f->zombies) : most_dead;
    }
    CHECK(most_dead > 0);                                       /* she called them up */
    CHECK(f->phase == FIN_COLLAPSE);
    talk_to(FIN_CONCEDE);
    CHECK(fabsf(f->witch.to.x - (game->player.body.pos.x + game->player.body.size.x / 2.0f)) > 40.0f);
    talk_to(FIN_DEPART);
    talk_to(FIN_SLEIGH_IN);
    talk_to(FIN_PRAISE);
    talk_to(FIN_BOARD);
    talk_to(FIN_AWAY);
    tick(0u);
    const float floor = f->sleigh.y - SLEIGH_FLOOR_UP;          /* they stand in it, she on a present */
    CHECK_NEAR(game->player.body.pos.y + game->player.body.size.y, floor, 0.01f);
    CHECK(game->claire.present);
    CHECK_NEAR(game->claire.player.body.pos.y + game->claire.player.body.size.y, floor - SLEIGH_CLAIRE_UP, 0.01f);
    talk_to(FIN_GIFT_TALK);
    CHECK(finale_scene(f) == SCENE_SLEIGH);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_SLEIGH);
    CHECK(zombies_count(&f->zombies) == 0);
    talk_to(FIN_RIDE);
    for (int i = 0; i < (int)(SLEIGH_RIDE_SECONDS + 1.0f) * SECOND && f->phase == FIN_RIDE; i++) {
        tick(i > 8 * SECOND && i % 90 == 0 ? BUTTON_PUNCH : 0u);           /* left alone at first, he throws all the same */
    }
    CHECK(f->thrown > 20);
    CHECK((rig.told & (FINEV_THROW | FINEV_LAND | FINEV_TAKE_OFF | FINEV_SLEIGH)) == (FINEV_THROW | FINEV_LAND | FINEV_TAKE_OFF | FINEV_SLEIGH));
    talk_to(FIN_FLY_OFF);
    ticks(0u, (int)(SLEIGH_AWAY_TIME * SECOND) + 2);
    CHECK(f->phase == FIN_THE_END);
    CHECK(finale_scene(f) == SCENE_END);
    CHECK(music_track_for_game(game) == MUSIC_TRACK_THE_END);
    ticks(0u, (int)((THE_END_SECONDS + THE_END_FADE_SECONDS) * SECOND) + 4);
    CHECK(f->phase == FIN_DEDICATION);
    CHECK((rig.told & (FINEV_THE_END | FINEV_DEDICATION)) == (FINEV_THE_END | FINEV_DEDICATION));
    tick(BUTTON_CONFIRM);
    CHECK(f->phase == FIN_DEDICATION);                          /* not at once: it is to be read */
    tick(0u);
    ticks(0u, (int)(DEDICATION_HOLD_SECONDS * SECOND));
    CHECK(!game_stage_over(game));
    tick(BUTTON_CONFIRM);
    CHECK(f->phase == FIN_DONE);
    CHECK(game_stage_over(game));
    tick(0u);
    game_free(game);
}

static void test_the_parts_a_tester_can_start_at(void)
{
    static const char *const k_keys[] = { "dark-hole", "secret-chamber", "witch-fight", "witch-showdown", "sleigh-ride", "the-end" };
    for (int i = 0; i < (int)(sizeof k_keys / sizeof k_keys[0]); i++) {
        const char *stage = finale_part_stage_key(k_keys[i]);
        CHECK(stage != NULL);
        if (stage == NULL || !stand_up(stage, k_keys[i])) {
            continue;
        }
        ticks(0u, 30);
        game_free(&rig.game);
    }
    CHECK(finale_part_stage_key("nowhere") == NULL);
    CHECK(finale_part_stage_key(NULL) == NULL);
    if (stand_up("frozen-forest", NULL)) {
        const Vec2 at = rig.game.player.body.pos;
        finale_part_apply(&rig.game, "nowhere");
        CHECK_NEAR(rig.game.player.body.pos.x, at.x, 0.001);
        CHECK(!game_ends_in_dark_hole(&rig.game));
        game_hold_finale_camera(&rig.game);
        game_strike_finale_with_projectiles(&rig.game);
        game_free(&rig.game);
    }
}

static void test_every_talk_has_its_lines(void)
{
    for (int t = 0; t < TALK_COUNT; t++) {
        int count = 0;
        const DialogLine *lines = finale_script((FinaleTalk)t, &count);
        CHECK(lines != NULL);
        CHECK(count > 0);
    }
    int count = 7;
    CHECK(finale_script(TALK_COUNT, &count) == NULL);
    CHECK(count == 0);
    CHECK(finale_script(TALK_STORY, NULL) != NULL);

    static Finale finale;
    for (int i = 0; i < MAX_FINALE_PROPS + 3; i++) {
        finale_add_prop(&finale, FPROP_SKULL, 0, 1.0f, 1.0f, 0);
    }
    CHECK(finale.prop_count == MAX_FINALE_PROPS);
}

/* All nine are on the screen beside the landed sleigh, from the narrowest screen anyone has (5:4) to the widest. */
static void test_the_nine_fit_the_screen(void)
{
    CHECK(sleigh_team_step(MIN_SCREEN_W) == SLEIGH_TEAM_STEP_MIN);
    CHECK(sleigh_team_step(MAX_SCREEN_W) == SLEIGH_TEAM_STEP_MAX);
    bool fit = true, ahead = true;
    for (int w = 280; w <= MAX_SCREEN_W; w++) {
        fit = fit && SLEIGH_STOP_MIN + sleigh_team_reach(w) + SLEIGH_TEAM_EDGE <= w;
        ahead = ahead && sleigh_team_lead(w) > SLEIGH_TEAM_FIRST + SLEIGH_TEAM_PAIRS * sleigh_team_step(w);
    }
    CHECK(fit);
    CHECK(ahead);
}

void test_finale(void)
{
    test_the_nine_fit_the_screen();
    test_the_halls_floor_gives_way();
    test_the_catacombs_from_the_drop_to_the_passage();
    test_a_hex_shoves_him_and_the_shield_takes_it();
    test_every_weapon_hurts_her();
    test_nothing_of_hers_ever_takes_him();
    test_the_cage_answers_to_the_blade_and_to_what_is_thrown();
    test_the_cemetery_raises_its_dead();
    test_many_cemeteries();
    test_the_showdown_the_sleigh_and_the_last_words();
    test_the_parts_a_tester_can_start_at();
    test_every_talk_has_its_lines();
}
