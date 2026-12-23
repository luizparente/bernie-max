/*
 * fx.h - Purely visual effects: falling snow, dust puffs, sparkles, shooting
 * stars.
 *
 * This module only ever *reads* a Game. It owns its own random generator and
 * never feeds anything back, so the simulation (and its tests and replays)
 * behave exactly the same with or without it. It contains no SDL: the
 * renderer draws whatever is in here.
 *
 * Every effect is built from whole-pixel pieces on purpose; the renderer
 * draws them as square pixels, so the arcade look is kept.
 */
#ifndef BERNIE_FX_H
#define BERNIE_FX_H

#include <stdbool.h>
#include <stdint.h>

#include "presentation/bernie_anim.h"
#include "items/candycane.h"
#include "items/coins.h"
#include "world/game.h"
#include "core/geometry.h"
#include "player/projectile.h"
#include "core/rng.h"
#include "presentation/tilestyle.h"

enum {
    FX_MAX_CALM_FLAKES = 192,
    FX_MAX_FLAKES = FX_MAX_CALM_FLAKES * 15, /* (a storm is FLAKE_STORM_GAIN times the calm snow, Blizzard Pass's blizzard FLAKE_STORM_GAIN + FLAKE_BLIZZARD_EXTRA) */
    FX_MAX_PARTICLES = 256,        /* (the witch's trail and the plane's smoke need more than the snow ever did) */
    FX_MAX_DIPS = 12,       /* floating presents bearing a weight at once */
    FX_FLAKE_LAYERS = 3,    /* far, middle, near: slower and fainter when far */
    FX_BOOM_TRAIL = 9,      /* where the boomerang was, tick by tick, for its streak */
    FX_MAX_FLYERS = 32,     /* coins on their way to the money counter */
    FX_FIRE_TRAIL = 14      /* where the fireball was, tick by tick, for its fire trail */
};

typedef struct Flake {
    float x;        /* in the wrapping span [0, view_w) */
    float y;        /* in [0, SCREEN_H) */
    float phase;    /* sway offset, radians */
    int layer;      /* 0 far .. FX_FLAKE_LAYERS-1 near */
} Flake;

/* px/s^2: a splinter of ice falls much harder than a fleck of snow (260); fx_icicles.c times a splinter's life by it. */
#define FX_SHARD_GRAVITY 520.0f

typedef enum ParticleKind {
    PARTICLE_PUFF,      /* a ball of snow dust that swells and fades */
    PARTICLE_BREATH,    /* a pale vapour puff in the cold air */
    PARTICLE_SPARKLE,   /* a twinkling cross, tinted by `tint` */
    PARTICLE_FLECK,     /* a bit of snow thrown by a burst; falls */
    PARTICLE_SMOKE,     /* a faint wisp off a floating present, in its colour */
    PARTICLE_EMBER,     /* a glowing speck of fire that drifts up and cools: yellow, orange, red, gone */
    PARTICLE_CONTRAIL,  /* a faint white puff of the biplane's smoke: it swells from 7 to 9 px and thins away over about a second (the plane's own) */
    PARTICLE_SHARD      /* a splinter of ice from a shattered icicle: it tumbles, falls hard, glints and is gone in under a second */
} ParticleKind;

/* What colour a sparkle takes; the renderer owns the actual values. */
typedef enum Tint {
    TINT_SNOW,
    TINT_GOLD,
    TINT_RED,
    TINT_GREEN,
    TINT_ICE,
    TINT_BOX_0,         /* the box colours of the present variants */
    TINT_BOX_1 = TINT_BOX_0 + 1,
    TINT_BOX_2 = TINT_BOX_0 + 2,
    TINT_FLAME,         /* orange fire */
    TINT_EMBER,         /* a deeper red-orange: lava sparks */
    TINT_DIRT,          /* brown cave soil */
    TINT_PLUM,          /* a bat's purple */
    TINT_WATER,         /* the lake's spray */
    TINT_FUR,           /* a sealion's brown */
    TINT_FEATHER,       /* a gull's white-grey */
    TINT_SOOT,          /* the plane's black smoke when it is hit, and a raven's feathers */
    TINT_MAGIC_GREEN,   /* the witch's sparks */
    TINT_MAGIC_PINK,
    TINT_MAGIC_VIOLET,
    TINT_SYRUP,         /* the village's caramel and maple syrup */
    TINT_CREAM,         /* frosting, whipped cream, a villager's thaw */
    TINT_MINT,          /* a peppermint's green */
    TINT_CANDY,         /* a peppermint's red, a gumdrop's */
    TINT_COCOA,         /* a gingerbread brown */
    TINT_COUNT
} Tint;

typedef struct Particle {
    bool active;
    ParticleKind kind;
    Tint tint;
    Vec2 pos;       /* world pixels */
    Vec2 vel;       /* px/s */
    float age;      /* seconds */
    float life;     /* seconds until it is gone */
} Particle;

typedef struct ShootingStar {
    bool active;
    Vec2 pos;       /* screen pixels */
    Vec2 vel;       /* px/s */
    float age;
} ShootingStar;

/* A floating present that has someone standing on it (or just had). */
typedef struct PresentDip {
    bool active;
    int col, row;
    bool loaded;        /* someone stands on it now */
    bool was_loaded;    /* ...and did a tick ago: stepping on is the change */
    float target;       /* how far down the weight pushes it, px */
    float depth;        /* how far down it is, px (springs about the target) */
    float vel;          /* px/s */
    float calm;         /* 0..1: how much the hover is held still by the load */
} PresentDip;

/* One snowman's scarf, blowing in the wind (the same chain as Bernie's). */
typedef struct SnowmanScarf {
    bool ready;                         /* hung from its tie point yet */
    ScarfNode nodes[SNOWMAN_SCARF_NODES];
} SnowmanScarf;

/*
 * A coin Bernie has just taken, flying up to the money counter in the corner
 * of the screen (in screen pixels, not the world's). The money he has is
 * counted at once; what the counter shows catches up as each one lands.
 */
typedef struct MoneyFlyer {
    bool active;
    Vec2 from;          /* where the coin was, on screen, when it was taken */
    float delay;        /* seconds before it sets off (coins taken together stagger) */
    float age;          /* seconds since it set off */
    float life;         /* seconds the flight takes */
    float bend;         /* -1 or +1: which way its path swings out */
} MoneyFlyer;

typedef struct Fx {
    BernieAnim bernie;                  /* his frame and his scarf */
    BernieAnim claire;                  /* his sister's frame (the same animation: her scarf and tuft are not drawn) */
    SnowmanScarf snow_scarves[MAX_SNOWMEN];   /* by snowman index */
    float time;                         /* seconds since the effects began */
    bool front_over_him;                /* indoors: what stands in front of him (ROOM_FRONT: a banister) is drawn over him, because he is up
                                         * on the steps (Player.on_steps); on the floor it is behind him (see fx_front_layer.h) */
    int view_w;
    Rng rng;
    Flake flakes[FX_MAX_FLAKES];
    int flake_count;
    int calm_flake_count;   /* how many in calm weather: the storm adds to it */
    float storm;            /* 0 calm .. 1 a snowstorm: Glimmer Lake (fx_flakes.h) */
    float headwind;         /* 0 .. 1: the snow blows to the left, into his face (Blizzard Pass; fx_set_headwind) */
    float gust;             /* 0 .. 1: how hard it blows now: the flakes streak faster */
    Particle particles[FX_MAX_PARTICLES];
    int next_particle;                  /* ring cursor: oldest is replaced */
    ShootingStar shooting_star;
    float next_star_time;

    /* What was seen last tick, to tell when something just happened. */
    bool seen;                          /* false until the first update */
    bool was_on_ground;
    float last_vy;                      /* vertical speed before landing */
    float last_walk_distance;
    float breath_timer;
    int skid_ticks;
    bool was_somersault;                /* spinning last tick */
    int spin_ticks;
    float goal_timer;
    int last_deaths;
    int last_levels;
    int last_room_entries;              /* a rise is a cut too: another room or stage */
    int finale_scene;                   /* the ending's FinaleScene last tick: a new screen starts clean */
    bool boss_hex[MAX_BOSS_HEXES];      /* the Witch's hexes and skulls in the air last tick: each bursts as it ends */
    bool boss_skull[MAX_BOSS_SKULLS];
    ProjectileState last_projectile[2 * MAX_PROJECTILES];   /* Bernie's, then the snowmen's */
    bool cane_standing[MAX_CANES];      /* which canes stood last tick */
    bool arrow_stuck[MAX_STUCK_ARROWS];         /* which spent arrows stood in the snow last tick, and where: each splinters as it goes */
    Vec2 arrow_at[MAX_STUCK_ARROWS];
    bool step_standing[HARPOON_MAX_STEPS];      /* the harpoon's ice steps last tick (cell by cell): each shatters as it lets go */
    int step_col[HARPOON_MAX_STEPS];
    int step_row[HARPOON_MAX_STEPS];
    bool lasso_out;                             /* the Golden Reins' rope was out last tick, its end at lasso_tip: it goes in a glint */
    Vec2 lasso_tip;
    int8_t penguin_state[MAX_PENGUINS];    /* each penguin's PenguinState last tick, -1 if none */
    PresentDip dips[FX_MAX_DIPS];
    uint8_t debris_look[MAX_DEBRIS];    /* wrapping a shattered present wore */
    int trail_ticks[2 * MAX_PROJECTILES];

    /* The golden boomerang. */
    Vec2 boom_trail[FX_BOOM_TRAIL];     /* its middle each of the last ticks, newest first */
    int boom_trail_len;
    int boom_ticks;                     /* ticks it has been in the air */
    bool boom_item_standing;            /* it was stuck in the snow last tick */
    bool boom_was_throwing;             /* ...and he was in the throw */

    /* The Fire Lantern's fireball, and the cave's lava. */
    Vec2 fire_trail[FX_FIRE_TRAIL];     /* its middle each of the last ticks, newest first */
    int fire_trail_len;
    int fire_ticks;                     /* ticks it has been flying */
    int last_lava_falls;                /* the falls into lava so far: a rise is a splash */
    int last_water_falls;               /* the falls into the lake's water so far: a rise is a splash */
    int last_syrup_falls;               /* the falls into the village's syrup so far: a rise is a splash */
    int last_lava_spits;                /* the spits thrown so far: a rise is a burst of sparks at the lake */

    /* Coins and the money counter. */
    MoneyFlyer flyers[FX_MAX_FLYERS];
    int money_shown;                    /* what the counter reads: lags the real sum */
    float money_pop;                    /* 1 as a coin lands, fading to 0: swells the counter */
    uint8_t coin_bounces[MAX_COINS];    /* bounces seen of the coin in each slot */
    bool coin_was_active[MAX_COINS];
    bool coin_was_taken[MAX_COINS];
    uint8_t coin_trail[MAX_COINS];      /* ticks in the air, for the sparkle trail's rhythm */
    Vec2 coin_last[MAX_COINS];          /* where each was last tick */
} Fx;

/* Starts the effects for a screen `view_w` pixels wide, from `seed`. */
void fx_init(Fx *fx, int view_w, uint32_t seed);

/* Observes the game after one simulation tick and advances every effect. */
void fx_update(Fx *fx, const Game *game);

int fx_particle_count(const Fx *fx);

/*
 * A present floats when nothing solid is under it. Only those hover, glow and
 * give off smoke; the ones sitting on the ground or on other blocks stay put.
 */
bool fx_present_floats(const TileMap *map, int col, int row);

/*
 * How far down, in pixels (negative: up), the floating present at (col, row)
 * is drawn from where it is in the map: a slow hover of a pixel or so, plus a
 * dip while something heavy stands on it. Purely visual; it never moves the
 * collision box.
 */
float fx_present_lift(const Fx *fx, int col, int row);

/*
 * The same offset for whatever stands on `body`'s underside: the lift of the
 * floating present under it (the greater if two), or 0 on anything else, so
 * Bernie and the penguins ride their present down and up.
 */
float fx_support_lift(const Fx *fx, const TileMap *map, Rect body);

/*
 * Where `flyer` is now on the screen (pixels), on its way to the "$" of the
 * money counter; false while it is still waiting to set off.
 */
bool fx_flyer_position(const Fx *fx, const MoneyFlyer *flyer, Vec2 *out);

/* The present variant (see tilestyle.h) debris piece `index` came from. */
int fx_debris_look(const Fx *fx, int index);

/*
 * The wind at snowman `index` now, in px/tick^2 blowing toward +x: a steady
 * breeze that gusts and dies down, each snowman in its own phase. It pushes the
 * scarves; nothing else uses it.
 */
float fx_wind(const Fx *fx, int index);

/*
 * Where the golden boomerang's streak is: its middle `age` ticks ago (0 is now),
 * for age from 0 while there is a trail; false past its end.
 */
bool fx_boomerang_trail(const Fx *fx, int age, Vec2 *at);

/* How far through its life a particle is, 0 (new) to 1 (about to vanish). */
float particle_progress(const Particle *particle);

/* Horizontal parallax of each snow layer, as a share of camera movement. */
float fx_flake_parallax(int layer);

#endif /* BERNIE_FX_H */
