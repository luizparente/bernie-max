/*
 * player.h - Bernie Max: movement, jumping, ducking, punching, snow throwing.
 *
 * The player has no explicit state machine. Everything is derived from a few
 * orthogonal facts (on_ground, ducking, action timers), which keeps the
 * controls responsive and makes combinations such as "punch while jumping"
 * or "punch while ducking" work without extra states.
 */
#ifndef BERNIE_PLAYER_H
#define BERNIE_PLAYER_H

#include "items/boomerang.h"
#include "items/candycane.h"
#include "items/fire_lantern.h"
#include "items/fireball.h"
#include "npc/penguin.h"
#include "core/geometry.h"
#include "world/debris.h"
#include "core/input.h"
#include "world/physics.h"
#include "player/projectile.h"
#include "world/tilemap.h"

/* What the renderer should show. */
typedef enum PlayerPose {
    PLAYER_POSE_IDLE,
    PLAYER_POSE_WALK,
    PLAYER_POSE_JUMP,       /* airborne, rising or falling */
    PLAYER_POSE_UPPERCUT,   /* airborne, arm up at a present overhead */
    PLAYER_POSE_SOMERSAULT, /* airborne, tucked and spinning */
    PLAYER_POSE_DUCK,
    PLAYER_POSE_DUCK_WALK,
    PLAYER_POSE_PUNCH,
    PLAYER_POSE_PUNCH_WALK,
    PLAYER_POSE_PUNCH_AIR,
    PLAYER_POSE_PUNCH_DUCK,
    PLAYER_POSE_PUNCH_DUCK_WALK,
    PLAYER_POSE_SNOW_BEND,  /* the snow cycle, in order; its last step, the */
    PLAYER_POSE_SNOW_SCOOP, /* ...and ends with PLAYER_POSE_SNOW_THROW */
    PLAYER_POSE_SNOW_WIND,
    PLAYER_POSE_SNOW_SWING,
    PLAYER_POSE_SNOW_THROW, /* the ball has left his hand: follow-through */
    PLAYER_POSE_CANE_WIND,  /* the same cycle with a candy cane in hand: the */
    PLAYER_POSE_CANE_SWING, /* bend, grab and follow-through poses are shared */
    PLAYER_POSE_BOOM_COIL,  /* the boomerang throw, in order: crouching into it, */
    PLAYER_POSE_BOOM_WIND,  /* ...the arm cocked right back, charged, */
    PLAYER_POSE_BOOM_SNAP,  /* ...the arm snapping through and letting go, */
    PLAYER_POSE_BOOM_FOLLOW,/* ...and the follow-through */
    PLAYER_POSE_BOOM_CATCH, /* the hand held out as it slaps home */
    PLAYER_POSE_CANE_WIND_AIR,  /* a cane thrown in mid-air: the wind-up, the arm */
    PLAYER_POSE_CANE_SWING_AIR, /* ...forward with the cane still in the fist, */
    PLAYER_POSE_THROW_AIR,      /* ...and the follow-through, with the legs of a jump */
    PLAYER_POSE_BOOM_WIND_AIR,  /* the boomerang thrown in mid-air, in order: the */
    PLAYER_POSE_BOOM_SNAP_AIR,  /* wind-up (the coil is skipped), the snap, */
    PLAYER_POSE_BOOM_FOLLOW_AIR,/* and the follow-through */
    PLAYER_POSE_CLIMB       /* hanging on a ladder (two frames: see player_climb_step) */
} PlayerPose;

typedef struct Player {
    Body body;
    float run_scale;            /* how many times his pace she runs at (Claire dashing in after being left behind); 0 reads as 1 */
    float stature;              /* how tall he is next to Bernie (1 = Bernie; his sister Claire is CLAIRE_STATURE); 0 reads as 1, so a zeroed Player is Bernie */
    Facing facing;
    bool on_ground;
    bool on_steps;              /* he last landed on a one-way tile (a step, the gallery, the counter): its risers are walls to him until he lands on solid ground */
    bool dropping_in;           /* coming in from above the screen after a fall, until he first lands: the cave's roof lets him through */
    bool ducking;
    bool jumping;               /* rising because of a jump (variable height) */
    bool somersaulting;         /* in the mid-air somersault (until he lands) */
    bool somersault_used;       /* ...already done in this jump */
    float coyote_timer;         /* seconds left to jump after leaving a ledge */
    float jump_buffer_timer;    /* seconds an early jump press stays valid */
    float punch_timer;          /* seconds left in the punch; 0 when idle */
    float uppercut_timer;       /* arm stays up this long after breaking one */
    bool present_overhead;      /* a present is within reach above his head */
    bool on_snow;               /* standing on ground with snow on top */
    bool on_ice;                /* the tile under his feet is ice (set each tick: he slides, see player_run.c) */
    bool polished;                 /* this stage's ice is a polished floor (the Snow Queen's Halls): he slides farther still (POLISH_*) */
    bool blow_landed;           /* his fist or sword struck a creature this tick (set by player_recoil_from_blow, cleared at the start of every game tick): the one hook the "whack" sound listens to */
    bool snowless;              /* he is somewhere with no snow at all (the house, the cave): set by the game every tick; there
                                 * is nothing to scoop, so no snowball can be thrown, and he never stands "on snow" */
    bool snow_active;           /* in a scoop-and-throw cycle (Shift held) */
    bool cane_throw;            /* ...and it is a candy cane he is throwing */
    bool cane_grabbed;          /* ...and it has been taken from the ground */
    int cane_target;            /* ...which one, in the CaneField */
    int sword_hits;             /* hits left in the cane he wields; 0 = none */
    int grabbed_hits;           /* the wear of the cane he grabbed from the ground for a
                                 * throw: what he keeps if he ducks before throwing it */
    bool snow_thrown;           /* ...and the ball has already left his hand */
    float snow_time;            /* seconds into the cycle */
    float snow_cooldown;        /* seconds before the next cycle may start */
    float walk_distance;        /* pixels walked on the ground, drives the walk cycle */
    float stagger_timer;        /* seconds he reels from a shove: no steering */
    float sticky_timer;         /* seconds he is slowed by icing (STICKY_SPEED_PERCENT of his speed) */
    float invulnerable_timer;   /* seconds before another penguin can shove him */
    bool climbing;              /* hanging on a ladder: no gravity, no punching */
    int ladder_col;             /* ...the column of the ladder he is on */
    bool climb_lock;            /* just off one: not grabbed again until he is clear
                                 * of it or Up and Down are let go */
    float climb_distance;       /* pixels climbed, up or down: drives the hands */

    bool pickup_lock;           /* he has just taken or swapped an item: nothing more is
                                 * taken until he lets go of Down */
    bool throw_airborne;        /* the throw in progress (a cane's or the boomerang's)
                                 * began in the air: it never plants him */

    bool has_lantern;              /* the Fire Lantern is in his hand (at most one thing is) */
    bool lantern_cast;             /* the punch that is under way is a cast: Shift, not a blow (nothing is struck by the fist) */
    bool lantern_released;         /* ...and the fireball has already left his fist */
    bool lantern_is_cannon;        /* the thing in his hand (has_lantern) is the Peppermint Pop Cannon: a tap fires a disc, a held and released fire a swirl */
    bool lantern_is_yoyo;          /* ...or it is the Clockwork Yo-Yo (the Elf Workshop's): a cast throws it (yoyo.h) instead of a fireball */
    bool lantern_is_bell;          /* ...or it is the Winter Staff (Blizzard Pass's): a tap rings it, a hold of BELL_CHARGE_TIME and a release is the charged ring (bell_staff.h) */
    bool lantern_is_torch;         /* ...or it is the Miner's Torch (Abandoned Mine's): a tap lobs a ball of flame that burns where it lands, a hold of TORCH_CHARGE_TIME sends a jet (fireball.h) */
    float torch_cooldown;          /* seconds until the torch may be thrown again (TORCH_COOLDOWN) */
    bool bell_ring;                /* the arm has come forward on a bell cast: the game rings it (game_bell.h) and clears this */
    float wind_push;               /* px/s the wind pushes him now, signed (negative leftward): set by the game each tick (game_wind.h), 0 outside the pass */
    bool in_drift;                 /* he stands in a deep snow drift: he wades at DRIFT_SPEED_PERCENT of his pace (drift.h) */
    bool lantern_is_reins;         /* ...or it is the Golden Reins (Reindeer Stables'): a cast throws a lasso (a FIREBALL_LASSO), and one that finds an iron ring hooks it: he swings (ring.h) */
    bool swinging;                 /* he hangs on a ring's rope: player_update leaves his body to game_rings.h */
    bool lantern_is_bow;           /* ...or it is the Ghost Bow (the Icebound Wreck's): a cast looses a ghost arrow (a FIREBALL_ARROW), fast, level, through every creature on its line, stuck in the first wall */
    bool lantern_is_harpoon;       /* ...or it is the Narwhal Harpoon (Arctic Falls'): a tap throws it (a FIREBALL_HARPOON) that sticks in ice as a step, a hold of HARPOON_CHARGE_TIME a long one that opens a cracked wall (harpoon.h) */
    float harpoon_cooldown;        /* seconds until the harpoon may be thrown again (HARPOON_COOLDOWN) */
    bool lantern_is_watch;         /* ...or it is the Chrono Pocket Watch (the Clocktower's): a tap is a pulse that stops time round him, a hold of WATCH_CHARGE_TIME a wide one */
    bool lantern_is_mirror;        /* ...or it is the Sunlight Hand Mirror (the Snow Queen's Halls'): a tap casts a shaft of light (FIREBALL_SUNBEAM), a hold of MIRROR_CHARGE_TIME a wide one (sunbeam.h) */
    float mirror_cooldown;         /* seconds until the mirror may flash again (MIRROR_COOLDOWN) */
    int mirror_aim;                /* -1 up (Up held), +1 down (Down held in the air), 0 level: where the next shaft goes */
    bool lantern_is_shield;        /* ...or it is the Holly Shield (the Snow Fort's): holding fire raises it (frontal projectiles glance off), holding it and pressing forward dashes (player_shield.h) */
    bool shield_up;                /* the shield is raised now */
    float shield_dash;             /* seconds of dash left (SHIELD_DASH_TIME), 0 = not dashing */
    float shield_cooldown;         /* seconds until he may dash again (SHIELD_DASH_COOLDOWN) */
    unsigned shield_events;        /* what happened this tick (SHIELD_EVENT_*), cleared at the start of each: the sound and the sparks read them */
    float shield_glance;           /* seconds of the glance's spark left */
    bool fan_gust;                 /* the arm has come forward on a fan cast: the game blows it (game_fan.h) and clears this */
    bool gliding;                  /* the fan is open over his head and he sinks slowly (player_glide.h) */
    float fan_cooldown;            /* seconds until the next gust (FAN_COOLDOWN) */
    bool lantern_is_fan;           /* ...or it is the Silver Crane Fan (the Hot Springs'): a cast sends a gust, a hold of FAN_CHARGE_TIME a wide one */
    bool yoyo_throw;               /* the arm has come forward on a yo-yo cast: the game throws it (game_yoyo.h) and clears this */
    int watch_pulse;               /* the watch has opened (1) or opened wide (2): the game starts the pulse (game_watch.h) and clears this */
    float watch_cooldown;          /* seconds before the watch can open again */
    bool cannon_charging;          /* the cannon: fire is held and charging... */
    float cannon_charge;           /* ...seconds so far (CANNON_CHARGE_TIME is a full charge) */
    bool cannon_swirl;             /* the cast that is under way fires the charged swirl (else the disc) */

    bool has_boomerang;         /* the golden boomerang is his: in hand or in the air */
    Boomerang boomerang;        /* ...its flight (flying false when it is in his hand) */
    bool boom_active;           /* in the throw: coil, wind-up, snap, follow-through */
    float boom_time;            /* seconds into it */
    float boom_catch_timer;     /* seconds left of the catch pose */
} Player;

/* Places Bernie standing with his feet at `feet` (bottom-centre of the box). */
void player_init(Player *player, Vec2 feet);

/* The same for someone of another height (his sister Claire): `stature` times his, in the box, the duck and the reach of the fist. */
void player_init_sized(Player *player, Vec2 feet, float stature);

/* The height of the box standing and ducked, for this player's stature. */
float player_stand_height(const Player *player);
float player_duck_height(const Player *player);

/*
 * Parks Bernie for a drop in from above, with his feet at `feet` (above the
 * screen): standing, nothing under way, and empty-handed: he loses a cane he
 * wields (there are plenty more) and the boomerang, in his hand or in the air
 * (whoever called this sticks that back in the ground).
 * He flashes (invulnerable) for RESPAWN_INVULNERABLE_TIME once he is released
 * by player_update again.
 */
void player_respawn(Player *player, Vec2 feet);

/*
 * Advances one tick. Punching, or bumping a head against a ceiling, may
 * destroy breakable tiles in `map` (their fragments go to `debris`);
 * the snow cycle adds snowballs to `projectiles`. Standing in front of a
 * candy cane in `canes` (which may be NULL for none) with Shift throws it
 * instead, and ducking there takes it as a sword. A punch, a sword swing or a
 * somersault landing that reaches a penguin in `penguins` (NULL for none)
 * throws it out of the screen; with a sword that counts as a hit.
 *
 * Items. He holds at most one thing in his hand: a cane (a sword) or the golden
 * boomerang (`boomerang_item`, the one stuck in the snow; may be NULL). Ducking
 * in front of a planted cane or the boomerang takes it. If his hand is already
 * full he swaps: what he holds is stuck back in the ground right where the
 * other one stood (a cane keeps the wear it had) and the other is his. It is a
 * single act, not repeated while Down stays held: to swap back he lets go of
 * Down and ducks again. Nothing is taken or swapped in the middle of an action
 * (a punch, a throw), nor while the boomerang is in the air (his hand is not
 * free to put it down). Whatever kind of item comes next works the same way:
 * it needs only a line in `held_item_of`, `put_down` and `take_up` in player.c.
 *
 * Throwing. A cane in his hand (Shift, a fresh press) and the boomerang (the
 * same) may be thrown in mid-air too, jumping or falling: no wind-up on the
 * ground, he is not planted and keeps whatever momentum he had. (Scooping snow
 * and grabbing a cane from the ground still need him standing.)
 *
 * Ladders: Up (BUTTON_UP) with a ladder at his middle grabs it (Down does too,
 * from the top of one with nothing under his feet). On it gravity stops: Up
 * and Down climb, he is drawn onto the ladder's middle, and he cannot punch or
 * throw. Reaching the top he can step off toward a ledge with a sideways press
 * (a little hop carries him onto it), anywhere a jump (Space, Z, not the Up
 * key) leaves the ladder, and climbing down onto the ground lets go. A shove
 * knocks him off.
 */
void player_update(Player *player, const Input *input, TileMap *map,
                   CaneField *canes, BoomerangPickup *boomerang_item,
                   FireLanternPickup *lantern_item, PenguinField *penguins,
                   ProjectilePool *projectiles, DebrisPool *debris,
                   Fireball *fireball);

/*
 * The Fire Lantern (taken in player_update like the boomerang, from `lantern_item`). Shift, a fresh press, with it in his
 * hand casts a fireball into `fireball` from his fist: a punch's pose and timing, but the fist strikes nothing, and
 * the fireball leaves at PLAYER_LANTERN_RELEASE. Only one fireball may exist at a time: with one on screen, Shift does
 * nothing. While he has the lantern Shift scoops no snow and throws no canes.
 */

/*
 * A penguin shoves him: up and away in `dir` (-1 or +1), cutting short a snow
 * throw, and he cannot be shoved again for PLAYER_INVULNERABLE_TIME. Returns
 * false (and does nothing) while he still cannot be.
 */
bool player_bump(Player *player, int dir);

/*
 * The golden boomerang (taken in player_update, see above). Shift, a fresh press,
 * throws it as long as it is in his hand (not ducking; on the ground or in the
 * air); while he has it Shift scoops no snow and throws no canes. The throw is
 * a cycle of PLAYER_BOOM_* seconds: on the ground planted until
 * PLAYER_BOOM_PLANTED_END, then free to move; it leaves his hand at
 * PLAYER_BOOM_RELEASE. Its flight (boomerang.h) is updated by
 * player_update_boomerang, which a game calls after player_update each tick:
 * it also lets it break presents and knock out the penguins in `penguins`.
 */
void player_update_boomerang(Player *player, TileMap *map, PenguinField *penguins,
                             DebrisPool *debris);

/* Where he holds it out to catch it, and where it rests in his hand. */
Vec2 player_boomerang_hand(const Player *player);

/* True while it is in his hand (his, and not in the air). */
bool player_boomerang_in_hand(const Player *player);

/* True while he wields a cane as a sword. */
bool player_has_sword(const Player *player);

/* True while the sword he wields is the Icy Sword (it never wears, is never thrown, and freezes what it hits). */
bool player_sword_is_icy(const Player *player);

PlayerPose player_pose(const Player *player);

/* Step of the 4-frame walk cycle (0..3). */
int player_walk_step(const Player *player);

/* Where he is in the four-frame climbing cycle (0..3), a step every few pixels
 * climbed, up or down. */
int player_climb_step(const Player *player);

/*
 * Writes the area just under his feet and returns true while a somersault is
 * falling and smashing whatever it lands on (penguins are tested against the
 * same box).
 */
bool player_stomp_rect(const Player *player, Rect *out);

/* Writes the fist hitbox and returns true while a punch can hit things. */
bool player_fist_rect(const Player *player, Rect *out);

#endif /* BERNIE_PLAYER_H */
