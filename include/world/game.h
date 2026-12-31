/*
 * game.h - Complete simulation state of one running game.
 *
 * Contains no rendering or platform code: feed it Input once per tick.
 *
 * A game plays generated levels (see levelgen.h). Falling into a pit costs a
 * death but the level goes on as it is (broken presents stay broken, penguins
 * where they were): a countdown of RESPAWN_COUNTDOWN_SECONDS runs while the
 * world carries on without him, and then Bernie drops in from the top of the
 * screen, flashing, on solid ground as near as can be found to where he last
 * stood, with the item he held; a candy cane stands in the ground beside the
 * place he fell. Reaching the goal pole builds the next,
 * different, level from a seed derived from this one, unless the game is one
 * chosen stage (game_init_stage): then it finishes, see game_stage_clear.h.
 */
#ifndef BERNIE_GAME_H
#define BERNIE_GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "items/boomerang.h"
#include "core/camera.h"
#include "items/candycane.h"
#include "items/coins.h"
#include "items/fire_lantern.h"
#include "items/harpoon_steps.h"
#include "npc/bat.h"
#include "npc/bird.h"
#include "npc/claire.h"
#include "world/dialog.h"
#include "world/clocktower.h"
#include "world/finale.h"
#include "world/halls.h"
#include "world/hotsprings.h"
#include "npc/witch.h"
#include "npc/burrower.h"
#include "npc/gull.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "npc/crusher.h"
#include "npc/tank.h"
#include "npc/villager.h"
#include "world/spikes.h"
#include "world/spring.h"
#include "npc/sealion.h"
#include "world/lava_spit.h"
#include "world/thin_ice.h"
#include "items/fireball.h"
#include "items/bell_staff.h"
#include "items/yoyo.h"
#include "world/debris.h"
#include "npc/penguin.h"
#include "core/geometry.h"
#include "core/input.h"
#include "npc/barney.h"
#include "world/levelgen.h"
#include "player/player.h"
#include "player/projectile.h"
#include "world/house.h"
#include "world/plane.h"
#include "world/slide.h"
#include "world/quake.h"
#include "world/tilemap.h"
#include "world/workshop.h"

/* Whether he has still to meet Claire (game_meeting.h). */
enum {
    MEETING_NONE = 0,       /* nothing to meet, or they have met */
    MEETING_PENDING,        /* he meets her as soon as the level has begun */
    MEETING_TALKING         /* the talk is open */
};

struct Stage;

#define MAX_WARDED 8

typedef struct Ward {
    int count;
    Vec2 at[MAX_WARDED];
} Ward;

typedef struct Game {
    TileMap map;
    CaneField canes;            /* candy canes still standing in the snow */
    BoomerangPickup boomerang_item; /* the golden boomerang, until he takes it */
    BatField bats;              /* the cave's bats (bat.h) */
    LavaSpitField lava_spits;   /* the fire the cave's lakes throw up (lava_spit.h) */
    ThinIceField thin_ice;      /* the lake's thin ice patches and their clocks (thin_ice.h) */
    BurrowerField burrowers;    /* the cave's worms in the floor (burrower.h) */
    VillagerField villagers;    /* the village's trapped gingerbread folk (villager.h) */
    SpringField springs;        /* the village's gumdrop springs (spring.h) */
    SpikeField spikes;          /* ...and its rock-candy spikes (spikes.h) */
    Tank tank;                  /* the village's boss, in the arena (tank.h) */
    bool arena_locked;          /* he has gone into the arena: the iron door grows behind him and the camera holds it */
    float arena_camera_floor;   /* the least the camera may show once he is in: where it was when he crossed the line, gliding on to the arena's start (no jump) */
    int arena_door_rows;        /* rows of the door grown so far (0 .. TANK_ARENA_DOOR_ROWS) */
    float arena_door_timer;     /* seconds towards the next row */
    uint8_t arena_door_events;  /* what the door did this tick (ARENA_DOOR_EVENT_*), for the effects and the sounds */
    CrusherField crushers;      /* the village's Candy Cane Crushers and their shockwaves (crusher.h) */
    SniperField snipers;        /* the village's Icing Snipers, their blobs and the icing patches (sniper.h) */
    GruntField grunts;          /* Gingerbread Village's Gumdrop Grunts (grunt.h) */
    GullField gulls;            /* the lake's seagulls (gull.h) */
    BirdField birds;            /* Aurora Ridge's evil birds (bird.h, game_birds.h) */
    Witch witch;                /* ...and the witch who flies by at its end (witch.h, game_witch.h) */
    SealionField sealions;      /* the lake's sealions (sealion.h) */
    FireLanternPickup lantern_item;   /* the stage's own item of the lantern's kind (the Fire Lantern in a cave), until he takes it */
    unsigned items_found;       /* the items he has found so far, in this stage and before (ItemBag.found, items/stage_item.h); the one in his hand is his Player's */
    Fireball fireball;          /* the one fireball he may have on screen (fireball.h) */
    Yoyo yoyo;                  /* the Clockwork Yo-Yo, while it is in his hand: held, out on its tether or spinning (yoyo.h, game_yoyo.h) */
    PenguinField penguins;         /* the evil penguins, walking or thrown */
    TreeField trees;            /* scenery: pines Bernie walks past, never into */
    SnowmanField snowmen;       /* scenery: one on top of every terrace platform */
    Vec2 spawn;                 /* where Bernie's feet start and respawn */
    bool has_goal;              /* false in the test room */
    int goal_col;
    int goal_row;
    Player player;
    Dialog dialog;              /* the talk open now, if any (dialog.h, game_meeting.h): the world stands still while it is */
    int meeting;                /* MEETING_*: whether he has yet to meet his sister (carry_apply arms it in the Elf Workshop) */
    Claire claire;              /* his sister, who goes along in the Elf Workshop (claire.h, game_claire.h) */
    Barney barney;              /* his dog, found in the Snow Fort (barney.h, game_barney.h) */
    Slide slide;                /* Glacier Slide: the mountain, the sledge and what rides on it (slide.h, game_slide.h); its course is NULL elsewhere */
    Plane plane;                /* the red biplane he flies in a level of the sky (plane.h, game_flight.h): his body sits in its cockpit */
    ProjectilePool projectiles;
    ProjectilePool foe_balls;   /* snowballs the snowmen have thrown at him */
    Ward ward;                  /* shots the staff or the fan knocked down this tick (world/game_ward.h) */
    DebrisPool debris;
    CoinPool coins;             /* gold thrown out of broken presents */
    int money;                  /* dollars: coins taken, over the whole game */
    Camera camera;
    int view_w;                 /* logical screen width, in pixels */

    bool indoors;               /* in a room of the house (house.h), not a snowy level: tells the renderer what to draw */
    HouseRoom room;             /* which one, when indoors */
    int room_entries;           /* rooms he has come into by game_enter_room: the sound of it listens (sfx_room_shift) */
    bool generated;             /* generated levels, not the test room */
    LevelParams params;
    uint32_t seed;              /* of the level being played */
    int level_ticks;            /* time spent on this level, in ticks */
    int deaths;                 /* falls into pits, over the whole game */
    int lava_falls;             /* ...of them, the ones into the cave's lava (game_lava.h): the splash and its sound listen */
    float lava_x;               /* where he went in (world x of his middle) */
    int water_falls;            /* ...and into the lake's water (game_water.h) */
    float water_x;
    int syrup_falls;            /* ...and into the village's syrup (game_syrup.h) */
    float syrup_x;
    VillageLayout village;      /* Gingerbread Village: where its tunnel, gate and arena stand (levelgen.h) */
    Wreck wreck;                /* the Icebound Wreck: its layout, list, barrels, creatures, and scenery (wreck.h) */
    Falls falls;
    HarpoonSteps harpoon_steps;     /* the steps the Narwhal Harpoon has made in walls (Arctic Falls) */                /* Arctic Falls: its layout, creatures, machines and scenery (falls.h) */
    Fort fort;                  /* the Snow Fort: its layout, creatures, machines and scenery (fort.h) */
    Pass pass;                  /* Blizzard Pass: its layout, wind, snowballs, creatures and scenery (pass.h) */
    Quake quake;                /* the mine's earthquake clock (quake.h): interval 0 in every other stage */
    Stables stables;            /* Reindeer Stables: its layout, creatures, hazards and scenery (stables.h) */
    Mine mine;                  /* Abandoned Mine: its layout, lights, machines, creatures and scenery (mine.h) */
    uint8_t break_events;       /* what a weapon broke in the last tick (BREAK_EVENT_*, game_breaks.h) */
    BellRing bell_ring;         /* the Winter Staff's ring while it spreads (bell_staff.h, game_bell.h) */
    Workshop workshop;          /* the Elf Workshop's layout, belts, machines and creatures (workshop.h) */
    Clocktower clocktower;      /* clocktower.h */

    Hotsprings hotsprings;      /* hotsprings.h */

    Halls halls;                /* halls.h */
    Finale finale;              /* the two last stages (finale.h): empty elsewhere */
    bool warp_requested;        /* he has dropped into a toy-chute pipe (game_warps.h): the fade takes him to its exit... */
    int warp_index;             /* ...of this pair... */
    bool warp_landed;           /* ...and he has just come out of it (the effects and the sound of it listen) */
    int levels_completed;
    bool single_stage;          /* one stage of the map: the goal ends the game */
    const struct Stage *stage;  /* which one (NULL when it is not a stage: the endless run, the test room, a room of the house) */
    int clear_ticks;            /* 0 while playing; counts up from the goal pole */
    Vec2 clear_pos;             /* where his body stood when the stage was won (the lake's plane takes him from there: game_takeoff.h) */
    Vec2 clear_claire_pos;      /* ...and where his sister stood (the wreck's sledge takes both: game_sledge_off.h) */

    int respawn_ticks;          /* ticks left of the wait after a fall; 0 = playing */
    Vec2 respawn_feet;          /* where he will land (feet) once it is over */
    Vec2 safe_feet;             /* the last place he stood on firm ground... */
    int safe_row;               /* ...and the tile row of that ground */
} Game;

/*
 * Starts a game on the level built from `seed` and `params` (sanitised as
 * level_generate() does), for a screen `view_w` pixels wide. Returns false on
 * failure; the game then owns nothing.
 */
bool game_init(Game *game, int view_w, uint32_t seed,
               const LevelParams *params);

/*
 * Starts a game that is just `stage` (stage.h): a level of its difficulty built
 * from `seed`, which the caller rolls afresh at every entry so that no two plays
 * are the same level (the same seed gives the same level, for tests and bug
 * reports). When Bernie reaches the pole the game finishes (clear_ticks starts to
 * count) instead of building another level.
 */
bool game_init_stage(Game *game, int view_w, const struct Stage *stage,
                     uint32_t seed);

/*
 * Starts on the hand-made single-screen test room instead (see levels.h),
 * built to fit `view_w`. It has no goal and no pits.
 */
bool game_init_test_room(Game *game, int view_w);

/*
 * Starts in a room of the house (house.h), built to fit `view_w` (at most the room's width):
 * Bernie at its start, the solid furniture, and nothing else (no goal, no pits, no penguins).
 * Returns false on failure (a NULL `game`, or not a room); the game then owns nothing.
 */
bool game_init_room(Game *game, int view_w, HouseRoom room);

/*
 * Moves a game (in a room of the house, or in a stage) into a room of the house (housewalk.h): the room is built afresh and
 * he stands in it with his feet at `feet`, looking `facing`; his money and what is in his hand come along
 * (carry.h), everything else of the room he left stays there. False (and nothing changes) when `game` is
 * NULL, or when the room cannot be built.
 */
bool game_enter_room(Game *game, HouseRoom room, Vec2 feet, Facing facing);

/*
 * Moves a game (a room of the house, or another stage) into `stage` (stage.h), a level built afresh from `seed` with
 * Bernie at its start: what he carries stays (carry.h), and `room_entries` counts it, so the same sound and fade
 * as between two rooms are used for it. False (and nothing changes) when `game` or `stage` is NULL or the level
 * cannot be built.
 */
bool game_enter_stage(Game *game, const struct Stage *stage, uint32_t seed);

/* Puts Bernie's feet at `feet`, looking `facing`, still, and the camera on him: where he starts, and respawns, from now on. */
void game_place_player(Game *game, Vec2 feet, Facing facing);

/*
 * Starts on a world laid out by hand (the menu's): the game takes over the tiles
 * of `map` (which is left empty) and puts Bernie's feet at `spawn`. Nothing is
 * in it but Bernie and the tiles: the caller adds trees, snowmen, canes and the
 * rest to the fields of the returned game. It cannot fail: the map is the
 * caller's to have allocated (a NULL map gives a world with no tiles, which
 * game_free handles but nobody should update).
 */
void game_init_blank(Game *game, int view_w, TileMap *map, Vec2 spawn);

void game_free(Game *game);

/* True while Bernie is out of the game after a fall, waiting to drop back in. */
bool game_player_down(const Game *game);

/* The countdown to show: whole seconds left, rounded up (5, 4... 1), or 0. */
int game_respawn_seconds(const Game *game);

/* Advances the simulation by one fixed tick. While he is down the input is
 * ignored and the rest of the world carries on. */
void game_update(Game *game, const Input *input);

/* World x of the goal pole's centre; only meaningful when has_goal. */
float game_goal_x(const Game *game);

#endif /* BERNIE_GAME_H */
