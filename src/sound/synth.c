#include "sound/synth.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

#include "core/mathutil.h"
#include "core/tuning.h"
#include "sound/voice_barney_bark.h"
#include "sound/voice_barney_hop.h"
#include "sound/voice_barney_yip.h"
#include "sound/voice_calf_crack.h"
#include "sound/voice_calf_freed.h"
#include "sound/voice_calf_bleat.h"
#include "sound/voice_calves_freed.h"
#include "sound/voice_reins_pickup.h"
#include "sound/voice_reins_lash.h"
#include "sound/voice_reins_hook.h"
#include "sound/voice_reins_let_go.h"
#include "sound/voice_reins_hit.h"
#include "sound/voice_scarecrow_rustle.h"
#include "sound/voice_scarecrow_raise.h"
#include "sound/voice_scarecrow_lunge.h"
#include "sound/voice_scarecrow_hit.h"
#include "sound/voice_crow_caw.h"
#include "sound/voice_crow_flap.h"
#include "sound/voice_crow_drop.h"
#include "sound/voice_crow_clang.h"
#include "sound/voice_crow_hit.h"
#include "sound/voice_brute_step.h"
#include "sound/voice_brute_whirl.h"
#include "sound/voice_brute_swing.h"
#include "sound/voice_brute_hurt.h"
#include "sound/voice_brute_hit.h"
#include "sound/voice_arena_door_shut.h"
#include "sound/voice_belt_halt.h"
#include "sound/voice_belt_flip.h"
#include "sound/voice_steam_hiss.h"
#include "sound/voice_steam_burst.h"
#include "sound/voice_cuckoo.h"
#include "sound/voice_press_warn.h"
#include "sound/voice_press_slam.h"
#include "sound/voice_press_rise.h"
#include "sound/voice_valve_turn.h"
#include "sound/voice_warp_enter.h"
#include "sound/voice_warp_exit.h"
#include "sound/voice_cog_clack.h"
#include "sound/voice_tinsel_jingle.h"
#include "sound/voice_gear_tick.h"
#include "sound/voice_attic_open.h"
#include "sound/voice_claire_hop.h"
#include "sound/voice_dialog_blip.h"
#include "sound/voice_dialog_next.h"
#include "sound/voice_pass_wind.h"
#include "sound/voice_wind_gust.h"
#include "sound/voice_slide_runner.h"
#include "sound/voice_slide_rumble_loop.h"
#include "sound/voice_slide_hop.h"
#include "sound/voice_slide_launch.h"
#include "sound/voice_slide_land_soft.h"
#include "sound/voice_slide_land_clean.h"
#include "sound/voice_slide_land_rough.h"
#include "sound/voice_slide_land_hard.h"
#include "sound/voice_slide_hit_stone.h"
#include "sound/voice_slide_hit_rock.h"
#include "sound/voice_slide_ice_shatter.h"
#include "sound/voice_slide_snowman_burst.h"
#include "sound/voice_slide_snowman_popped.h"
#include "sound/voice_slide_throw.h"
#include "sound/voice_slide_splat.h"
#include "sound/voice_slide_gift.h"
#include "sound/voice_slide_surface_ice.h"
#include "sound/voice_slide_surface_powder.h"
#include "sound/voice_slide_banner.h"
#include "sound/voice_slide_rumble.h"
#include "sound/voice_slide_crash.h"
#include "sound/voice_slide_finish.h"
#include "sound/voice_snowball_rumble.h"
#include "sound/voice_snowball_roll.h"
#include "sound/voice_snowball_burst.h"
#include "sound/voice_snowball_sled.h"
#include "sound/voice_snowball_land.h"
#include "sound/voice_icicle_shake.h"
#include "sound/voice_icicle_drop.h"
#include "sound/voice_icicle_shatter.h"
#include "sound/voice_ledge_crumble.h"
#include "sound/voice_wanderer_step.h"
#include "sound/voice_wanderer_rise.h"
#include "sound/voice_wanderer_groan.h"
#include "sound/voice_wanderer_hit.h"
#include "sound/voice_swordsman_step.h"
#include "sound/voice_swordsman_raise.h"
#include "sound/voice_swordsman_lunge.h"
#include "sound/voice_swordsman_hit.h"
#include "sound/voice_archer_draw.h"
#include "sound/voice_archer_fire.h"
#include "sound/voice_archer_hit.h"
#include "sound/voice_arrow_stick.h"
#include "sound/voice_bell_pickup.h"
#include "sound/voice_bell_ring.h"
#include "sound/voice_bell_ready.h"
#include "sound/voice_bell_charged.h"
#include "sound/voice_bell_hit.h"
#include "sound/voice_bell_deflect.h"
#include "sound/voice_miner_hooray.h"
#include "sound/voice_miners_freed.h"
#include "sound/voice_quake_heave.h"
#include "sound/voice_quake_rumble.h"
#include "sound/voice_gremlin_skitter.h"
#include "sound/voice_gremlin_hiss.h"
#include "sound/voice_gremlin_hit.h"
#include "sound/voice_swooper_squeak.h"
#include "sound/voice_swooper_dive.h"
#include "sound/voice_swooper_flap.h"
#include "sound/voice_swooper_perch.h"
#include "sound/voice_swooper_hit.h"
#include "sound/voice_golem_step.h"
#include "sound/voice_golem_pulse.h"
#include "sound/voice_golem_slam.h"
#include "sound/voice_golem_clink.h"
#include "sound/voice_golem_hit.h"
#include "sound/voice_golem_crumble.h"
#include "sound/voice_torch_pickup.h"
#include "sound/voice_torch_throw.h"
#include "sound/voice_torch_land.h"
#include "sound/voice_torch_stream.h"
#include "sound/voice_torch_hit.h"
#include "sound/voice_rock_creak.h"
#include "sound/voice_rock_land.h"
#include "sound/voice_rock_patter.h"
#include "sound/voice_boulder_roll.h"
#include "sound/voice_mine_drip.h"
#include "sound/voice_timber_crack.h"
#include "sound/voice_lever_clunk.h"
#include "sound/voice_miner_cheer.h"
#include "sound/voice_cart_clatter.h"
#include "sound/voice_cage_haul.h"
#include "sound/voice_spike_rust.h"
#include "sound/voice_swing_creak.h"
#include "sound/voice_drill_whine.h"
#include "sound/voice_barrel_enter.h"
#include "sound/voice_chest_open.h"
#include "sound/voice_traveler_crack.h"
#include "sound/voice_traveler_freed.h"
#include "sound/voice_traveler_cheer.h"
#include "sound/voice_travelers_freed.h"
#include "sound/voice_snowbank_enter.h"
#include "sound/voice_snowbank_exit.h"
#include "sound/voice_mover_clunk.h"
#include "sound/voice_roller_drop.h"
#include "sound/voice_roller_pop.h"
#include "sound/voice_trundler_step.h"
#include "sound/voice_trundler_topple.h"
#include "sound/voice_trundler_clang.h"
#include "sound/voice_jumper_rattle.h"
#include "sound/voice_jumper_burst.h"
#include "sound/voice_jumper_hit.h"
#include "sound/voice_jumper_close.h"
#include "sound/voice_chugger_whistle.h"
#include "sound/voice_chugger_charge.h"
#include "sound/voice_chugger_arrive.h"
#include "sound/voice_chugger_hit.h"
#include "sound/voice_chugger_clank.h"
#include "sound/voice_chugger_down.h"
#include "sound/voice_yoyo_pickup.h"
#include "sound/voice_yoyo_throw.h"
#include "sound/voice_harpoon_pickup.h"
#include "sound/voice_harpoon_throw.h"
#include "sound/voice_harpoon_stick.h"
#include "sound/voice_harpoon_pierce.h"
#include "sound/voice_harpoon_hit.h"
#include "sound/voice_harpoon_step_gone.h"
#include "sound/voice_trooper_lean.h"
#include "sound/voice_trooper_slide.h"
#include "sound/voice_trooper_dizzy.h"
#include "sound/voice_trooper_hit.h"
#include "sound/voice_trooper_waddle.h"
#include "sound/voice_piranha_ripple.h"
#include "sound/voice_piranha_leap.h"
#include "sound/voice_piranha_splash.h"
#include "sound/voice_piranha_hit.h"
#include "sound/voice_walrus_step.h"
#include "sound/voice_walrus_bellow.h"
#include "sound/voice_walrus_slam.h"
#include "sound/voice_walrus_hit.h"
#include "sound/voice_blow.h"
#include "sound/voice_courtier_glide.h"
#include "sound/voice_courtier_bow.h"
#include "sound/voice_courtier_raise.h"
#include "sound/voice_courtier_spin.h"
#include "sound/voice_courtier_hit.h"
#include "sound/voice_prism_tinkle.h"
#include "sound/voice_prism_chime.h"
#include "sound/voice_prism_fire.h"
#include "sound/voice_prism_hit.h"
#include "sound/voice_sentinel_step.h"
#include "sound/voice_sentinel_plant.h"
#include "sound/voice_sentinel_stamp.h"
#include "sound/voice_sentinel_hurt.h"
#include "sound/voice_sentinel_break.h"
#include "sound/voice_mirror_pickup.h"
#include "sound/voice_mirror_charged.h"
#include "sound/voice_mirror_flash.h"
#include "sound/voice_mirror_wide.h"
#include "sound/voice_mirror_bounce.h"
#include "sound/voice_mirror_hit.h"
#include "sound/voice_socket_lit.h"
#include "sound/voice_halls_bridge.h"
#include "sound/voice_halls_panel_warn.h"
#include "sound/voice_halls_panel_slam.h"
#include "sound/voice_halls_panel_open.h"
#include "sound/voice_halls_lever.h"
#include "sound/voice_halls_sweep.h"
#include "sound/voice_halls_beam_on.h"
#include "sound/voice_halls_icicle.h"
#include "sound/voice_halls_spikes.h"
#include "sound/voice_halls_crumble.h"
#include "sound/voice_halls_shatter.h"
#include "sound/voice_halls_coin.h"
#include "sound/voice_halls_warp.h"
#include "sound/voice_fairy_crack.h"
#include "sound/voice_fairy_freed.h"
#include "sound/voice_fairy_cheer.h"
#include "sound/voice_fairies_freed.h"
#include "sound/voice_halls_mirrors_break.h"
#include "sound/voice_walrus_crack.h"
#include "sound/voice_geyser_bubble.h"
#include "sound/voice_geyser_erupt.h"
#include "sound/voice_floe_creak.h"
#include "sound/voice_seal_crack.h"
#include "sound/voice_seal_freed.h"
#include "sound/voice_seal_cheer.h"
#include "sound/voice_seals_freed.h"
#include "sound/voice_yoyo_spin.h"
#include "sound/voice_yoyo_catch.h"
#include "sound/voice_yoyo_hit.h"
#include "sound/voice_cage_crack.h"
#include "sound/voice_elf_freed.h"
#include "sound/voice_elf_cheer.h"
#include "sound/voice_elves_freed.h"
#include "sound/voice_workshop_wind_down.h"
#include "sound/voice_arena_door_rise.h"
#include "sound/voice_spike_clink.h"
#include "sound/voice_spring_boing.h"
#include "sound/voice_villagers_freed.h"
#include "sound/voice_villager_cheer.h"
#include "sound/voice_villager_freed.h"
#include "sound/voice_villager_crack.h"
#include "sound/voice_tank_explode.h"
#include "sound/voice_tank_vent.h"
#include "sound/voice_tank_hit.h"
#include "sound/voice_tank_clang.h"
#include "sound/voice_tank_crash.h"
#include "sound/voice_tank_charge.h"
#include "sound/voice_tank_burst.h"
#include "sound/voice_tank_lob.h"
#include "sound/voice_cannon_pop.h"
#include "sound/voice_cannon_bounce.h"
#include "sound/voice_cannon_charged.h"
#include "sound/voice_cannon_swirl.h"
#include "sound/voice_cannon_disc.h"
#include "sound/voice_cannon_pickup.h"
#include "sound/voice_crusher_break.h"
#include "sound/voice_crusher_hit.h"
#include "sound/voice_crusher_land.h"
#include "sound/voice_crusher_hop.h"
#include "sound/voice_sniper_crumble.h"
#include "sound/voice_blob_stick.h"
#include "sound/voice_blob_splat.h"
#include "sound/voice_sniper_fire.h"
#include "sound/voice_grunt_pop.h"
#include "sound/voice_grunt_squish.h"
#include "sound/voice_grunt_wobble.h"
#include "sound/voice_syrup_bubble.h"
#include "sound/voice_syrup_plop.h"
#include "sound/voice_boomerang_catch.h"
#include "sound/voice_boomerang_throw.h"
#include "sound/voice_boomerang_whirr.h"
#include "sound/voice_cane_break.h"
#include "sound/voice_cane_throw.h"
#include "sound/voice_coin.h"
#include "sound/voice_countdown.h"
#include "sound/voice_room_shift.h"
#include "sound/voice_hurt.h"
#include "sound/voice_bird_bump.h"
#include "sound/voice_bird_caw.h"
#include "sound/voice_bird_flap.h"
#include "sound/voice_bird_lunge.h"
#include "sound/voice_double_jump.h"
#include "sound/voice_plane_crash.h"
#include "sound/voice_witch_laugh.h"
#include "sound/voice_witch_whoosh.h"
#include "sound/voice_jump.h"
#include "sound/voice_penguin_banish.h"
#include "sound/voice_penguin_hit.h"
#include "sound/voice_bat_wake.h"
#include "sound/voice_bat_screech.h"
#include "sound/voice_bat_flap.h"
#include "sound/voice_bat_hit.h"
#include "sound/voice_worm_hit.h"
#include "sound/voice_worm_burst.h"
#include "sound/voice_lava_spit.h"
#include "sound/voice_gull_screech.h"
#include "sound/voice_gull_flap.h"
#include "sound/voice_gull_peck.h"
#include "sound/voice_gull_hit.h"
#include "sound/voice_sealion_snore.h"
#include "sound/voice_sealion_roar.h"
#include "sound/voice_sealion_step.h"
#include "sound/voice_sealion_hit.h"
#include "sound/voice_sealion_warn.h"
#include "sound/voice_ice_breakthrough.h"
#include "sound/voice_water_splash.h"
#include "sound/voice_ice_crack.h"
#include "sound/voice_ice_break.h"
#include "sound/voice_ice_freeze.h"
#include "sound/voice_ice_thaw.h"
#include "sound/voice_icy_sword_pickup.h"
#include "sound/voice_icy_sword_swing.h"
#include "sound/voice_plane_engine.h"
#include "sound/voice_plane_wind.h"
#include "sound/voice_plane_start.h"
#include "sound/voice_plane_climb.h"
#include "sound/voice_plane_dive.h"
#include "sound/voice_plane_backfire.h"
#include "sound/voice_fireball_hit.h"
#include "sound/voice_fireball_throw.h"
#include "sound/voice_lava_bubble.h"
#include "sound/voice_lava_plunge.h"
#include "sound/voice_pickup.h"
#include "sound/voice_lantern_pickup.h"
#include "sound/voice_present_break.h"
#include "sound/voice_punch.h"
#include "sound/voice_snow_scoop.h"
#include "sound/voice_snowball_hit.h"
#include "sound/voice_snowball_throw.h"
#include "sound/voice_snowman_awake.h"
#include "sound/voice_stage_clear.h"
#include "sound/voice_list_creak.h"
#include "sound/voice_list_shift.h"
#include "sound/voice_barrel_rumble.h"
#include "sound/voice_barrel_bounce.h"
#include "sound/voice_barrel_burst.h"
#include "sound/voice_scuttler_skitter.h"
#include "sound/voice_scuttler_tuck.h"
#include "sound/voice_scuttler_hit.h"
#include "sound/voice_snowling_clank.h"
#include "sound/voice_snowling_windup.h"
#include "sound/voice_snowling_jab.h"
#include "sound/voice_snowling_hit.h"
#include "sound/voice_kite_flap.h"
#include "sound/voice_kite_rock.h"
#include "sound/voice_kite_drop.h"
#include "sound/voice_kite_bomb_burst.h"
#include "sound/voice_kite_hit.h"
#include "sound/voice_knight_step.h"
#include "sound/voice_knight_scrape.h"
#include "sound/voice_knight_charge.h"
#include "sound/voice_knight_crack.h"
#include "sound/voice_knight_hit.h"
#include "sound/voice_shield_pickup.h"
#include "sound/voice_shield_raise.h"
#include "sound/voice_shield_glance.h"
#include "sound/voice_shield_dash.h"
#include "sound/voice_shield_smash.h"
#include "sound/voice_fort_lever.h"
#include "sound/voice_bridge_lower.h"
#include "sound/voice_gate_chain.h"
#include "sound/voice_gate_slam.h"
#include "sound/voice_catapult_creak.h"
#include "sound/voice_catapult_launch.h"
#include "sound/voice_catapult_land.h"
#include "sound/voice_pup_bark.h"
#include "sound/voice_pup_free.h"
#include "sound/voice_slider_scrape.h"
#include "sound/voice_banner_shatter.h"
#include "sound/voice_parrot_squawk.h"
#include "sound/voice_parrot_dive.h"
#include "sound/voice_parrot_flap.h"
#include "sound/voice_parrot_hit.h"
#include "sound/voice_cannoneer_fuse.h"
#include "sound/voice_cannoneer_fire.h"
#include "sound/voice_cannoneer_hurt.h"
#include "sound/voice_cannoneer_hit.h"
#include "sound/voice_cannonball_burst.h"
#include "sound/voice_scuttler_tremble.h"
#include "sound/voice_scuttler_burst.h"
#include "sound/voice_bow_pickup.h"
#include "sound/voice_bow_loose.h"
#include "sound/voice_bow_hit.h"
#include "sound/voice_bow_thunk.h"
#include "sound/voice_ship_bell.h"
#include "sound/voice_deckhand_crack.h"
#include "sound/voice_deckhand_freed.h"
#include "sound/voice_deckhand_cheer.h"
#include "sound/voice_deckhands_freed.h"
#include "sound/voice_cog_tick.h"
#include "sound/voice_cog_rear.h"
#include "sound/voice_cog_nip.h"
#include "sound/voice_cog_hit.h"
#include "sound/voice_sentry_chime.h"
#include "sound/voice_sentry_launch.h"
#include "sound/voice_sentry_clack.h"
#include "sound/voice_sentry_shut.h"
#include "sound/voice_sentry_hit.h"
#include "sound/voice_gargoyle_rear.h"
#include "sound/voice_gargoyle_slam.h"
#include "sound/voice_gargoyle_ring.h"
#include "sound/voice_gargoyle_hurt.h"
#include "sound/voice_gargoyle_hit.h"
#include "sound/voice_pendulum_tock.h"
#include "sound/voice_pawl_click.h"
#include "sound/voice_pawl_snap.h"
#include "sound/voice_weight_drop.h"
#include "sound/voice_weight_thud.h"
#include "sound/voice_teeth_clank.h"
#include "sound/voice_clock_lever.h"
#include "sound/voice_clock_wind.h"
#include "sound/voice_tube_in.h"
#include "sound/voice_tube_out.h"
#include "sound/voice_brass_panel.h"
#include "sound/voice_mouse_crack.h"
#include "sound/voice_mouse_freed.h"
#include "sound/voice_mouse_cheer.h"
#include "sound/voice_mice_freed.h"
#include "sound/voice_watch_pickup.h"
#include "sound/voice_watch_charged.h"
#include "sound/voice_watch_pulse.h"
#include "sound/voice_watch_wide.h"
#include "sound/voice_watch_end.h"
#include "sound/voice_midnight_toll.h"
#include "sound/voice_gear_free.h"
#include "sound/voice_macaque_step.h"
#include "sound/voice_vent_hiss.h"
#include "sound/voice_macaque_hop.h"
#include "sound/voice_macaque_land.h"
#include "sound/voice_macaque_adjust.h"
#include "sound/voice_macaque_hit.h"
#include "sound/voice_wisp_whistle.h"
#include "sound/voice_wisp_burst.h"
#include "sound/voice_wisp_hit.h"
#include "sound/voice_toad_gurgle.h"
#include "sound/voice_toad_spit.h"
#include "sound/voice_toad_splash.h"
#include "sound/voice_toad_hop.h"
#include "sound/voice_toad_land.h"
#include "sound/voice_toad_hurt.h"
#include "sound/voice_toad_hit.h"
#include "sound/voice_spring_bubble.h"
#include "sound/voice_spring_erupt.h"
#include "sound/voice_vent_puff.h"
#include "sound/voice_drip_shake.h"
#include "sound/voice_drip_shatter.h"
#include "sound/voice_rock_spike.h"
#include "sound/voice_scald_splash.h"
#include "sound/voice_plank_creak.h"
#include "sound/voice_plank_break.h"
#include "sound/voice_fan_pickup.h"
#include "sound/voice_fan_gust.h"
#include "sound/voice_fan_gale.h"
#include "sound/voice_fan_glide.h"
#include "sound/voice_curtain_part.h"
#include "sound/voice_bamboo_gate.h"
#include "sound/voice_spring_lever.h"
#include "sound/voice_bun_coin.h"
#include "sound/voice_spring_charm.h"
#include "sound/voice_monkey_crack.h"
#include "sound/voice_monkey_freed.h"
#include "sound/voice_monkey_cheer.h"
#include "sound/voice_monkeys_freed.h"
#include "sound/voice_zombie_rise.h"
#include "sound/voice_zombie_groan.h"
#include "sound/voice_zombie_haul.h"
#include "sound/voice_zombie_hit.h"
#include "sound/voice_zombie_sink.h"
#include "sound/voice_ghost_moan.h"
#include "sound/voice_ghost_lunge.h"
#include "sound/voice_ghost_hit.h"
#include "sound/voice_hag_enter.h"
#include "sound/voice_hag_cackle.h"
#include "sound/voice_hag_cast.h"
#include "sound/voice_hag_hex.h"
#include "sound/voice_hag_burst.h"
#include "sound/voice_hag_swoop.h"
#include "sound/voice_hag_shake.h"
#include "sound/voice_skull_fall.h"
#include "sound/voice_skull_break.h"
#include "sound/voice_hag_summon.h"
#include "sound/voice_hag_dizzy.h"
#include "sound/voice_hag_hurt.h"
#include "sound/voice_hag_shield.h"
#include "sound/voice_hag_shriek.h"
#include "sound/voice_hag_wail.h"
#include "sound/voice_hag_thud.h"
#include "sound/voice_hag_flee.h"
#include "sound/voice_santa_cage_hit.h"
#include "sound/voice_santa_cage_break.h"
#include "sound/voice_santa_ho.h"
#include "sound/voice_santa_dash.h"
#include "sound/voice_passage_grind.h"
#include "sound/voice_passage_enter.h"
#include "sound/voice_hex_mark.h"
#include "sound/voice_gift_throw.h"
#include "sound/voice_gift_land.h"
#include "sound/voice_sleigh_arrive.h"
#include "sound/voice_sleigh_take_off.h"
#include "sound/voice_end_chime.h"
#include "sound/voice_dedication_bell.h"
#include "sound/voice_floor_crack.h"
#include "sound/voice_floor_break.h"

/* Samples at the start and end of a sound that are faded in and out, so it
 * never pops: far too short to soften an attack the ear can notice. */
#define HEAD_FADE_SAMPLES 24

#define TAIL_FADE_SAMPLES 96

typedef struct SoundSpec {
    float seconds;
    float peak;         /* loudest sample after levelling, 0 .. 1 */
    uint32_t seed;      /* for its noise */
    VoiceFn voice;
    bool loops;         /* made to repeat: see synth_is_loop */
} SoundSpec;

/* Indexed by SoundId. */
static const SoundSpec specs[SOUND_COUNT] = {
    [SOUND_JUMP]          = { 0.28f, 0.50f, 11u, voice_jump },
    [SOUND_DOUBLE_JUMP]   = { 0.30f, 0.50f, 66u, voice_double_jump },
    [SOUND_PUNCH]         = { 0.17f, 0.80f, 12u, voice_punch },
    [SOUND_SNOWMAN_AWAKE] = { 1.15f, 0.85f, 13u, voice_snowman_awake },
    [SOUND_PRESENT_BREAK] = { 0.50f, 0.65f, 14u, voice_present_break },
    [SOUND_CANE_BREAK]    = { 0.70f, 0.60f, 15u, voice_cane_break },
    [SOUND_PICKUP]        = { 0.34f, 0.55f, 16u, voice_pickup },
    [SOUND_HURT]          = { 0.42f, 0.80f, 17u, voice_hurt },
    [SOUND_CANE_THROW]    = { 0.32f, 0.60f, 18u, voice_cane_throw },
    [SOUND_PENGUIN_HIT]     = { 0.32f, 0.75f, 19u, voice_penguin_hit },
    [SOUND_PENGUIN_BANISH]  = { 0.95f, 0.80f, 20u, voice_penguin_banish },
    [SOUND_SNOW_SCOOP]    = { 0.22f, 0.35f, 21u, voice_snow_scoop },
    [SOUND_SNOWBALL_THROW] = { 0.24f, 0.45f, 22u, voice_snowball_throw },
    [SOUND_SNOWBALL_HIT]  = { 0.14f, 0.38f, 23u, voice_snowball_hit },
    [SOUND_BOOMERANG_THROW] = { 0.95f, 0.72f, 24u, voice_boomerang_throw, false },
    [SOUND_BOOMERANG_CATCH] = { 0.34f, 0.62f, 25u, voice_boomerang_catch, false },
    [SOUND_BOOMERANG_WHIRR] = { 0.80f, 0.50f, 26u, voice_boomerang_whirr, true },
    [SOUND_COUNTDOWN]     = { 0.13f, 0.40f, 27u, voice_countdown, false },
    [SOUND_COIN]          = { 0.42f, 0.52f, 28u, voice_coin, false },
    [SOUND_STAGE_CLEAR]   = { 1.90f, 0.62f, 29u, voice_stage_clear, false },
    [SOUND_ROOM_SHIFT]    = { 0.34f, 0.40f, 30u, voice_room_shift, false },
    [SOUND_FIREBALL_THROW] = { 0.34f, 0.55f, 31u, voice_fireball_throw, false },
    [SOUND_FIREBALL_HIT]  = { 0.26f, 0.55f, 32u, voice_fireball_hit, false },
    [SOUND_LAVA_PLUNGE]   = { 0.95f, 0.70f, 33u, voice_lava_plunge, false },
    [SOUND_LAVA_BUBBLE]   = { 0.14f, 0.28f, 34u, voice_lava_bubble, false },
    [SOUND_LANTERN_PICKUP]   = { 0.50f, 0.60f, 35u, voice_lantern_pickup, false },
    [SOUND_BAT_WAKE]      = { 0.60f, 0.55f, 36u, voice_bat_wake, false },
    [SOUND_BAT_SCREECH]   = { 0.32f, 0.55f, 37u, voice_bat_screech, false },
    [SOUND_BAT_FLAP]      = { 0.10f, 0.30f, 38u, voice_bat_flap, false },
    [SOUND_BAT_HIT]       = { 0.24f, 0.60f, 39u, voice_bat_hit, false },
    [SOUND_WORM_HIT]      = { 0.30f, 0.70f, 40u, voice_worm_hit, false },
    [SOUND_WORM_BURST]    = { 0.50f, 0.65f, 41u, voice_worm_burst, false },
    [SOUND_LAVA_SPIT]     = { 0.30f, 0.50f, 42u, voice_lava_spit, false },
    [SOUND_GULL_SCREECH] = { 0.55f, 0.55f, 43u, voice_gull_screech, false },
    [SOUND_GULL_FLAP] = { 0.12f, 0.30f, 44u, voice_gull_flap, false },
    [SOUND_GULL_PECK] = { 0.22f, 0.60f, 45u, voice_gull_peck, false },
    [SOUND_GULL_HIT] = { 0.34f, 0.60f, 46u, voice_gull_hit, false },
    [SOUND_SEALION_SNORE] = { 0.90f, 0.45f, 47u, voice_sealion_snore, false },
    [SOUND_SEALION_ROAR] = { 1.00f, 0.85f, 48u, voice_sealion_roar, false },
    [SOUND_SEALION_STEP] = { 0.20f, 0.55f, 49u, voice_sealion_step, false },
    [SOUND_SEALION_HIT] = { 0.36f, 0.70f, 50u, voice_sealion_hit, false },
    [SOUND_SEALION_WARN] = { 0.85f, 0.50f, 51u, voice_sealion_warn, false },
    [SOUND_ICE_BREAKTHROUGH] = { 1.10f, 0.95f, 52u, voice_ice_breakthrough, false },
    [SOUND_WATER_SPLASH] = { 0.80f, 0.75f, 53u, voice_water_splash, false },
    [SOUND_ICE_CRACK] = { 0.30f, 0.55f, 54u, voice_ice_crack, false },
    [SOUND_ICE_BREAK] = { 0.70f, 0.80f, 55u, voice_ice_break, false },
    [SOUND_ICE_FREEZE] = { 0.50f, 0.60f, 56u, voice_ice_freeze, false },
    [SOUND_ICE_THAW] = { 0.45f, 0.45f, 57u, voice_ice_thaw, false },
    [SOUND_ICY_SWORD_PICKUP] = { 0.70f, 0.62f, 58u, voice_icy_sword_pickup, false },
    [SOUND_ICY_SWORD_SWING] = { 0.24f, 0.60f, 59u, voice_icy_sword_swing, false },
    [SOUND_PLANE_ENGINE] = { 0.80f, 0.55f, 60u, voice_plane_engine, true },
    [SOUND_PLANE_WIND] = { 0.80f, 0.45f, 61u, voice_plane_wind, true },
    [SOUND_PLANE_START] = { 1.00f, 0.70f, 62u, voice_plane_start, false },
    [SOUND_PLANE_CLIMB] = { 0.50f, 0.50f, 63u, voice_plane_climb, false },
    [SOUND_PLANE_DIVE] = { 0.55f, 0.50f, 64u, voice_plane_dive, false },
    [SOUND_PLANE_BACKFIRE] = { 0.30f, 0.65f, 65u, voice_plane_backfire, false },
    [SOUND_BIRD_FLAP] = { 0.12f, 0.30f, 67u, voice_bird_flap, false },
    [SOUND_BIRD_CAW] = { 0.55f, 0.58f, 68u, voice_bird_caw, false },
    [SOUND_BIRD_LUNGE] = { 0.34f, 0.52f, 69u, voice_bird_lunge, false },
    [SOUND_BIRD_BUMP] = { 0.32f, 0.62f, 70u, voice_bird_bump, false },
    [SOUND_PLANE_CRASH] = { 1.00f, 0.80f, 71u, voice_plane_crash, false },
    [SOUND_WITCH_WHOOSH] = { 0.90f, 0.55f, 72u, voice_witch_whoosh, false },
    [SOUND_WITCH_LAUGH] = { WITCH_LAUGH_SECONDS, 0.72f, 73u, voice_witch_laugh, false },
    [SOUND_SYRUP_PLOP] = { 0.85f, 0.72f, 74u, voice_syrup_plop, false },
    [SOUND_SYRUP_BUBBLE] = { 0.20f, 0.30f, 75u, voice_syrup_bubble, false },
    [SOUND_GRUNT_WOBBLE] = { 0.11f, 0.27f, 76u, voice_grunt_wobble, false },
    [SOUND_GRUNT_SQUISH] = { 0.42f, 0.62f, 77u, voice_grunt_squish, false },
    [SOUND_GRUNT_POP] = { 0.30f, 0.5f, 78u, voice_grunt_pop, false },
    [SOUND_SNIPER_FIRE] = { 0.30f, 0.55f, 79u, voice_sniper_fire, false },
    [SOUND_BLOB_SPLAT] = { 0.28f, 0.5f, 80u, voice_blob_splat, false },
    [SOUND_BLOB_STICK] = { 0.40f, 0.6f, 81u, voice_blob_stick, false },
    [SOUND_SNIPER_CRUMBLE] = { 0.50f, 0.6f, 82u, voice_sniper_crumble, false },
    [SOUND_CRUSHER_HOP] = { 0.28f, 0.5f, 83u, voice_crusher_hop, false },
    [SOUND_CRUSHER_LAND] = { 0.65f, 0.8f, 84u, voice_crusher_land, false },
    [SOUND_CRUSHER_HIT] = { 0.30f, 0.55f, 85u, voice_crusher_hit, false },
    [SOUND_CRUSHER_BREAK] = { 0.70f, 0.75f, 86u, voice_crusher_break, false },
    [SOUND_CANNON_PICKUP] = { 0.55f, 0.6f, 87u, voice_cannon_pickup, false },
    [SOUND_CANNON_DISC] = { 0.30f, 0.5f, 88u, voice_cannon_disc, false },
    [SOUND_CANNON_SWIRL] = { 0.65f, 0.75f, 89u, voice_cannon_swirl, false },
    [SOUND_CANNON_CHARGED] = { 0.30f, 0.5f, 90u, voice_cannon_charged, false },
    [SOUND_CANNON_BOUNCE] = { 0.30f, 0.5f, 91u, voice_cannon_bounce, false },
    [SOUND_CANNON_POP] = { 0.40f, 0.55f, 92u, voice_cannon_pop, false },
    [SOUND_TANK_LOB] = { 0.75f, 0.8f, 93u, voice_tank_lob, false },
    [SOUND_TANK_BURST] = { 0.55f, 0.7f, 94u, voice_tank_burst, false },
    [SOUND_TANK_CHARGE] = { 0.65f, 0.8f, 95u, voice_tank_charge, false },
    [SOUND_TANK_CRASH] = { 0.85f, 0.9f, 96u, voice_tank_crash, false },
    [SOUND_TANK_CLANG] = { 0.35f, 0.6f, 97u, voice_tank_clang, false },
    [SOUND_TANK_HIT] = { 0.6f, 0.75f, 98u, voice_tank_hit, false },
    [SOUND_TANK_VENT] = { 0.45f, 0.7f, 99u, voice_tank_vent, false },
    [SOUND_TANK_EXPLODE] = { 1.2f, 0.9f, 100u, voice_tank_explode, false },
    [SOUND_VILLAGER_CRACK] = { 0.40f, 0.6f, 101u, voice_villager_crack, false },
    [SOUND_VILLAGER_FREED] = { 0.55f, 0.65f, 102u, voice_villager_freed, false },
    [SOUND_VILLAGER_CHEER] = { 0.18f, 0.4f, 103u, voice_villager_cheer, false },
    [SOUND_VILLAGERS_FREED] = { 1.0f, 0.8f, 104u, voice_villagers_freed, false },
    [SOUND_SPRING_BOING] = { 0.45f, 0.6f, 105u, voice_spring_boing, false },
    [SOUND_SPIKE_CLINK] = { 0.28f, 0.5f, 106u, voice_spike_clink, false },
    [SOUND_ARENA_DOOR_RISE] = { 0.7f, 0.55f, 107u, voice_arena_door_rise, false },
    [SOUND_ARENA_DOOR_SHUT] = { 0.5f, 0.6f, 108u, voice_arena_door_shut, false },
    [SOUND_BELT_HALT] = { 0.7f, 0.55f, 109u, voice_belt_halt, false },
    [SOUND_BELT_FLIP] = { 0.32f, 0.55f, 110u, voice_belt_flip, false },
    [SOUND_STEAM_HISS] = { 0.8f, 0.5f, 111u, voice_steam_hiss, false },
    [SOUND_STEAM_BURST] = { 0.6f, 0.7f, 112u, voice_steam_burst, false },
    [SOUND_CUCKOO] = { 0.5f, 0.55f, 113u, voice_cuckoo, false },
    [SOUND_PRESS_WARN] = { 0.5f, 0.5f, 114u, voice_press_warn, false },
    [SOUND_PRESS_SLAM] = { 0.6f, 0.85f, 115u, voice_press_slam, false },
    [SOUND_PRESS_RISE] = { 0.55f, 0.45f, 116u, voice_press_rise, false },
    [SOUND_VALVE_TURN] = { 0.7f, 0.5f, 117u, voice_valve_turn, false },
    [SOUND_MOVER_CLUNK] = { 0.18f, 0.5f, 118u, voice_mover_clunk, false },
    [SOUND_ROLLER_DROP] = { 0.4f, 0.5f, 119u, voice_roller_drop, false },
    [SOUND_ROLLER_POP] = { 0.2f, 0.5f, 120u, voice_roller_pop, false },
    [SOUND_TRUNDLER_STEP] = { 0.09f, 0.3f, 121u, voice_trundler_step, false },
    [SOUND_TRUNDLER_TOPPLE] = { 0.5f, 0.6f, 122u, voice_trundler_topple, false },
    [SOUND_TRUNDLER_CLANG] = { 0.3f, 0.55f, 123u, voice_trundler_clang, false },
    [SOUND_JUMPER_RATTLE] = { 0.5f, 0.45f, 124u, voice_jumper_rattle, false },
    [SOUND_JUMPER_BURST] = { 0.5f, 0.6f, 125u, voice_jumper_burst, false },
    [SOUND_JUMPER_HIT] = { 0.35f, 0.6f, 126u, voice_jumper_hit, false },
    [SOUND_JUMPER_CLOSE] = { 0.25f, 0.45f, 127u, voice_jumper_close, false },
    [SOUND_CHUGGER_WHISTLE] = { 0.7f, 0.55f, 128u, voice_chugger_whistle, false },
    [SOUND_CHUGGER_CHARGE] = { 0.6f, 0.6f, 129u, voice_chugger_charge, false },
    [SOUND_CHUGGER_ARRIVE] = { 0.5f, 0.55f, 130u, voice_chugger_arrive, false },
    [SOUND_CHUGGER_HIT] = { 0.4f, 0.65f, 131u, voice_chugger_hit, false },
    [SOUND_CHUGGER_CLANK] = { 0.25f, 0.55f, 132u, voice_chugger_clank, false },
    [SOUND_CHUGGER_DOWN] = { 0.8f, 0.7f, 133u, voice_chugger_down, false },
    [SOUND_YOYO_PICKUP] = { 0.6f, 0.6f, 134u, voice_yoyo_pickup, false },
    [SOUND_YOYO_THROW] = { 0.28f, 0.5f, 135u, voice_yoyo_throw, false },
    [SOUND_YOYO_SPIN] = { 0.35f, 0.5f, 136u, voice_yoyo_spin, false },
    [SOUND_YOYO_CATCH] = { 0.15f, 0.45f, 137u, voice_yoyo_catch, false },
    [SOUND_YOYO_HIT] = { 0.2f, 0.55f, 138u, voice_yoyo_hit, false },
    [SOUND_CAGE_CRACK] = { 0.4f, 0.6f, 139u, voice_cage_crack, false },
    [SOUND_ELF_FREED] = { 0.5f, 0.55f, 140u, voice_elf_freed, false },
    [SOUND_ELF_CHEER] = { 0.18f, 0.4f, 141u, voice_elf_cheer, false },
    [SOUND_ELVES_FREED] = { 1.0f, 0.7f, 142u, voice_elves_freed, false },
    [SOUND_WORKSHOP_WIND_DOWN] = { 1.2f, 0.6f, 143u, voice_workshop_wind_down, false },
    [SOUND_WARP_ENTER] = { 0.55f, 0.6f, 144u, voice_warp_enter, false },
    [SOUND_WARP_EXIT] = { 0.6f, 0.6f, 145u, voice_warp_exit, false },
    [SOUND_COG_CLACK] = { 0.18f, 0.5f, 146u, voice_cog_clack, false },
    [SOUND_TINSEL_JINGLE] = { 0.5f, 0.4f, 147u, voice_tinsel_jingle, false },
    [SOUND_GEAR_TICK] = { 0.07f, 0.3f, 148u, voice_gear_tick, false },
    [SOUND_ATTIC_OPEN] = { 1.0f, 0.6f, 149u, voice_attic_open, false },
    [SOUND_CLAIRE_HOP] = { 0.36f, 0.5f, 150u, voice_claire_hop, false },
    [SOUND_DIALOG_BLIP] = { 0.035f, 0.27f, 151u, voice_dialog_blip, false },
    [SOUND_DIALOG_NEXT] = { 0.11f, 0.3f, 152u, voice_dialog_next, false },
    [SOUND_PASS_WIND] = { 1.6f, 0.5f, 201u, voice_pass_wind, true },
    [SOUND_WIND_GUST] = { 2.4f, 0.6f, 202u, voice_wind_gust, false },
    [SOUND_SNOWBALL_RUMBLE] = { 1.8f, 0.7f, 203u, voice_snowball_rumble, false },
    [SOUND_SNOWBALL_ROLL] = { 0.9f, 0.6f, 204u, voice_snowball_roll, false },
    [SOUND_SNOWBALL_BURST] = { 0.7f, 0.7f, 205u, voice_snowball_burst, false },
    [SOUND_SNOWBALL_SLED] = { 0.4f, 0.6f, 206u, voice_snowball_sled, false },
    [SOUND_SNOWBALL_LAND] = { 0.35f, 0.6f, 207u, voice_snowball_land, false },
    [SOUND_ICICLE_SHAKE] = { 0.4f, 0.4f, 208u, voice_icicle_shake, false },
    [SOUND_ICICLE_DROP] = { 0.35f, 0.45f, 209u, voice_icicle_drop, false },
    [SOUND_ICICLE_SHATTER] = { 0.55f, 0.6f, 210u, voice_icicle_shatter, false },
    [SOUND_LEDGE_CRUMBLE] = { 0.5f, 0.6f, 211u, voice_ledge_crumble, false },
    [SOUND_WANDERER_STEP] = { 0.09f, 0.3f, 212u, voice_wanderer_step, false },
    [SOUND_WANDERER_RISE] = { 0.85f, 0.55f, 213u, voice_wanderer_rise, false },
    [SOUND_WANDERER_GROAN] = { 0.75f, 0.5f, 214u, voice_wanderer_groan, false },
    [SOUND_WANDERER_HIT] = { 0.4f, 0.6f, 215u, voice_wanderer_hit, false },
    [SOUND_SWORDSMAN_STEP] = { 0.13f, 0.35f, 216u, voice_swordsman_step, false },
    [SOUND_SWORDSMAN_RAISE] = { 0.4f, 0.5f, 217u, voice_swordsman_raise, false },
    [SOUND_SWORDSMAN_LUNGE] = { 0.32f, 0.6f, 218u, voice_swordsman_lunge, false },
    [SOUND_SWORDSMAN_HIT] = { 0.45f, 0.65f, 219u, voice_swordsman_hit, false },
    [SOUND_ARCHER_DRAW] = { 0.55f, 0.5f, 220u, voice_archer_draw, false },
    [SOUND_ARCHER_FIRE] = { 0.28f, 0.55f, 221u, voice_archer_fire, false },
    [SOUND_ARCHER_HIT] = { 0.45f, 0.6f, 222u, voice_archer_hit, false },
    [SOUND_ARROW_STICK] = { 0.2f, 0.5f, 223u, voice_arrow_stick, false },
    [SOUND_BELL_PICKUP] = { 1.1f, 0.6f, 224u, voice_bell_pickup, false },
    [SOUND_BELL_RING] = { 0.9f, 0.6f, 225u, voice_bell_ring, false },
    [SOUND_BELL_READY] = { 0.45f, 0.45f, 226u, voice_bell_ready, false },
    [SOUND_BELL_CHARGED] = { 1.7f, 0.7f, 227u, voice_bell_charged, false },
    [SOUND_BELL_HIT] = { 0.3f, 0.5f, 228u, voice_bell_hit, false },
    [SOUND_TRAVELER_CRACK] = { 0.55f, 0.55f, 229u, voice_traveler_crack, false },
    [SOUND_TRAVELER_FREED] = { 0.75f, 0.6f, 230u, voice_traveler_freed, false },
    [SOUND_TRAVELER_CHEER] = { 0.4f, 0.45f, 231u, voice_traveler_cheer, false },
    [SOUND_TRAVELERS_FREED] = { 1.2f, 0.65f, 232u, voice_travelers_freed, false },
    [SOUND_SNOWBANK_ENTER] = { 0.5f, 0.5f, 233u, voice_snowbank_enter, false },
    [SOUND_SNOWBANK_EXIT] = { 0.55f, 0.5f, 234u, voice_snowbank_exit, false },
    [SOUND_BELL_DEFLECT] = { 0.4f, 0.5f, 235u, voice_bell_deflect, false },
    [SOUND_SLIDE_RUNNER] = { 0.8f, 0.5f, 236u, voice_slide_runner, true },
    [SOUND_SLIDE_RUMBLE_LOOP] = { 0.8f, 0.7f, 237u, voice_slide_rumble_loop, true },
    [SOUND_SLIDE_HOP] = { 0.22f, 0.5f, 238u, voice_slide_hop, false },
    [SOUND_SLIDE_LAUNCH] = { 0.55f, 0.6f, 239u, voice_slide_launch, false },
    [SOUND_SLIDE_LAND_SOFT] = { 0.2f, 0.45f, 240u, voice_slide_land_soft, false },
    [SOUND_SLIDE_LAND_CLEAN] = { 0.3f, 0.55f, 241u, voice_slide_land_clean, false },
    [SOUND_SLIDE_LAND_ROUGH] = { 0.45f, 0.6f, 242u, voice_slide_land_rough, false },
    [SOUND_SLIDE_LAND_HARD] = { 0.7f, 0.7f, 243u, voice_slide_land_hard, false },
    [SOUND_SLIDE_HIT_STONE] = { 0.18f, 0.55f, 244u, voice_slide_hit_stone, false },
    [SOUND_SLIDE_HIT_ROCK] = { 0.5f, 0.7f, 245u, voice_slide_hit_rock, false },
    [SOUND_SLIDE_ICE_SHATTER] = { 0.6f, 0.6f, 246u, voice_slide_ice_shatter, false },
    [SOUND_SLIDE_SNOWMAN_BURST] = { 0.5f, 0.6f, 247u, voice_slide_snowman_burst, false },
    [SOUND_SLIDE_SNOWMAN_POPPED] = { 0.35f, 0.55f, 248u, voice_slide_snowman_popped, false },
    [SOUND_SLIDE_THROW] = { 0.16f, 0.45f, 249u, voice_slide_throw, false },
    [SOUND_SLIDE_SPLAT] = { 0.2f, 0.45f, 250u, voice_slide_splat, false },
    [SOUND_SLIDE_GIFT] = { 0.7f, 0.55f, 251u, voice_slide_gift, false },
    [SOUND_SLIDE_SURFACE_ICE] = { 0.4f, 0.45f, 252u, voice_slide_surface_ice, false },
    [SOUND_SLIDE_SURFACE_POWDER] = { 0.45f, 0.45f, 253u, voice_slide_surface_powder, false },
    [SOUND_SLIDE_BANNER] = { 0.6f, 0.5f, 254u, voice_slide_banner, false },
    [SOUND_SLIDE_RUMBLE] = { 1.6f, 0.7f, 255u, voice_slide_rumble, false },
    [SOUND_SLIDE_CRASH] = { 1.4f, 0.75f, 256u, voice_slide_crash, false },
    [SOUND_SLIDE_FINISH] = { 0.9f, 0.6f, 257u, voice_slide_finish, false },
    [SOUND_LIST_CREAK] = { 1.1f, 0.55f, 300u, voice_list_creak, false },
    [SOUND_LIST_SHIFT] = { 0.8f, 0.7f, 301u, voice_list_shift, false },
    [SOUND_BARREL_RUMBLE] = { 1.2f, 0.6f, 302u, voice_barrel_rumble, false },
    [SOUND_BARREL_BOUNCE] = { 0.2f, 0.5f, 303u, voice_barrel_bounce, false },
    [SOUND_BARREL_BURST] = { 0.55f, 0.75f, 304u, voice_barrel_burst, false },
    [SOUND_SCUTTLER_SKITTER] = { 0.18f, 0.4f, 305u, voice_scuttler_skitter, false },
    [SOUND_SCUTTLER_TUCK] = { 0.34f, 0.55f, 306u, voice_scuttler_tuck, false },
    [SOUND_SCUTTLER_HIT] = { 0.4f, 0.7f, 307u, voice_scuttler_hit, false },
    [SOUND_PARROT_SQUAWK] = { 0.55f, 0.6f, 308u, voice_parrot_squawk, false },
    [SOUND_PARROT_DIVE] = { 0.85f, 0.5f, 309u, voice_parrot_dive, false },
    [SOUND_PARROT_FLAP] = { 0.16f, 0.35f, 310u, voice_parrot_flap, false },
    [SOUND_PARROT_HIT] = { 0.4f, 0.6f, 311u, voice_parrot_hit, false },
    [SOUND_CANNONEER_FUSE] = { 0.75f, 0.5f, 312u, voice_cannoneer_fuse, false },
    [SOUND_CANNONEER_FIRE] = { 0.95f, 0.9f, 313u, voice_cannoneer_fire, false },
    [SOUND_CANNONEER_HURT] = { 0.5f, 0.65f, 314u, voice_cannoneer_hurt, false },
    [SOUND_CANNONEER_HIT] = { 0.75f, 0.75f, 315u, voice_cannoneer_hit, false },
    [SOUND_CANNONBALL_BURST] = { 0.5f, 0.7f, 316u, voice_cannonball_burst, false },
    [SOUND_BOW_PICKUP] = { 0.7f, 0.6f, 317u, voice_bow_pickup, false },
    [SOUND_BOW_LOOSE] = { 0.3f, 0.55f, 318u, voice_bow_loose, false },
    [SOUND_BOW_HIT] = { 0.45f, 0.7f, 320u, voice_bow_hit, false },
    [SOUND_BOW_THUNK] = { 0.3f, 0.55f, 323u, voice_bow_thunk, false },
    [SOUND_HARPOON_PICKUP] = { 0.75f, 0.6f, 401u, voice_harpoon_pickup, false },
    [SOUND_HARPOON_THROW] = { 0.32f, 0.55f, 402u, voice_harpoon_throw, false },
    [SOUND_HARPOON_STICK] = { 0.34f, 0.6f, 403u, voice_harpoon_stick, false },
    [SOUND_HARPOON_PIERCE] = { 0.55f, 0.65f, 404u, voice_harpoon_pierce, false },
    [SOUND_HARPOON_HIT] = { 0.3f, 0.6f, 406u, voice_harpoon_hit, false },
    [SOUND_HARPOON_STEP_GONE] = { 0.28f, 0.45f, 407u, voice_harpoon_step_gone, false },
    [SOUND_TROOPER_LEAN] = { 0.5f, 0.5f, 410u, voice_trooper_lean, false },
    [SOUND_TROOPER_SLIDE] = { 0.7f, 0.5f, 411u, voice_trooper_slide, false },
    [SOUND_TROOPER_DIZZY] = { 0.75f, 0.5f, 412u, voice_trooper_dizzy, false },
    [SOUND_TROOPER_HIT] = { 0.36f, 0.6f, 413u, voice_trooper_hit, false },
    [SOUND_TROOPER_WADDLE] = { 0.11f, 0.3f, 414u, voice_trooper_waddle, false },
    [SOUND_PIRANHA_RIPPLE] = { 0.55f, 0.4f, 420u, voice_piranha_ripple, false },
    [SOUND_PIRANHA_LEAP] = { 0.36f, 0.6f, 421u, voice_piranha_leap, false },
    [SOUND_PIRANHA_SPLASH] = { 0.42f, 0.55f, 422u, voice_piranha_splash, false },
    [SOUND_PIRANHA_HIT] = { 0.3f, 0.55f, 423u, voice_piranha_hit, false },
    [SOUND_WALRUS_STEP] = { 0.24f, 0.5f, 430u, voice_walrus_step, false },
    [SOUND_WALRUS_BELLOW] = { 0.85f, 0.7f, 431u, voice_walrus_bellow, false },
    [SOUND_WALRUS_SLAM] = { 0.65f, 0.8f, 432u, voice_walrus_slam, false },
    [SOUND_WALRUS_HIT] = { 0.46f, 0.65f, 433u, voice_walrus_hit, false },
    [SOUND_COG_TICK] = { 0.07f, 0.28f, 500u, voice_cog_tick, false },
    [SOUND_COG_REAR] = { 0.38f, 0.45f, 501u, voice_cog_rear, false },
    [SOUND_COG_NIP] = { 0.18f, 0.50f, 502u, voice_cog_nip, false },
    [SOUND_COG_HIT] = { 0.45f, 0.60f, 503u, voice_cog_hit, false },
    [SOUND_SENTRY_CHIME] = { 0.55f, 0.55f, 504u, voice_sentry_chime, false },
    [SOUND_SENTRY_LAUNCH] = { 0.34f, 0.50f, 505u, voice_sentry_launch, false },
    [SOUND_SENTRY_CLACK] = { 0.09f, 0.38f, 506u, voice_sentry_clack, false },
    [SOUND_SENTRY_SHUT] = { 0.22f, 0.45f, 507u, voice_sentry_shut, false },
    [SOUND_SENTRY_HIT] = { 0.40f, 0.65f, 508u, voice_sentry_hit, false },
    [SOUND_GARGOYLE_REAR] = { 0.70f, 0.65f, 509u, voice_gargoyle_rear, false },
    [SOUND_GARGOYLE_SLAM] = { 0.90f, 0.85f, 510u, voice_gargoyle_slam, false },
    [SOUND_GARGOYLE_RING] = { 0.80f, 0.45f, 511u, voice_gargoyle_ring, false },
    [SOUND_GARGOYLE_HURT] = { 0.45f, 0.65f, 512u, voice_gargoyle_hurt, false },
    [SOUND_GARGOYLE_HIT] = { 0.90f, 0.75f, 513u, voice_gargoyle_hit, false },
    [SOUND_PENDULUM_TOCK] = { 0.16f, 0.34f, 514u, voice_pendulum_tock, false },
    [SOUND_PAWL_CLICK] = { 0.12f, 0.45f, 515u, voice_pawl_click, false },
    [SOUND_PAWL_SNAP] = { 0.24f, 0.65f, 516u, voice_pawl_snap, false },
    [SOUND_WEIGHT_DROP] = { 0.50f, 0.45f, 517u, voice_weight_drop, false },
    [SOUND_WEIGHT_THUD] = { 0.35f, 0.70f, 518u, voice_weight_thud, false },
    [SOUND_TEETH_CLANK] = { 0.30f, 0.60f, 519u, voice_teeth_clank, false },
    [SOUND_CLOCK_LEVER] = { 0.34f, 0.55f, 520u, voice_clock_lever, false },
    [SOUND_CLOCK_WIND] = { 0.60f, 0.50f, 521u, voice_clock_wind, false },
    [SOUND_TUBE_IN] = { 0.55f, 0.60f, 522u, voice_tube_in, false },
    [SOUND_TUBE_OUT] = { 0.40f, 0.55f, 523u, voice_tube_out, false },
    [SOUND_BRASS_PANEL] = { 0.90f, 0.55f, 524u, voice_brass_panel, false },
    [SOUND_MOUSE_CRACK] = { 0.30f, 0.50f, 525u, voice_mouse_crack, false },
    [SOUND_MOUSE_FREED] = { 0.55f, 0.60f, 526u, voice_mouse_freed, false },
    [SOUND_MOUSE_CHEER] = { 0.16f, 0.34f, 527u, voice_mouse_cheer, false },
    [SOUND_MICE_FREED] = { 1.20f, 0.65f, 528u, voice_mice_freed, false },
    [SOUND_WATCH_PICKUP] = { 0.80f, 0.65f, 529u, voice_watch_pickup, false },
    [SOUND_WATCH_CHARGED] = { 0.32f, 0.50f, 530u, voice_watch_charged, false },
    [SOUND_WATCH_PULSE] = { 0.80f, 0.65f, 531u, voice_watch_pulse, false },
    [SOUND_WATCH_WIDE] = { 1.30f, 0.80f, 532u, voice_watch_wide, false },
    [SOUND_WATCH_END] = { 0.45f, 0.45f, 533u, voice_watch_end, false },
    [SOUND_MIDNIGHT_TOLL] = { 2.20f, 0.90f, 534u, voice_midnight_toll, false },
    [SOUND_GEAR_FREE] = { 1.40f, 0.75f, 535u, voice_gear_free, false },
    [SOUND_BLOW] = { 0.16f, 0.60f, 721u, voice_blow, false },
    [SOUND_WALRUS_CRACK] = { 0.55f, 0.55f, 434u, voice_walrus_crack, false },
    [SOUND_COURTIER_GLIDE] = { 0.22f, 0.27f, 600u, voice_courtier_glide, false },
    [SOUND_COURTIER_BOW] = { 0.50f, 0.35f, 601u, voice_courtier_bow, false },
    [SOUND_COURTIER_RAISE] = { 0.50f, 0.45f, 602u, voice_courtier_raise, false },
    [SOUND_COURTIER_SPIN] = { 0.50f, 0.50f, 603u, voice_courtier_spin, false },
    [SOUND_COURTIER_HIT] = { 0.34f, 0.60f, 604u, voice_courtier_hit, false },
    [SOUND_PRISM_TINKLE] = { 0.30f, 0.28f, 605u, voice_prism_tinkle, false },
    [SOUND_PRISM_CHIME] = { 0.50f, 0.55f, 606u, voice_prism_chime, false },
    [SOUND_PRISM_FIRE] = { 0.42f, 0.55f, 607u, voice_prism_fire, false },
    [SOUND_PRISM_HIT] = { 0.32f, 0.55f, 608u, voice_prism_hit, false },
    [SOUND_SENTINEL_STEP] = { 0.30f, 0.50f, 609u, voice_sentinel_step, false },
    [SOUND_SENTINEL_PLANT] = { 0.95f, 0.70f, 610u, voice_sentinel_plant, false },
    [SOUND_SENTINEL_STAMP] = { 0.70f, 0.80f, 611u, voice_sentinel_stamp, false },
    [SOUND_SENTINEL_HURT] = { 0.45f, 0.65f, 612u, voice_sentinel_hurt, false },
    [SOUND_SENTINEL_BREAK] = { 0.80f, 0.75f, 613u, voice_sentinel_break, false },
    [SOUND_MIRROR_PICKUP] = { 0.95f, 0.65f, 614u, voice_mirror_pickup, false },
    [SOUND_MIRROR_CHARGED] = { 0.35f, 0.45f, 615u, voice_mirror_charged, false },
    [SOUND_MIRROR_FLASH] = { 0.30f, 0.55f, 616u, voice_mirror_flash, false },
    [SOUND_MIRROR_WIDE] = { 0.70f, 0.70f, 617u, voice_mirror_wide, false },
    [SOUND_MIRROR_BOUNCE] = { 0.18f, 0.40f, 618u, voice_mirror_bounce, false },
    [SOUND_MIRROR_HIT] = { 0.30f, 0.55f, 619u, voice_mirror_hit, false },
    [SOUND_SOCKET_LIT] = { 1.00f, 0.65f, 620u, voice_socket_lit, false },
    [SOUND_HALLS_BRIDGE] = { 0.90f, 0.50f, 621u, voice_halls_bridge, false },
    [SOUND_HALLS_PANEL_WARN] = { 0.60f, 0.55f, 622u, voice_halls_panel_warn, false },
    [SOUND_HALLS_PANEL_SLAM] = { 0.40f, 0.70f, 623u, voice_halls_panel_slam, false },
    [SOUND_HALLS_PANEL_OPEN] = { 0.55f, 0.40f, 624u, voice_halls_panel_open, false },
    [SOUND_HALLS_LEVER] = { 0.30f, 0.50f, 625u, voice_halls_lever, false },
    [SOUND_HALLS_SWEEP] = { 0.60f, 0.35f, 626u, voice_halls_sweep, false },
    [SOUND_HALLS_BEAM_ON] = { 0.30f, 0.35f, 627u, voice_halls_beam_on, false },
    [SOUND_HALLS_ICICLE] = { 0.35f, 0.45f, 628u, voice_halls_icicle, false },
    [SOUND_HALLS_SPIKES] = { 0.26f, 0.50f, 629u, voice_halls_spikes, false },
    [SOUND_HALLS_CRUMBLE] = { 0.55f, 0.50f, 630u, voice_halls_crumble, false },
    [SOUND_HALLS_SHATTER] = { 0.60f, 0.65f, 631u, voice_halls_shatter, false },
    [SOUND_HALLS_COIN] = { 0.28f, 0.45f, 632u, voice_halls_coin, false },
    [SOUND_HALLS_WARP] = { 0.60f, 0.55f, 633u, voice_halls_warp, false },
    [SOUND_FAIRY_CRACK] = { 0.34f, 0.45f, 634u, voice_fairy_crack, false },
    [SOUND_FAIRY_FREED] = { 0.70f, 0.55f, 635u, voice_fairy_freed, false },
    [SOUND_FAIRY_CHEER] = { 0.26f, 0.35f, 636u, voice_fairy_cheer, false },
    [SOUND_FAIRIES_FREED] = { 1.30f, 0.65f, 637u, voice_fairies_freed, false },
    [SOUND_HALLS_MIRRORS_BREAK] = { 1.40f, 0.70f, 638u, voice_halls_mirrors_break, false },
    [SOUND_GEYSER_BUBBLE] = { 0.6f, 0.35f, 440u, voice_geyser_bubble, false },
    [SOUND_GEYSER_ERUPT] = { 0.85f, 0.7f, 441u, voice_geyser_erupt, false },
    [SOUND_FLOE_CREAK] = { 0.55f, 0.35f, 442u, voice_floe_creak, false },
    [SOUND_SEAL_CRACK] = { 0.34f, 0.45f, 450u, voice_seal_crack, false },
    [SOUND_SEAL_FREED] = { 0.65f, 0.6f, 451u, voice_seal_freed, false },
    [SOUND_SEAL_CHEER] = { 0.24f, 0.45f, 452u, voice_seal_cheer, false },
    [SOUND_SEALS_FREED] = { 1.05f, 0.65f, 453u, voice_seals_freed, false },
    [SOUND_SHIP_BELL] = { 1.3f, 0.65f, 324u, voice_ship_bell, false },
    [SOUND_DECKHAND_CRACK] = { 0.5f, 0.55f, 325u, voice_deckhand_crack, false },
    [SOUND_DECKHAND_FREED] = { 0.8f, 0.65f, 326u, voice_deckhand_freed, false },
    [SOUND_DECKHAND_CHEER] = { 0.4f, 0.45f, 327u, voice_deckhand_cheer, false },
    [SOUND_SCUTTLER_TREMBLE] = { 0.55f, 0.5f, 329u, voice_scuttler_tremble, false },
    [SOUND_SCUTTLER_BURST] = { 0.4f, 0.7f, 330u, voice_scuttler_burst, false },
    [SOUND_DECKHANDS_FREED] = { 1.2f, 0.65f, 328u, voice_deckhands_freed, false },
    [SOUND_GREMLIN_SKITTER] = { 0.09f, 0.3f, 236u, voice_gremlin_skitter, false },
    [SOUND_GREMLIN_HISS] = { 0.3f, 0.4f, 237u, voice_gremlin_hiss, false },
    [SOUND_GREMLIN_HIT] = { 0.28f, 0.5f, 238u, voice_gremlin_hit, false },
    [SOUND_SWOOPER_SQUEAK] = { 0.22f, 0.5f, 239u, voice_swooper_squeak, false },
    [SOUND_SWOOPER_DIVE] = { 0.5f, 0.5f, 240u, voice_swooper_dive, false },
    [SOUND_SWOOPER_FLAP] = { 0.09f, 0.3f, 241u, voice_swooper_flap, false },
    [SOUND_SWOOPER_PERCH] = { 0.12f, 0.35f, 242u, voice_swooper_perch, false },
    [SOUND_SWOOPER_HIT] = { 0.3f, 0.5f, 243u, voice_swooper_hit, false },
    [SOUND_GOLEM_STEP] = { 0.18f, 0.55f, 244u, voice_golem_step, false },
    [SOUND_GOLEM_PULSE] = { 0.7f, 0.5f, 245u, voice_golem_pulse, false },
    [SOUND_GOLEM_SLAM] = { 0.55f, 0.7f, 246u, voice_golem_slam, false },
    [SOUND_GOLEM_CLINK] = { 0.35f, 0.5f, 247u, voice_golem_clink, false },
    [SOUND_GOLEM_HIT] = { 0.3f, 0.6f, 248u, voice_golem_hit, false },
    [SOUND_GOLEM_CRUMBLE] = { 0.9f, 0.6f, 249u, voice_golem_crumble, false },
    [SOUND_TORCH_PICKUP] = { 0.9f, 0.55f, 250u, voice_torch_pickup, false },
    [SOUND_TORCH_THROW] = { 0.3f, 0.5f, 251u, voice_torch_throw, false },
    [SOUND_TORCH_LAND] = { 0.5f, 0.55f, 252u, voice_torch_land, false },
    [SOUND_TORCH_STREAM] = { 0.7f, 0.5f, 253u, voice_torch_stream, false },
    [SOUND_TORCH_HIT] = { 0.3f, 0.5f, 254u, voice_torch_hit, false },
    [SOUND_ROCK_CREAK] = { 0.6f, 0.45f, 255u, voice_rock_creak, false },
    [SOUND_ROCK_LAND] = { 0.45f, 0.6f, 256u, voice_rock_land, false },
    [SOUND_ROCK_PATTER] = { 0.06f, 0.3f, 257u, voice_rock_patter, false },
    [SOUND_BOULDER_ROLL] = { 0.9f, 0.5f, 258u, voice_boulder_roll, false },
    [SOUND_MINE_DRIP] = { 0.25f, 0.3f, 259u, voice_mine_drip, false },
    [SOUND_TIMBER_CRACK] = { 0.5f, 0.5f, 260u, voice_timber_crack, false },
    [SOUND_LEVER_CLUNK] = { 0.25f, 0.5f, 261u, voice_lever_clunk, false },
    [SOUND_MINER_CHEER] = { 0.8f, 0.55f, 262u, voice_miner_cheer, false },
    [SOUND_CART_CLATTER] = { 0.12f, 0.3f, 263u, voice_cart_clatter, false },
    [SOUND_CAGE_HAUL] = { 1.0f, 0.5f, 264u, voice_cage_haul, false },
    [SOUND_SPIKE_RUST] = { 0.3f, 0.5f, 265u, voice_spike_rust, false },
    [SOUND_SWING_CREAK] = { 0.4f, 0.35f, 267u, voice_swing_creak, false },
    [SOUND_DRILL_WHINE] = { 0.5f, 0.4f, 268u, voice_drill_whine, false },
    [SOUND_BARREL_ENTER] = { 0.45f, 0.5f, 269u, voice_barrel_enter, false },
    [SOUND_CHEST_OPEN] = { 0.5f, 0.5f, 270u, voice_chest_open, false },
    [SOUND_MINER_HOORAY] = { 0.45f, 0.45f, 271u, voice_miner_hooray, false },
    [SOUND_MINERS_FREED] = { 1.3f, 0.65f, 272u, voice_miners_freed, false },
    [SOUND_QUAKE_RUMBLE] = { 3.0f, 0.7f, 273u, voice_quake_rumble, false },
    [SOUND_QUAKE_HEAVE] = { 0.25f, 0.55f, 274u, voice_quake_heave, false },
    [SOUND_SNOWLING_CLANK] = { 0.14f, 0.45f, 400u, voice_snowling_clank, false },
    [SOUND_SNOWLING_WINDUP] = { 0.35f, 0.4f, 401u, voice_snowling_windup, false },
    [SOUND_SNOWLING_JAB] = { 0.16f, 0.5f, 402u, voice_snowling_jab, false },
    [SOUND_SNOWLING_HIT] = { 0.4f, 0.65f, 403u, voice_snowling_hit, false },
    [SOUND_KITE_FLAP] = { 0.18f, 0.4f, 404u, voice_kite_flap, false },
    [SOUND_KITE_ROCK] = { 0.5f, 0.4f, 405u, voice_kite_rock, false },
    [SOUND_KITE_DROP] = { 0.3f, 0.45f, 406u, voice_kite_drop, false },
    [SOUND_KITE_BOMB_BURST] = { 0.45f, 0.6f, 407u, voice_kite_bomb_burst, false },
    [SOUND_KITE_HIT] = { 0.35f, 0.5f, 408u, voice_kite_hit, false },
    [SOUND_KNIGHT_STEP] = { 0.22f, 0.6f, 409u, voice_knight_step, false },
    [SOUND_KNIGHT_SCRAPE] = { 0.7f, 0.5f, 410u, voice_knight_scrape, false },
    [SOUND_KNIGHT_CHARGE] = { 0.9f, 0.65f, 411u, voice_knight_charge, false },
    [SOUND_KNIGHT_CRACK] = { 0.5f, 0.6f, 412u, voice_knight_crack, false },
    [SOUND_KNIGHT_HIT] = { 0.7f, 0.75f, 413u, voice_knight_hit, false },
    [SOUND_SHIELD_PICKUP] = { 0.8f, 0.55f, 420u, voice_shield_pickup, false },
    [SOUND_SHIELD_RAISE] = { 0.16f, 0.4f, 421u, voice_shield_raise, false },
    [SOUND_SHIELD_GLANCE] = { 0.3f, 0.55f, 422u, voice_shield_glance, false },
    [SOUND_SHIELD_DASH] = { 0.3f, 0.5f, 423u, voice_shield_dash, false },
    [SOUND_FORT_LEVER] = { 0.35f, 0.7f, 430u, voice_fort_lever, false },
    [SOUND_BRIDGE_LOWER] = { 1.3f, 0.75f, 431u, voice_bridge_lower, false },
    [SOUND_GATE_CHAIN] = { 0.55f, 0.65f, 432u, voice_gate_chain, false },
    [SOUND_GATE_SLAM] = { 0.7f, 0.8f, 433u, voice_gate_slam, false },
    [SOUND_CATAPULT_CREAK] = { 0.7f, 0.55f, 434u, voice_catapult_creak, false },
    [SOUND_CATAPULT_LAUNCH] = { 0.4f, 0.75f, 435u, voice_catapult_launch, false },
    [SOUND_CATAPULT_LAND] = { 0.55f, 0.7f, 436u, voice_catapult_land, false },
    [SOUND_PUP_BARK] = { 0.45f, 0.6f, 437u, voice_pup_bark, false },
    [SOUND_PUP_FREE] = { 0.6f, 0.65f, 438u, voice_pup_free, false },
    [SOUND_SLIDER_SCRAPE] = { 0.5f, 0.55f, 439u, voice_slider_scrape, false },
    [SOUND_BANNER_SHATTER] = { 1.0f, 0.7f, 440u, voice_banner_shatter, false },
    [SOUND_SHIELD_SMASH] = { 0.55f, 0.75f, 424u, voice_shield_smash, false },
    [SOUND_SCARECROW_RUSTLE] = { 0.16f, 0.35f, 901u, voice_scarecrow_rustle, false },
    [SOUND_SCARECROW_RAISE] = { 0.4f, 0.4f, 902u, voice_scarecrow_raise, false },
    [SOUND_SCARECROW_LUNGE] = { 0.3f, 0.55f, 903u, voice_scarecrow_lunge, false },
    [SOUND_SCARECROW_HIT] = { 0.4f, 0.6f, 904u, voice_scarecrow_hit, false },
    [SOUND_ZOMBIE_RISE] = { 0.75f, 0.6f, 1200u, voice_zombie_rise, false },
    [SOUND_ZOMBIE_GROAN] = { 0.9f, 0.55f, 1201u, voice_zombie_groan, false },
    [SOUND_ZOMBIE_HAUL] = { 0.22f, 0.35f, 1202u, voice_zombie_haul, false },
    [SOUND_ZOMBIE_HIT] = { 0.35f, 0.65f, 1203u, voice_zombie_hit, false },
    [SOUND_ZOMBIE_SINK] = { 0.6f, 0.45f, 1204u, voice_zombie_sink, false },
    [SOUND_GHOST_MOAN] = { 1.1f, 0.45f, 1205u, voice_ghost_moan, false },
    [SOUND_GHOST_LUNGE] = { 0.45f, 0.55f, 1206u, voice_ghost_lunge, false },
    [SOUND_GHOST_HIT] = { 0.5f, 0.55f, 1207u, voice_ghost_hit, false },
    [SOUND_HAG_ENTER] = { 0.9f, 0.6f, 1208u, voice_hag_enter, false },
    [SOUND_HAG_CACKLE] = { 1.15f, 0.6f, 1209u, voice_hag_cackle, false },
    [SOUND_HAG_CAST] = { 0.8f, 0.5f, 1210u, voice_hag_cast, false },
    [SOUND_HAG_HEX] = { 0.3f, 0.55f, 1211u, voice_hag_hex, false },
    [SOUND_HAG_BURST] = { 0.35f, 0.5f, 1212u, voice_hag_burst, false },
    [SOUND_HAG_SWOOP] = { 0.6f, 0.65f, 1213u, voice_hag_swoop, false },
    [SOUND_HAG_SHAKE] = { 0.7f, 0.65f, 1214u, voice_hag_shake, false },
    [SOUND_SKULL_FALL] = { 0.5f, 0.4f, 1215u, voice_skull_fall, false },
    [SOUND_SKULL_BREAK] = { 0.3f, 0.6f, 1216u, voice_skull_break, false },
    [SOUND_HAG_SUMMON] = { 1.2f, 0.6f, 1217u, voice_hag_summon, false },
    [SOUND_HAG_DIZZY] = { 1.0f, 0.45f, 1218u, voice_hag_dizzy, false },
    [SOUND_HAG_HURT] = { 0.4f, 0.65f, 1219u, voice_hag_hurt, false },
    [SOUND_HAG_SHIELD] = { 0.25f, 0.4f, 1220u, voice_hag_shield, false },
    [SOUND_HAG_SHRIEK] = { 0.8f, 0.6f, 1221u, voice_hag_shriek, false },
    [SOUND_HAG_WAIL] = { 1.6f, 0.6f, 1222u, voice_hag_wail, false },
    [SOUND_HAG_THUD] = { 0.35f, 0.75f, 1223u, voice_hag_thud, false },
    [SOUND_HAG_FLEE] = { 1.0f, 0.55f, 1224u, voice_hag_flee, false },
    [SOUND_SANTA_CAGE_HIT] = { 0.55f, 0.65f, 1225u, voice_santa_cage_hit, false },
    [SOUND_SANTA_CAGE_BREAK] = { 1.1f, 0.7f, 1226u, voice_santa_cage_break, false },
    [SOUND_SANTA_HO] = { 1.15f, 0.65f, 1227u, voice_santa_ho, false },
    [SOUND_SANTA_DASH] = { 0.7f, 0.45f, 1228u, voice_santa_dash, false },
    [SOUND_PASSAGE_GRIND] = { 1.4f, 0.65f, 1229u, voice_passage_grind, false },
    [SOUND_PASSAGE_ENTER] = { 0.7f, 0.4f, 1230u, voice_passage_enter, false },
    [SOUND_HEX_MARK] = { 0.4f, 0.55f, 1231u, voice_hex_mark, false },
    [SOUND_GIFT_THROW] = { 0.3f, 0.45f, 1232u, voice_gift_throw, false },
    [SOUND_GIFT_LAND] = { 0.5f, 0.3f, 1233u, voice_gift_land, false },
    [SOUND_SLEIGH_ARRIVE] = { 1.6f, 0.55f, 1234u, voice_sleigh_arrive, false },
    [SOUND_SLEIGH_TAKE_OFF] = { 1.7f, 0.6f, 1235u, voice_sleigh_take_off, false },
    [SOUND_END_CHIME] = { 2.4f, 0.6f, 1236u, voice_end_chime, false },
    [SOUND_DEDICATION_BELL] = { 2.0f, 0.4f, 1237u, voice_dedication_bell, false },
    [SOUND_FLOOR_CRACK] = { 0.75f, 0.6f, 1238u, voice_floor_crack, false },
    [SOUND_FLOOR_BREAK] = { 1.2f, 0.7f, 1239u, voice_floor_break, false },
    [SOUND_CROW_CAW] = { 0.5f, 0.5f, 905u, voice_crow_caw, false },
    [SOUND_CROW_FLAP] = { 0.2f, 0.3f, 906u, voice_crow_flap, false },
    [SOUND_CROW_DROP] = { 0.7f, 0.4f, 907u, voice_crow_drop, false },
    [SOUND_CROW_CLANG] = { 0.5f, 0.6f, 908u, voice_crow_clang, false },
    [SOUND_CROW_HIT] = { 0.35f, 0.55f, 909u, voice_crow_hit, false },
    [SOUND_BRUTE_STEP] = { 0.22f, 0.6f, 910u, voice_brute_step, false },
    [SOUND_BRUTE_WHIRL] = { 0.5f, 0.5f, 911u, voice_brute_whirl, false },
    [SOUND_BRUTE_SWING] = { 0.55f, 0.7f, 912u, voice_brute_swing, false },
    [SOUND_BRUTE_HURT] = { 0.4f, 0.6f, 913u, voice_brute_hurt, false },
    [SOUND_BRUTE_HIT] = { 0.7f, 0.65f, 914u, voice_brute_hit, false },
    [SOUND_REINS_PICKUP] = { 0.7f, 0.55f, 915u, voice_reins_pickup, false },
    [SOUND_REINS_LASH] = { 0.32f, 0.55f, 916u, voice_reins_lash, false },
    [SOUND_REINS_HOOK] = { 0.45f, 0.6f, 917u, voice_reins_hook, false },
    [SOUND_REINS_LET_GO] = { 0.3f, 0.45f, 918u, voice_reins_let_go, false },
    [SOUND_REINS_HIT] = { 0.25f, 0.6f, 919u, voice_reins_hit, false },
    [SOUND_CALF_CRACK] = { 0.35f, 0.55f, 920u, voice_calf_crack, false },
    [SOUND_CALF_FREED] = { 0.5f, 0.6f, 921u, voice_calf_freed, false },
    [SOUND_CALF_BLEAT] = { 0.3f, 0.4f, 922u, voice_calf_bleat, false },
    /* the Hot Springs */
    [SOUND_MACAQUE_STEP] = { 0.09f, 0.35f, 1500u, voice_macaque_step, false },
    [SOUND_MACAQUE_HOP] = { 0.24f, 0.50f, 1501u, voice_macaque_hop, false },
    [SOUND_MACAQUE_LAND] = { 0.16f, 0.40f, 1502u, voice_macaque_land, false },
    [SOUND_MACAQUE_ADJUST] = { 0.55f, 0.35f, 1503u, voice_macaque_adjust, false },
    [SOUND_MACAQUE_HIT] = { 0.40f, 0.60f, 1504u, voice_macaque_hit, false },
    [SOUND_WISP_WHISTLE] = { 0.50f, 0.42f, 1505u, voice_wisp_whistle, false },
    [SOUND_WISP_BURST] = { 0.60f, 0.65f, 1506u, voice_wisp_burst, false },
    [SOUND_WISP_HIT] = { 0.45f, 0.60f, 1507u, voice_wisp_hit, false },
    [SOUND_TOAD_GURGLE] = { 0.70f, 0.55f, 1508u, voice_toad_gurgle, false },
    [SOUND_TOAD_SPIT] = { 0.26f, 0.55f, 1509u, voice_toad_spit, false },
    [SOUND_TOAD_SPLASH] = { 0.45f, 0.55f, 1510u, voice_toad_splash, false },
    [SOUND_TOAD_HOP] = { 0.30f, 0.50f, 1511u, voice_toad_hop, false },
    [SOUND_TOAD_LAND] = { 0.36f, 0.50f, 1512u, voice_toad_land, false },
    [SOUND_TOAD_HURT] = { 0.32f, 0.60f, 1513u, voice_toad_hurt, false },
    [SOUND_TOAD_HIT] = { 0.60f, 0.65f, 1514u, voice_toad_hit, false },
    [SOUND_SPRING_BUBBLE] = { 0.70f, 0.45f, 1515u, voice_spring_bubble, false },
    [SOUND_SPRING_ERUPT] = { 0.90f, 0.68f, 1516u, voice_spring_erupt, false },
    [SOUND_VENT_PUFF] = { 0.55f, 0.45f, 1517u, voice_vent_puff, false },
    [SOUND_DRIP_SHAKE] = { 0.36f, 0.40f, 1518u, voice_drip_shake, false },
    [SOUND_DRIP_SHATTER] = { 0.34f, 0.50f, 1519u, voice_drip_shatter, false },
    [SOUND_ROCK_SPIKE] = { 0.30f, 0.55f, 1520u, voice_rock_spike, false },
    [SOUND_SCALD_SPLASH] = { 0.80f, 0.72f, 1521u, voice_scald_splash, false },
    [SOUND_PLANK_CREAK] = { 0.36f, 0.45f, 1522u, voice_plank_creak, false },
    [SOUND_PLANK_BREAK] = { 0.45f, 0.60f, 1523u, voice_plank_break, false },
    [SOUND_FAN_PICKUP] = { 0.85f, 0.70f, 1524u, voice_fan_pickup, false },
    [SOUND_FAN_GUST] = { 0.45f, 0.60f, 1525u, voice_fan_gust, false },
    [SOUND_FAN_GALE] = { 0.95f, 0.75f, 1526u, voice_fan_gale, false },
    [SOUND_FAN_GLIDE] = { 0.40f, 0.40f, 1527u, voice_fan_glide, false },
    [SOUND_CURTAIN_PART] = { 0.95f, 0.60f, 1528u, voice_curtain_part, false },
    [SOUND_BAMBOO_GATE] = { 0.85f, 0.60f, 1529u, voice_bamboo_gate, false },
    [SOUND_SPRING_LEVER] = { 0.45f, 0.55f, 1530u, voice_spring_lever, false },
    [SOUND_BUN_COIN] = { 0.22f, 0.45f, 1531u, voice_bun_coin, false },
    [SOUND_SPRING_CHARM] = { 0.65f, 0.55f, 1532u, voice_spring_charm, false },
    [SOUND_MONKEY_CRACK] = { 0.36f, 0.55f, 1533u, voice_monkey_crack, false },
    [SOUND_MONKEY_FREED] = { 0.55f, 0.65f, 1534u, voice_monkey_freed, false },
    [SOUND_MONKEY_CHEER] = { 0.22f, 0.40f, 1535u, voice_monkey_cheer, false },
    [SOUND_VENT_HISS] = { 0.45f, 0.35f, 1600u, voice_vent_hiss, false },
    [SOUND_MONKEYS_FREED] = { 1.10f, 0.80f, 1536u, voice_monkeys_freed, false },
    [SOUND_CALVES_FREED] = { 1.0f, 0.6f, 923u, voice_calves_freed, false },
    [SOUND_BARNEY_BARK] = { 0.45f, 0.75f, 801u, voice_barney_bark, false },
    [SOUND_BARNEY_YIP] = { 0.15f, 0.45f, 802u, voice_barney_yip, false },
    [SOUND_BARNEY_HOP] = { 0.45f, 0.45f, 803u, voice_barney_hop, false },
};

static bool known(SoundId id)
{
    return (int)id >= 0 && (int)id < SOUND_COUNT;
}

float synth_duration(SoundId id)
{
    return known(id) ? specs[id].seconds : 0.0f;
}

bool synth_is_loop(SoundId id)
{
    return known(id) && specs[id].loops;
}

bool synth_render(SoundId id, Sample *out)
{
    out->data = NULL;
    out->length = 0;
    if (!known(id)) {
        return false;
    }

    const SoundSpec *spec = &specs[id];
    const int length = (int)(spec->seconds * (float)SYNTH_RATE);
    float *wave = calloc((size_t)length, sizeof *wave);
    int16_t *data = malloc((size_t)length * sizeof *data);
    if (wave == NULL || data == NULL) {
        free(wave);
        free(data);
        return false;
    }

    Chip chip = { .rng = { 0 } };
    rng_seed(&chip.rng, spec->seed);
    float loudest = 0.0f;
    /* A loop is run round twice, the first time only to settle the filters. */
    const int passes = spec->loops ? 2 : 1;
    for (int pass = 0; pass < passes; pass++) {
        loudest = 0.0f;
        if (pass > 0) {
            /* Same noise again, so the second round is the first one settled. */
            rng_seed(&chip.rng, spec->seed);
            memset(chip.held, 0, sizeof chip.held);
            memset(chip.clock, 0, sizeof chip.clock);
        }
        for (int i = 0; i < length; i++) {
            const int from_end = length - 1 - i;
            const float head = spec->loops ? 1.0f
                : minf((float)i / (float)HEAD_FADE_SAMPLES, 1.0f);
            const float tail = spec->loops ? 1.0f
                : minf((float)from_end / (float)TAIL_FADE_SAMPLES, 1.0f);
            wave[i] = spec->voice(&chip, (float)i / (float)SYNTH_RATE) * head * tail;
            loudest = maxf(loudest, fabsf(wave[i]));
        }
    }

    /* Level it to the sound's own peak, so none is louder than it should be. */
    const float gain = loudest > 0.0f ? spec->peak / loudest : 0.0f;
    for (int i = 0; i < length; i++) {
        data[i] = (int16_t)lrintf(wave[i] * gain * 32767.0f);
    }
    free(wave);

    out->data = data;
    out->length = length;
    return true;
}

void sample_free(Sample *sample)
{
    free(sample->data);
    sample->data = NULL;
    sample->length = 0;
}
