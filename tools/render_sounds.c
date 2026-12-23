/*
 * render_sounds.c - Writes every sound effect to a WAV file, to audition them
 * (or look at them in an audio editor) without starting the game.
 *
 *   build/render-sounds [output-dir]       (default build/sounds)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sound/music_tracks.h"
#include "sound/synth.h"

static const char *const names[SOUND_COUNT] = {
    [SOUND_JUMP] = "jump",
    [SOUND_DOUBLE_JUMP] = "double_jump",
    [SOUND_PUNCH] = "punch",
    [SOUND_SNOWMAN_AWAKE] = "snowman_awake",
    [SOUND_PRESENT_BREAK] = "present_break",
    [SOUND_CANE_BREAK] = "cane_break",
    [SOUND_PICKUP] = "pickup",
    [SOUND_HURT] = "hurt",
    [SOUND_CANE_THROW] = "cane_throw",
    [SOUND_PENGUIN_HIT] = "penguin_hit",
    [SOUND_PENGUIN_BANISH] = "penguin_banish",
    [SOUND_SNOW_SCOOP] = "snow_scoop",
    [SOUND_SNOWBALL_THROW] = "snowball_throw",
    [SOUND_SNOWBALL_HIT] = "snowball_hit",
    [SOUND_BOOMERANG_THROW] = "boomerang_throw",
    [SOUND_BOOMERANG_CATCH] = "boomerang_catch",
    [SOUND_BOOMERANG_WHIRR] = "boomerang_whirr",
    [SOUND_COUNTDOWN] = "countdown",
    [SOUND_COIN] = "coin",
    [SOUND_STAGE_CLEAR] = "stage_clear",
    [SOUND_ROOM_SHIFT] = "room_shift",
    [SOUND_FIREBALL_THROW] = "fireball_throw",
    [SOUND_FIREBALL_HIT] = "fireball_hit",
    [SOUND_LAVA_PLUNGE] = "lava_plunge",
    [SOUND_LAVA_BUBBLE] = "lava_bubble",
    [SOUND_LANTERN_PICKUP] = "lantern_pickup",
    [SOUND_BAT_WAKE] = "bat_wake",
    [SOUND_BAT_SCREECH] = "bat_screech",
    [SOUND_BAT_FLAP] = "bat_flap",
    [SOUND_BAT_HIT] = "bat_hit",
    [SOUND_WORM_HIT] = "worm_hit",
    [SOUND_WORM_BURST] = "worm_burst",
    [SOUND_LAVA_SPIT] = "lava_spit",
    [SOUND_GULL_SCREECH] = "gull_screech",
    [SOUND_GULL_FLAP] = "gull_flap",
    [SOUND_GULL_PECK] = "gull_peck",
    [SOUND_GULL_HIT] = "gull_hit",
    [SOUND_SEALION_SNORE] = "sealion_snore",
    [SOUND_SEALION_ROAR] = "sealion_roar",
    [SOUND_SEALION_STEP] = "sealion_step",
    [SOUND_SEALION_HIT] = "sealion_hit",
    [SOUND_SEALION_WARN] = "sealion_warn",
    [SOUND_ICE_BREAKTHROUGH] = "ice_breakthrough",
    [SOUND_WATER_SPLASH] = "water_splash",
    [SOUND_ICE_CRACK] = "ice_crack",
    [SOUND_ICE_BREAK] = "ice_break",
    [SOUND_ICE_FREEZE] = "ice_freeze",
    [SOUND_ICE_THAW] = "ice_thaw",
    [SOUND_ICY_SWORD_PICKUP] = "icy_sword_pickup",
    [SOUND_ICY_SWORD_SWING] = "icy_sword_swing",
    [SOUND_PLANE_ENGINE] = "plane_engine",
    [SOUND_PLANE_WIND] = "plane_wind",
    [SOUND_PLANE_START] = "plane_start",
    [SOUND_PLANE_CLIMB] = "plane_climb",
    [SOUND_PLANE_DIVE] = "plane_dive",
    [SOUND_PLANE_BACKFIRE] = "plane_backfire",
    [SOUND_BIRD_FLAP] = "bird_flap",
    [SOUND_BIRD_CAW] = "bird_caw",
    [SOUND_BIRD_LUNGE] = "bird_lunge",
    [SOUND_BIRD_BUMP] = "bird_bump",
    [SOUND_PLANE_CRASH] = "plane_crash",
    [SOUND_WITCH_WHOOSH] = "witch_whoosh",
    [SOUND_WITCH_LAUGH] = "witch_laugh",
    [SOUND_SYRUP_PLOP] = "syrup_plop",
    [SOUND_SYRUP_BUBBLE] = "syrup_bubble",
    [SOUND_BELT_HALT] = "belt_halt",
    [SOUND_BELT_FLIP] = "belt_flip",
    [SOUND_STEAM_HISS] = "steam_hiss",
    [SOUND_STEAM_BURST] = "steam_burst",
    [SOUND_CUCKOO] = "cuckoo",
    [SOUND_PRESS_WARN] = "press_warn",
    [SOUND_PRESS_SLAM] = "press_slam",
    [SOUND_PRESS_RISE] = "press_rise",
    [SOUND_VALVE_TURN] = "valve_turn",
    [SOUND_MOVER_CLUNK] = "mover_clunk",
    [SOUND_ROLLER_DROP] = "roller_drop",
    [SOUND_ROLLER_POP] = "roller_pop",
    [SOUND_TRUNDLER_STEP] = "trundler_step",
    [SOUND_TRUNDLER_TOPPLE] = "trundler_topple",
    [SOUND_TRUNDLER_CLANG] = "trundler_clang",
    [SOUND_JUMPER_RATTLE] = "jumper_rattle",
    [SOUND_JUMPER_BURST] = "jumper_burst",
    [SOUND_JUMPER_HIT] = "jumper_hit",
    [SOUND_JUMPER_CLOSE] = "jumper_close",
    [SOUND_CHUGGER_WHISTLE] = "chugger_whistle",
    [SOUND_CHUGGER_CHARGE] = "chugger_charge",
    [SOUND_CHUGGER_ARRIVE] = "chugger_arrive",
    [SOUND_CHUGGER_HIT] = "chugger_hit",
    [SOUND_CHUGGER_CLANK] = "chugger_clank",
    [SOUND_CHUGGER_DOWN] = "chugger_down",
    [SOUND_YOYO_PICKUP] = "yoyo_pickup",
    [SOUND_YOYO_THROW] = "yoyo_throw",
    [SOUND_YOYO_SPIN] = "yoyo_spin",
    [SOUND_YOYO_CATCH] = "yoyo_catch",
    [SOUND_YOYO_HIT] = "yoyo_hit",
    [SOUND_CAGE_CRACK] = "cage_crack",
    [SOUND_ELF_FREED] = "elf_freed",
    [SOUND_ELF_CHEER] = "elf_cheer",
    [SOUND_ELVES_FREED] = "elves_freed",
    [SOUND_PASS_WIND] = "pass_wind",
    [SOUND_WIND_GUST] = "wind_gust",
    [SOUND_SNOWBALL_RUMBLE] = "snowball_rumble",
    [SOUND_SNOWBALL_ROLL] = "snowball_roll",
    [SOUND_SNOWBALL_BURST] = "snowball_burst",
    [SOUND_SNOWBALL_SLED] = "snowball_sled",
    [SOUND_SNOWBALL_LAND] = "snowball_land",
    [SOUND_ICICLE_SHAKE] = "icicle_shake",
    [SOUND_ICICLE_DROP] = "icicle_drop",
    [SOUND_ICICLE_SHATTER] = "icicle_shatter",
    [SOUND_LEDGE_CRUMBLE] = "ledge_crumble",
    [SOUND_WANDERER_STEP] = "wanderer_step",
    [SOUND_WANDERER_RISE] = "wanderer_rise",
    [SOUND_WANDERER_GROAN] = "wanderer_groan",
    [SOUND_WANDERER_HIT] = "wanderer_hit",
    [SOUND_SWORDSMAN_STEP] = "swordsman_step",
    [SOUND_SWORDSMAN_RAISE] = "swordsman_raise",
    [SOUND_SWORDSMAN_LUNGE] = "swordsman_lunge",
    [SOUND_SWORDSMAN_HIT] = "swordsman_hit",
    [SOUND_ARCHER_DRAW] = "archer_draw",
    [SOUND_ARCHER_FIRE] = "archer_fire",
    [SOUND_ARCHER_HIT] = "archer_hit",
    [SOUND_ARROW_STICK] = "arrow_stick",
    [SOUND_BELL_PICKUP] = "bell_pickup",
    [SOUND_BELL_RING] = "bell_ring",
    [SOUND_BELL_READY] = "bell_ready",
    [SOUND_BELL_CHARGED] = "bell_charged",
    [SOUND_BELL_HIT] = "bell_hit",
    [SOUND_TRAVELER_CRACK] = "traveler_crack",
    [SOUND_TRAVELER_FREED] = "traveler_freed",
    [SOUND_TRAVELER_CHEER] = "traveler_cheer",
    [SOUND_TRAVELERS_FREED] = "travelers_freed",
    [SOUND_SNOWBANK_ENTER] = "snowbank_enter",
    [SOUND_BELL_DEFLECT] = "bell_deflect",
    [SOUND_LIST_CREAK] = "list_creak",
    [SOUND_LIST_SHIFT] = "list_shift",
    [SOUND_BARREL_RUMBLE] = "barrel_rumble",
    [SOUND_BARREL_BOUNCE] = "barrel_bounce",
    [SOUND_BARREL_BURST] = "barrel_burst",
    [SOUND_SCUTTLER_SKITTER] = "scuttler_skitter",
    [SOUND_SCUTTLER_TUCK] = "scuttler_tuck",
    [SOUND_SCUTTLER_HIT] = "scuttler_hit",
    [SOUND_PARROT_SQUAWK] = "parrot_squawk",
    [SOUND_PARROT_DIVE] = "parrot_dive",
    [SOUND_PARROT_FLAP] = "parrot_flap",
    [SOUND_PARROT_HIT] = "parrot_hit",
    [SOUND_CANNONEER_FUSE] = "cannoneer_fuse",
    [SOUND_CANNONEER_FIRE] = "cannoneer_fire",
    [SOUND_CANNONEER_HURT] = "cannoneer_hurt",
    [SOUND_CANNONEER_HIT] = "cannoneer_hit",
    [SOUND_CANNONBALL_BURST] = "cannonball_burst",
    [SOUND_BOW_PICKUP] = "bow_pickup",
    [SOUND_BOW_LOOSE] = "bow_loose",
    [SOUND_BOW_HIT] = "bow_hit",
    [SOUND_BOW_THUNK] = "bow_thunk",
    [SOUND_HARPOON_PICKUP] = "harpoon_pickup",
    [SOUND_HARPOON_THROW] = "harpoon_throw",
    [SOUND_HARPOON_STICK] = "harpoon_stick",
    [SOUND_HARPOON_PIERCE] = "harpoon_pierce",
    [SOUND_HARPOON_HIT] = "harpoon_hit",
    [SOUND_HARPOON_STEP_GONE] = "harpoon_step_gone",
    [SOUND_TROOPER_LEAN] = "trooper_lean",
    [SOUND_TROOPER_SLIDE] = "trooper_slide",
    [SOUND_TROOPER_DIZZY] = "trooper_dizzy",
    [SOUND_TROOPER_HIT] = "trooper_hit",
    [SOUND_TROOPER_WADDLE] = "trooper_waddle",
    [SOUND_PIRANHA_RIPPLE] = "piranha_ripple",
    [SOUND_PIRANHA_LEAP] = "piranha_leap",
    [SOUND_PIRANHA_SPLASH] = "piranha_splash",
    [SOUND_PIRANHA_HIT] = "piranha_hit",
    [SOUND_WALRUS_STEP] = "walrus_step",
    [SOUND_WALRUS_BELLOW] = "walrus_bellow",
    [SOUND_WALRUS_SLAM] = "walrus_slam",
    [SOUND_WALRUS_HIT] = "walrus_hit",
    [SOUND_COG_TICK] = "cog_tick",
    [SOUND_COG_REAR] = "cog_rear",
    [SOUND_COG_NIP] = "cog_nip",
    [SOUND_COG_HIT] = "cog_hit",
    [SOUND_SENTRY_CHIME] = "sentry_chime",
    [SOUND_SENTRY_LAUNCH] = "sentry_launch",
    [SOUND_SENTRY_CLACK] = "sentry_clack",
    [SOUND_SENTRY_SHUT] = "sentry_shut",
    [SOUND_SENTRY_HIT] = "sentry_hit",
    [SOUND_GARGOYLE_REAR] = "gargoyle_rear",
    [SOUND_GARGOYLE_SLAM] = "gargoyle_slam",
    [SOUND_GARGOYLE_RING] = "gargoyle_ring",
    [SOUND_GARGOYLE_HURT] = "gargoyle_hurt",
    [SOUND_GARGOYLE_HIT] = "gargoyle_hit",
    [SOUND_PENDULUM_TOCK] = "pendulum_tock",
    [SOUND_PAWL_CLICK] = "pawl_click",
    [SOUND_PAWL_SNAP] = "pawl_snap",
    [SOUND_WEIGHT_DROP] = "weight_drop",
    [SOUND_WEIGHT_THUD] = "weight_thud",
    [SOUND_TEETH_CLANK] = "teeth_clank",
    [SOUND_CLOCK_LEVER] = "clock_lever",
    [SOUND_CLOCK_WIND] = "clock_wind",
    [SOUND_TUBE_IN] = "tube_in",
    [SOUND_TUBE_OUT] = "tube_out",
    [SOUND_BRASS_PANEL] = "brass_panel",
    [SOUND_MOUSE_CRACK] = "mouse_crack",
    [SOUND_MOUSE_FREED] = "mouse_freed",
    [SOUND_MOUSE_CHEER] = "mouse_cheer",
    [SOUND_MICE_FREED] = "mice_freed",
    [SOUND_WATCH_PICKUP] = "watch_pickup",
    [SOUND_WATCH_CHARGED] = "watch_charged",
    [SOUND_WATCH_PULSE] = "watch_pulse",
    [SOUND_WATCH_WIDE] = "watch_wide",
    [SOUND_WATCH_END] = "watch_end",
    [SOUND_MIDNIGHT_TOLL] = "midnight_toll",
    [SOUND_GEAR_FREE] = "gear_free",
    [SOUND_BLOW] = "blow",
    [SOUND_WALRUS_CRACK] = "walrus_crack",
    [SOUND_VENT_HISS] = "vent_hiss",
    [SOUND_MACAQUE_STEP] = "macaque_step",
    [SOUND_MACAQUE_HOP] = "macaque_hop",
    [SOUND_MACAQUE_LAND] = "macaque_land",
    [SOUND_MACAQUE_ADJUST] = "macaque_adjust",
    [SOUND_MACAQUE_HIT] = "macaque_hit",
    [SOUND_WISP_WHISTLE] = "wisp_whistle",
    [SOUND_WISP_BURST] = "wisp_burst",
    [SOUND_WISP_HIT] = "wisp_hit",
    [SOUND_TOAD_GURGLE] = "toad_gurgle",
    [SOUND_TOAD_SPIT] = "toad_spit",
    [SOUND_TOAD_SPLASH] = "toad_splash",
    [SOUND_TOAD_HOP] = "toad_hop",
    [SOUND_TOAD_LAND] = "toad_land",
    [SOUND_TOAD_HURT] = "toad_hurt",
    [SOUND_TOAD_HIT] = "toad_hit",
    [SOUND_SPRING_BUBBLE] = "spring_bubble",
    [SOUND_SPRING_ERUPT] = "spring_erupt",
    [SOUND_VENT_PUFF] = "vent_puff",
    [SOUND_DRIP_SHAKE] = "drip_shake",
    [SOUND_DRIP_SHATTER] = "drip_shatter",
    [SOUND_ROCK_SPIKE] = "rock_spike",
    [SOUND_SCALD_SPLASH] = "scald_splash",
    [SOUND_PLANK_CREAK] = "plank_creak",
    [SOUND_PLANK_BREAK] = "plank_break",
    [SOUND_FAN_PICKUP] = "fan_pickup",
    [SOUND_FAN_GUST] = "fan_gust",
    [SOUND_FAN_GALE] = "fan_gale",
    [SOUND_FAN_GLIDE] = "fan_glide",
    [SOUND_CURTAIN_PART] = "curtain_part",
    [SOUND_BAMBOO_GATE] = "bamboo_gate",
    [SOUND_SPRING_LEVER] = "spring_lever",
    [SOUND_BUN_COIN] = "bun_coin",
    [SOUND_SPRING_CHARM] = "spring_charm",
    [SOUND_MONKEY_CRACK] = "monkey_crack",
    [SOUND_MONKEY_FREED] = "monkey_freed",
    [SOUND_MONKEY_CHEER] = "monkey_cheer",
    [SOUND_MONKEYS_FREED] = "monkeys_freed",
    [SOUND_GEYSER_BUBBLE] = "geyser_bubble",
    [SOUND_GEYSER_ERUPT] = "geyser_erupt",
    [SOUND_FLOE_CREAK] = "floe_creak",
    [SOUND_SEAL_CRACK] = "seal_crack",
    [SOUND_SEAL_FREED] = "seal_freed",
    [SOUND_SEAL_CHEER] = "seal_cheer",
    [SOUND_SEALS_FREED] = "seals_freed",
    [SOUND_SHIP_BELL] = "ship_bell",
    [SOUND_DECKHAND_CRACK] = "deckhand_crack",
    [SOUND_DECKHAND_FREED] = "deckhand_freed",
    [SOUND_DECKHAND_CHEER] = "deckhand_cheer",
    [SOUND_SCUTTLER_TREMBLE] = "scuttler_tremble",
    [SOUND_SCUTTLER_BURST] = "scuttler_burst",
    [SOUND_DECKHANDS_FREED] = "deckhands_freed",
    [SOUND_MINER_HOORAY] = "miner_hooray",
    [SOUND_MINERS_FREED] = "miners_freed",
    [SOUND_QUAKE_RUMBLE] = "quake_rumble",
    [SOUND_QUAKE_HEAVE] = "quake_heave",
    [SOUND_FORT_LEVER] = "fort_lever",
    [SOUND_BRIDGE_LOWER] = "bridge_lower",
    [SOUND_GATE_CHAIN] = "gate_chain",
    [SOUND_GATE_SLAM] = "gate_slam",
    [SOUND_CATAPULT_CREAK] = "catapult_creak",
    [SOUND_CATAPULT_LAUNCH] = "catapult_launch",
    [SOUND_CATAPULT_LAND] = "catapult_land",
    [SOUND_PUP_BARK] = "pup_bark",
    [SOUND_PUP_FREE] = "pup_free",
    [SOUND_SLIDER_SCRAPE] = "slider_scrape",
    [SOUND_BANNER_SHATTER] = "banner_shatter",
    [SOUND_SNOWLING_CLANK] = "snowling_clank",
    [SOUND_SNOWLING_WINDUP] = "snowling_windup",
    [SOUND_SNOWLING_JAB] = "snowling_jab",
    [SOUND_SNOWLING_HIT] = "snowling_hit",
    [SOUND_KITE_FLAP] = "kite_flap",
    [SOUND_KITE_ROCK] = "kite_rock",
    [SOUND_KITE_DROP] = "kite_drop",
    [SOUND_KITE_BOMB_BURST] = "kite_bomb_burst",
    [SOUND_KITE_HIT] = "kite_hit",
    [SOUND_KNIGHT_STEP] = "knight_step",
    [SOUND_KNIGHT_SCRAPE] = "knight_scrape",
    [SOUND_KNIGHT_CHARGE] = "knight_charge",
    [SOUND_KNIGHT_CRACK] = "knight_crack",
    [SOUND_KNIGHT_HIT] = "knight_hit",
    [SOUND_SHIELD_PICKUP] = "shield_pickup",
    [SOUND_SHIELD_RAISE] = "shield_raise",
    [SOUND_SHIELD_GLANCE] = "shield_glance",
    [SOUND_SHIELD_DASH] = "shield_dash",
    [SOUND_SHIELD_SMASH] = "shield_smash",
    [SOUND_SCARECROW_RUSTLE] = "scarecrow_rustle",
    [SOUND_SCARECROW_RAISE] = "scarecrow_raise",
    [SOUND_SCARECROW_LUNGE] = "scarecrow_lunge",
    [SOUND_SCARECROW_HIT] = "scarecrow_hit",
    [SOUND_CROW_CAW] = "crow_caw",
    [SOUND_CROW_FLAP] = "crow_flap",
    [SOUND_CROW_DROP] = "crow_drop",
    [SOUND_CROW_CLANG] = "crow_clang",
    [SOUND_CROW_HIT] = "crow_hit",
    [SOUND_BRUTE_STEP] = "brute_step",
    [SOUND_BRUTE_WHIRL] = "brute_whirl",
    [SOUND_BRUTE_SWING] = "brute_swing",
    [SOUND_BRUTE_HURT] = "brute_hurt",
    [SOUND_BRUTE_HIT] = "brute_hit",
    [SOUND_REINS_PICKUP] = "reins_pickup",
    [SOUND_REINS_LASH] = "reins_lash",
    [SOUND_REINS_HOOK] = "reins_hook",
    [SOUND_REINS_LET_GO] = "reins_let_go",
    [SOUND_REINS_HIT] = "reins_hit",
    [SOUND_CALF_CRACK] = "calf_crack",
    [SOUND_CALF_FREED] = "calf_freed",
    [SOUND_CALF_BLEAT] = "calf_bleat",
    [SOUND_CALVES_FREED] = "calves_freed",
    [SOUND_GREMLIN_SKITTER] = "gremlin_skitter",
    [SOUND_GREMLIN_HISS] = "gremlin_hiss",
    [SOUND_GREMLIN_HIT] = "gremlin_hit",
    [SOUND_SWOOPER_SQUEAK] = "swooper_squeak",
    [SOUND_SWOOPER_DIVE] = "swooper_dive",
    [SOUND_SWOOPER_FLAP] = "swooper_flap",
    [SOUND_SWOOPER_PERCH] = "swooper_perch",
    [SOUND_SWOOPER_HIT] = "swooper_hit",
    [SOUND_GOLEM_STEP] = "golem_step",
    [SOUND_GOLEM_PULSE] = "golem_pulse",
    [SOUND_GOLEM_SLAM] = "golem_slam",
    [SOUND_GOLEM_CLINK] = "golem_clink",
    [SOUND_GOLEM_HIT] = "golem_hit",
    [SOUND_GOLEM_CRUMBLE] = "golem_crumble",
    [SOUND_TORCH_PICKUP] = "torch_pickup",
    [SOUND_TORCH_THROW] = "torch_throw",
    [SOUND_TORCH_LAND] = "torch_land",
    [SOUND_TORCH_STREAM] = "torch_stream",
    [SOUND_TORCH_HIT] = "torch_hit",
    [SOUND_ROCK_CREAK] = "rock_creak",
    [SOUND_ROCK_LAND] = "rock_land",
    [SOUND_ROCK_PATTER] = "rock_patter",
    [SOUND_BOULDER_ROLL] = "boulder_roll",
    [SOUND_MINE_DRIP] = "mine_drip",
    [SOUND_TIMBER_CRACK] = "timber_crack",
    [SOUND_LEVER_CLUNK] = "lever_clunk",
    [SOUND_MINER_CHEER] = "miner_cheer",
    [SOUND_CART_CLATTER] = "cart_clatter",
    [SOUND_CAGE_HAUL] = "cage_haul",
    [SOUND_SPIKE_RUST] = "spike_rust",
    [SOUND_SWING_CREAK] = "swing_creak",
    [SOUND_DRILL_WHINE] = "drill_whine",
    [SOUND_BARREL_ENTER] = "barrel_enter",
    [SOUND_CHEST_OPEN] = "chest_open",
    [SOUND_SNOWBANK_EXIT] = "snowbank_exit",
    [SOUND_WORKSHOP_WIND_DOWN] = "workshop_wind_down",
    [SOUND_WARP_ENTER] = "warp_enter",
    [SOUND_WARP_EXIT] = "warp_exit",
    [SOUND_COG_CLACK] = "cog_clack",
    [SOUND_TINSEL_JINGLE] = "tinsel_jingle",
    [SOUND_GEAR_TICK] = "gear_tick",
    [SOUND_ATTIC_OPEN] = "attic_open",
    [SOUND_CLAIRE_HOP] = "claire_hop",
    [SOUND_DIALOG_BLIP] = "dialog_blip",
    [SOUND_DIALOG_NEXT] = "dialog_next",
    [SOUND_SLIDE_RUNNER] = "slide_runner",
    [SOUND_SLIDE_RUMBLE_LOOP] = "slide_rumble_loop",
    [SOUND_SLIDE_HOP] = "slide_hop",
    [SOUND_SLIDE_LAUNCH] = "slide_launch",
    [SOUND_SLIDE_LAND_SOFT] = "slide_land_soft",
    [SOUND_SLIDE_LAND_CLEAN] = "slide_land_clean",
    [SOUND_SLIDE_LAND_ROUGH] = "slide_land_rough",
    [SOUND_SLIDE_LAND_HARD] = "slide_land_hard",
    [SOUND_SLIDE_HIT_STONE] = "slide_hit_stone",
    [SOUND_SLIDE_HIT_ROCK] = "slide_hit_rock",
    [SOUND_SLIDE_ICE_SHATTER] = "slide_ice_shatter",
    [SOUND_SLIDE_SNOWMAN_BURST] = "slide_snowman_burst",
    [SOUND_SLIDE_SNOWMAN_POPPED] = "slide_snowman_popped",
    [SOUND_SLIDE_THROW] = "slide_throw",
    [SOUND_SLIDE_SPLAT] = "slide_splat",
    [SOUND_SLIDE_GIFT] = "slide_gift",
    [SOUND_SLIDE_SURFACE_ICE] = "slide_surface_ice",
    [SOUND_SLIDE_SURFACE_POWDER] = "slide_surface_powder",
    [SOUND_SLIDE_BANNER] = "slide_banner",
    [SOUND_SLIDE_RUMBLE] = "slide_rumble",
    [SOUND_SLIDE_CRASH] = "slide_crash",
    [SOUND_SLIDE_FINISH] = "slide_finish",
    [SOUND_GRUNT_WOBBLE] = "grunt_wobble",
    [SOUND_GRUNT_SQUISH] = "grunt_squish",
    [SOUND_GRUNT_POP] = "grunt_pop",
    [SOUND_SNIPER_FIRE] = "sniper_fire",
    [SOUND_BLOB_SPLAT] = "blob_splat",
    [SOUND_BLOB_STICK] = "blob_stick",
    [SOUND_SNIPER_CRUMBLE] = "sniper_crumble",
    [SOUND_CRUSHER_HOP] = "crusher_hop",
    [SOUND_CRUSHER_LAND] = "crusher_land",
    [SOUND_CRUSHER_HIT] = "crusher_hit",
    [SOUND_CRUSHER_BREAK] = "crusher_break",
    [SOUND_CANNON_PICKUP] = "cannon_pickup",
    [SOUND_CANNON_DISC] = "cannon_disc",
    [SOUND_CANNON_SWIRL] = "cannon_swirl",
    [SOUND_CANNON_CHARGED] = "cannon_charged",
    [SOUND_CANNON_BOUNCE] = "cannon_bounce",
    [SOUND_CANNON_POP] = "cannon_pop",
    [SOUND_TANK_LOB] = "tank_lob",
    [SOUND_TANK_BURST] = "tank_burst",
    [SOUND_TANK_CHARGE] = "tank_charge",
    [SOUND_TANK_CRASH] = "tank_crash",
    [SOUND_TANK_CLANG] = "tank_clang",
    [SOUND_TANK_HIT] = "tank_hit",
    [SOUND_TANK_VENT] = "tank_vent",
    [SOUND_TANK_EXPLODE] = "tank_explode",
    [SOUND_VILLAGER_CRACK] = "villager_crack",
    [SOUND_VILLAGER_FREED] = "villager_freed",
    [SOUND_VILLAGER_CHEER] = "villager_cheer",
    [SOUND_VILLAGERS_FREED] = "villagers_freed",
    [SOUND_SPRING_BOING] = "spring_boing",
    [SOUND_SPIKE_CLINK] = "spike_clink",
    [SOUND_ARENA_DOOR_RISE] = "arena_door_rise",
    [SOUND_ARENA_DOOR_SHUT] = "arena_door_shut"
};

static void put_u16(FILE *file, unsigned value)
{
    fputc((int)(value & 0xff), file);
    fputc((int)((value >> 8) & 0xff), file);
}

static void put_u32(FILE *file, unsigned long value)
{
    put_u16(file, (unsigned)(value & 0xffff));
    put_u16(file, (unsigned)((value >> 16) & 0xffff));
}

/* A 16-bit PCM WAV file of `channels` interleaved channels, `frames` long. */
static bool write_wav(const char *path, const int16_t *data, int frames, int channels)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return false;
    }
    const unsigned long bytes = (unsigned long)frames * (unsigned long)channels * 2u;
    fputs("RIFF", file);
    put_u32(file, 36u + bytes);
    fputs("WAVEfmt ", file);
    put_u32(file, 16u);
    put_u16(file, 1u);                                  /* PCM */
    put_u16(file, (unsigned)channels);
    put_u32(file, SYNTH_RATE);
    put_u32(file, (unsigned long)SYNTH_RATE * (unsigned long)channels * 2u);
    put_u16(file, (unsigned)channels * 2u);
    put_u16(file, 16u);
    fputs("data", file);
    put_u32(file, bytes);
    for (long i = 0; i < (long)frames * channels; i++) {
        put_u16(file, (unsigned)(uint16_t)data[i]);
    }
    return fclose(file) == 0;
}

/* A soundtrack, once, and twice in a row to hear the loop's seam: `stem`.wav and `stem`_two_loops.wav. */
static bool write_soundtrack(const char *dir, MusicTrack track, const char *stem)
{
    Music music;
    if (!music_track_render(track, &music)) {
        fprintf(stderr, "could not render the soundtrack %s\n", stem);
        return false;
    }
    char path[512];
    bool ok = true;

    snprintf(path, sizeof path, "%s/%s.wav", dir, stem);
    ok = write_wav(path, music.data, music.frames, 2);
    printf("%s (%s, %d s, loops)\n", path, music_track_name(track), music.frames / MUSIC_RATE);

    int16_t *twice = malloc((size_t)music.frames * 4 * sizeof *twice);
    if (twice != NULL) {
        memcpy(twice, music.data, (size_t)music.frames * 2 * sizeof *twice);
        memcpy(twice + (size_t)music.frames * 2, music.data, (size_t)music.frames * 2 * sizeof *twice);
        snprintf(path, sizeof path, "%s/%s_two_loops.wav", dir, stem);
        ok = write_wav(path, twice, music.frames * 2, 2) && ok;
        printf("%s (the same twice: the seam is at %d s)\n", path, music.frames / MUSIC_RATE);
        free(twice);
    }
    music_free(&music);
    return ok;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "build/sounds";
    int status = EXIT_SUCCESS;

    for (int id = 0; id < SOUND_COUNT; id++) {
        Sample sample;
        char path[512];
        if (!synth_render((SoundId)id, &sample)) {
            fprintf(stderr, "could not render %s\n", names[id]);
            return EXIT_FAILURE;
        }
        snprintf(path, sizeof path, "%s/%s.wav", dir, names[id]);
        if (write_wav(path, sample.data, sample.length, 1)) {
            printf("%s (%.2f s)\n", path, (double)synth_duration((SoundId)id));
        } else {
            fprintf(stderr, "could not write %s\n", path);
            status = EXIT_FAILURE;
        }
        sample_free(&sample);
    }
    static const char *const stems[MUSIC_TRACK_COUNT] = {
        [MUSIC_TRACK_WINTER] = "soundtrack",
        [MUSIC_TRACK_MAP] = "soundtrack_map",
        [MUSIC_TRACK_HOUSE] = "soundtrack_house",
        [MUSIC_TRACK_CAVE] = "soundtrack_cave",
        [MUSIC_TRACK_LAKE] = "soundtrack_lake",
        [MUSIC_TRACK_SKY] = "soundtrack_sky",
        [MUSIC_TRACK_VILLAGE] = "soundtrack_village",
        [MUSIC_TRACK_FOUNDRY] = "soundtrack_foundry",
        [MUSIC_TRACK_WORKSHOP] = "soundtrack_workshop",
        [MUSIC_TRACK_BOILER] = "soundtrack_boiler",
        [MUSIC_TRACK_PASS] = "soundtrack_pass",
        [MUSIC_TRACK_PASS_ROLL] = "soundtrack_pass_roll",
        [MUSIC_TRACK_SLIDE] = "soundtrack_slide",
        [MUSIC_TRACK_SLIDE_STEEP] = "soundtrack_slide_steep",
        [MUSIC_TRACK_SLIDE_AVALANCHE] = "soundtrack_slide_avalanche",
        [MUSIC_TRACK_WRECK] = "soundtrack_wreck",
        [MUSIC_TRACK_WRECK_GUNS] = "soundtrack_wreck_guns",
        [MUSIC_TRACK_MINE] = "soundtrack_mine",
        [MUSIC_TRACK_MINE_RAIL] = "soundtrack_mine_rail",
        [MUSIC_TRACK_MINE_WARM] = "soundtrack_mine_warm",
        [MUSIC_TRACK_FORT] = "soundtrack_fort",
        [MUSIC_TRACK_FORT_TENSE] = "soundtrack_fort_tense",
        [MUSIC_TRACK_FORT_FANFARE] = "soundtrack_fort_fanfare",
        [MUSIC_TRACK_STABLES] = "soundtrack_stables",
        [MUSIC_TRACK_STABLES_TENSE] = "soundtrack_stables_tense",
        [MUSIC_TRACK_FALLS] = "soundtrack_falls",
        [MUSIC_TRACK_FALLS_RAPIDS] = "soundtrack_falls_rapids",
        [MUSIC_TRACK_CLOCKTOWER] = "soundtrack_clocktower", [MUSIC_TRACK_CLOCKTOWER_BELL] = "soundtrack_clocktower_bell",
        [MUSIC_TRACK_HOTSPRINGS] = "soundtrack_hotsprings",
        [MUSIC_TRACK_HOTSPRINGS_BOIL] = "soundtrack_hotsprings_boil",
        [MUSIC_TRACK_HALLS] = "soundtrack_halls",
        [MUSIC_TRACK_THRONE] = "soundtrack_throne",
        [MUSIC_TRACK_CATACOMBS] = "soundtrack_catacombs",
        [MUSIC_TRACK_WITCH] = "soundtrack_witch",
        [MUSIC_TRACK_CEMETERY] = "soundtrack_cemetery",
        [MUSIC_TRACK_SHOWDOWN] = "soundtrack_showdown",
        [MUSIC_TRACK_SLEIGH] = "soundtrack_sleigh",
        [MUSIC_TRACK_THE_END] = "soundtrack_the_end"
    };
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        if (!write_soundtrack(dir, (MusicTrack)t, stems[t])) {
            status = EXIT_FAILURE;
        }
    }
    return status;
}
