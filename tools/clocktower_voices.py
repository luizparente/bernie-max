#!/usr/bin/env python3
"""Writes the Clocktower's voices: one file pair per sound (include/sound/voice_<name>.h, src/sound/voice_<name>.c). Run from the tree's root."""

# name: (SoundId, what it is, length s, peak, extra helpers, body)
BELL = """/* A struck bell of pitch `f`: its partials are not in tune with each other, the high ones dying first. */
static float bell(float f, float t, float ring)
{
    if (t < 0.0f) {
        return 0.0f;
    }
    return sinf(TAU * f * t) * 0.34f * expf(-t / ring) + sinf(TAU * f * 2.76f * t) * 0.16f * expf(-t / (ring * 0.5f)) +
           sinf(TAU * f * 5.4f * t) * 0.07f * expf(-t / (ring * 0.25f));
}
"""
TAP = """/* A dry tap at `at` seconds: a wooden or brass click of pitch `f`. */
static float tap(Chip *chip, float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (noise(chip, 0, 7000.0f) * 0.3f + sinf(TAU * f * u) * 0.45f) * expf(-u / 0.012f) * fade_in(u, 0.001f);
}
"""
NOTE = """/* A music box tooth plucked at `at` seconds. */
static float tine(float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (sinf(TAU * f * u) * 0.32f + sinf(TAU * f * 3.99f * u) * 0.09f * expf(-u / 0.05f)) * expf(-u / 0.28f) * fade_in(u, 0.002f);
}
"""

V = [
 ("cog_tick", "COG_TICK", "a Cog Beetle's clockwork ticks as it walks: two tiny clicks (it repeats: mild)", 0.07, 0.28, TAP,
  "return (tap(chip, t, 0.0f, 2900.0f) + tap(chip, t, 0.032f, 2300.0f) * 0.7f) * fade_out(t, 0.07f);"),
 ("cog_rear", "COG_REAR", "the beetle winds itself up to nip: a ratchet of clicks that quicken and climb", 0.38, 0.45, TAP,
  "float sum = 0.0f;\n    float at = 0.0f;\n    for (int i = 0; i < 7; i++) {\n        sum += tap(chip, t, at, 900.0f + 170.0f * (float)i);\n        at += 0.075f - 0.007f * (float)i;\n    }\n    return sum * fade_out(t, 0.38f);"),
 ("cog_nip", "COG_NIP", "its pincers snip shut: two bright clacks of brass", 0.18, 0.5, TAP,
  "const float ring = sinf(TAU * 3400.0f * t) * 0.12f * expf(-t / 0.05f);\n    return (tap(chip, t, 0.0f, 1900.0f) + tap(chip, t, 0.07f, 1500.0f) + ring) * fade_out(t, 0.18f);"),
 ("cog_hit", "COG_HIT", "the beetle is struck: a spring lets go with a sproing and its tin shell clatters", 0.45, 0.6, TAP,
  "const float sproing = sinf(TAU * (340.0f * t + 9.0f * sinf(TAU * 17.0f * t))) * 0.3f * expf(-t / 0.14f);\n    const float tin = tap(chip, t, 0.0f, 1200.0f) + tap(chip, t, 0.11f, 1750.0f) * 0.7f + tap(chip, t, 0.2f, 1400.0f) * 0.5f + tap(chip, t, 0.27f, 2100.0f) * 0.35f;\n    return (sproing + tin) * fade_in(t, 0.002f) * fade_out(t, 0.45f);"),
 ("sentry_chime", "SENTRY_CHIME", "a Cuckoo Sentry's door flaps open: two sour music-box notes, the warning", 0.55, 0.55, NOTE,
  "(void)chip;\n    return (tine(t, 0.0f, 1318.5f) + tine(t, 0.2f, 1046.5f) + tine(t, 0.2f, 1108.7f) * 0.35f) * fade_out(t, 0.55f);"),
 ("sentry_launch", "SENTRY_LAUNCH", "it is thrown out on its spring: a rising boing and a rush of air", 0.34, 0.5, "",
  "const float boing = sinf(TAU * (180.0f * t + 900.0f * t * t + 5.0f * sinf(TAU * 26.0f * t))) * 0.34f * expf(-t / 0.22f);\n    const float air = noise(chip, 0, 2400.0f) * 0.14f * fade_in(t, 0.12f);\n    return (boing + air) * fade_in(t, 0.003f) * fade_out(t, 0.34f);"),
 ("sentry_clack", "SENTRY_CLACK", "its wooden wings clack like castanets", 0.09, 0.38, TAP,
  "return (tap(chip, t, 0.0f, 1100.0f) + tap(chip, t, 0.028f, 880.0f)) * fade_out(t, 0.09f);"),
 ("sentry_shut", "SENTRY_SHUT", "the little door shuts behind it: a wooden knock and the latch", 0.22, 0.45, TAP,
  "const float knock = sinf(TAU * 170.0f * t) * 0.4f * expf(-t / 0.05f) * fade_in(t, 0.002f);\n    return (knock + tap(chip, t, 0.09f, 2500.0f) * 0.7f) * fade_out(t, 0.22f);"),
 ("sentry_hit", "SENTRY_HIT", "the cuckoo is struck: a cracked two-note squawk and splintering wood", 0.4, 0.65, TAP,
  "const float squawk = pulse_at(t < 0.13f ? 990.0f - 900.0f * t : 660.0f - 500.0f * t, t, 0.25f) * 0.2f * expf(-t / 0.2f);\n    const float wood = tap(chip, t, 0.0f, 420.0f) + tap(chip, t, 0.08f, 610.0f) * 0.7f + tap(chip, t, 0.19f, 380.0f) * 0.5f;\n    return (squawk + wood) * fade_in(t, 0.002f) * fade_out(t, 0.4f);"),
 ("gargoyle_rear", "GARGOYLE_REAR", "the Chime Gargoyle rears: a low bell tone that swells under grinding stone", 0.7, 0.65, BELL,
  "const float stone = noise(chip, 0, 320.0f) * 0.2f * fade_out(t, 0.45f);\n    const float tone = (sinf(TAU * 98.0f * t) * 0.4f + sinf(TAU * 147.3f * t) * 0.2f + bell(196.0f, t, 0.9f) * 0.3f) * fade_in(t, 0.5f);\n    return (stone + tone) * fade_out(t, 0.7f);"),
 ("gargoyle_slam", "GARGOYLE_SLAM", "the hammer strikes its bell: one great clang", 0.9, 0.85, BELL,
  "const float hit = noise(chip, 0, 4200.0f) * 0.3f * expf(-t / 0.02f);\n    return (bell(233.0f, t, 0.45f) + bell(311.0f, t, 0.3f) * 0.5f + hit) * fade_in(t, 0.002f) * fade_out(t, 0.9f);"),
 ("gargoyle_ring", "GARGOYLE_RING", "the ring of sound races out along the floor: a wavering hum falling away", 0.8, 0.45, "",
  "(void)chip;\n    const float wobble = 0.6f + 0.4f * sinf(TAU * 13.0f * t);\n    return (sinf(TAU * (520.0f * t - 170.0f * t * t)) * 0.3f + sinf(TAU * (783.0f * t - 260.0f * t * t)) * 0.18f) * wobble * fade_in(t, 0.05f) * fade_out(t, 0.8f);"),
 ("gargoyle_hurt", "GARGOYLE_HURT", "the first blow: a stone grunt and its bell knocked askew", 0.45, 0.65, BELL,
  "const float grunt = saw(chip, 0, 118.0f - 70.0f * t) * 0.24f * expf(-t / 0.16f);\n    return (grunt + bell(466.0f, t - 0.03f, 0.18f) * 0.7f + noise(chip, 0, 900.0f) * 0.2f * expf(-t / 0.08f)) * fade_in(t, 0.003f) * fade_out(t, 0.45f);"),
 ("gargoyle_hit", "GARGOYLE_HIT", "the gargoyle is thrown: stone cracking apart and the bell tumbling after", 0.9, 0.75, BELL,
  "const float crack = noise(chip, 0, 5200.0f) * 0.3f * expf(-t / 0.05f) + noise(chip, 1, 600.0f) * 0.28f * expf(-t / 0.2f);\n    const float peal = bell(262.0f, t - 0.1f, 0.22f) + bell(208.0f, t - 0.32f, 0.2f) * 0.8f + bell(175.0f, t - 0.56f, 0.16f) * 0.6f;\n    return (crack + peal) * fade_in(t, 0.002f) * fade_out(t, 0.9f);"),
 ("pendulum_tock", "PENDULUM_TOCK", "a great pendulum passes the bottom of its swing: a deep wooden tock", 0.16, 0.34, "",
  "return (sinf(TAU * 210.0f * t) * 0.42f + noise(chip, 0, 1800.0f) * 0.16f * expf(-t / 0.006f)) * expf(-t / 0.04f) * fade_in(t, 0.001f) * fade_out(t, 0.16f);"),
 ("pawl_click", "PAWL_CLICK", "a spring pawl draws back with a click: the warning", 0.12, 0.45, TAP,
  "return (tap(chip, t, 0.0f, 3200.0f) + tap(chip, t, 0.05f, 3600.0f) * 0.8f) * fade_out(t, 0.12f);"),
 ("pawl_snap", "PAWL_SNAP", "the pawl snaps across: hard steel on steel", 0.24, 0.65, "",
  "const float bite = noise(chip, 0, 9000.0f) * 0.42f * expf(-t / 0.018f);\n    const float steel = (sinf(TAU * 1480.0f * t) * 0.22f + sinf(TAU * 2210.0f * t) * 0.14f) * expf(-t / 0.06f);\n    return (bite + steel + sinf(TAU * 130.0f * t) * 0.34f * expf(-t / 0.035f)) * fade_in(t, 0.001f) * fade_out(t, 0.24f);"),
 ("weight_drop", "WEIGHT_DROP", "a counterweight is let go: its chain runs rattling over the wheel", 0.5, 0.45, TAP,
  "float sum = 0.0f;\n    for (int i = 0; i < 11; i++) {\n        sum += tap(chip, t, 0.042f * (float)i, 1700.0f - 95.0f * (float)i);\n    }\n    return (sum + noise(chip, 1, 1100.0f) * 0.08f) * fade_out(t, 0.5f);"),
 ("weight_thud", "WEIGHT_THUD", "it reaches the bottom: a heavy iron thud", 0.35, 0.7, "",
  "return (sinf(TAU * (78.0f * t - 40.0f * t * t)) * 0.5f * expf(-t / 0.11f) + noise(chip, 0, 700.0f) * 0.26f * expf(-t / 0.05f) + sinf(TAU * 910.0f * t) * 0.07f * expf(-t / 0.09f)) *\n           fade_in(t, 0.002f) * fade_out(t, 0.35f);"),
 ("teeth_clank", "TEETH_CLANK", "the works catch him: a clank of teeth and a jangle", 0.3, 0.6, TAP,
  "const float iron = sinf(TAU * 290.0f * t) * 0.3f * expf(-t / 0.08f) + sinf(TAU * 737.0f * t) * 0.18f * expf(-t / 0.05f);\n    return (iron + tap(chip, t, 0.0f, 1600.0f) + tap(chip, t, 0.09f, 1250.0f) * 0.7f) * fade_in(t, 0.001f) * fade_out(t, 0.3f);"),
 ("clock_lever", "CLOCK_LEVER", "a lever box is thrown: a brass clunk and a small bright ping", 0.34, 0.55, TAP,
  "const float ping = sinf(TAU * 1975.0f * (t > 0.09f ? t - 0.09f : 0.0f)) * 0.2f * expf(-t / 0.12f) * (t > 0.09f ? 1.0f : 0.0f);\n    return (tap(chip, t, 0.0f, 340.0f) + tap(chip, t, 0.07f, 520.0f) + ping) * fade_out(t, 0.34f);"),
 ("clock_wind", "CLOCK_WIND", "the winding key goes round: three turns of the ratchet, each higher", 0.6, 0.5, TAP,
  "float sum = 0.0f;\n    for (int turn = 0; turn < 3; turn++) {\n        for (int i = 0; i < 4; i++) {\n            sum += tap(chip, t, 0.2f * (float)turn + 0.032f * (float)i, 800.0f + 260.0f * (float)turn + 40.0f * (float)i);\n        }\n    }\n    return sum * fade_out(t, 0.6f);"),
 ("tube_in", "TUBE_IN", "the mail tube takes him: a sucking rush of air that climbs, and a thoonk", 0.55, 0.6, "",
  "const float rush = noise(chip, 0, 900.0f + 7000.0f * t) * 0.26f * fade_in(t, 0.2f) * fade_out(t, 0.42f);\n    const float u = t - 0.36f;\n    const float thoonk = u > 0.0f ? sinf(TAU * (150.0f * u - 190.0f * u * u)) * 0.5f * expf(-u / 0.06f) : 0.0f;\n    return (rush + thoonk) * fade_out(t, 0.55f);"),
 ("tube_out", "TUBE_OUT", "...and spits him out: a hollow pop and a hiss", 0.4, 0.55, "",
  "const float pop = sinf(TAU * (210.0f * t + 620.0f * t * t)) * 0.44f * expf(-t / 0.05f);\n    const float hiss = noise(chip, 0, 5200.0f) * 0.16f * expf(-t / 0.14f);\n    return (pop + hiss) * fade_in(t, 0.003f) * fade_out(t, 0.4f);"),
 ("brass_panel", "BRASS_PANEL", "a brass panel grinds up into the roof and seats with a clunk", 0.9, 0.55, TAP,
  "const float grind = (noise(chip, 0, 260.0f) * 0.22f + saw(chip, 0, 64.0f) * 0.1f) * fade_in(t, 0.05f) * fade_out(t, 0.8f);\n    const float squeal = sinf(TAU * (610.0f + 40.0f * sinf(TAU * 7.0f * t)) * t) * 0.07f * fade_out(t, 0.7f);\n    return (grind + squeal + tap(chip, t, 0.76f, 230.0f) * 1.3f) * fade_out(t, 0.9f);"),
 ("mouse_crack", "MOUSE_CRACK", "a clock-mouse's glass case cracks: a sharp tick of glass and a worried squeak", 0.3, 0.5, "",
  "const float glass = (noise(chip, 0, 11000.0f) * 0.24f + sinf(TAU * 4100.0f * t) * 0.18f) * expf(-t / 0.02f);\n    const float u = t - 0.11f;\n    const float squeak = u > 0.0f ? sinf(TAU * (2100.0f * u + 2600.0f * u * u)) * 0.22f * expf(-u / 0.08f) * fade_in(u, 0.008f) : 0.0f;\n    return (glass + squeak) * fade_out(t, 0.3f);"),
 ("mouse_freed", "MOUSE_FREED", "the case shatters and the mouse squeaks for joy, twice", 0.55, 0.6, "",
  "const float shatter = noise(chip, 0, 9000.0f) * 0.3f * expf(-t / 0.07f) + (sinf(TAU * 3300.0f * t) + sinf(TAU * 4700.0f * t)) * 0.07f * expf(-t / 0.12f);\n    float squeak = 0.0f;\n    for (int i = 0; i < 2; i++) {\n        const float u = t - 0.18f - 0.14f * (float)i;\n        if (u > 0.0f) {\n            squeak += sinf(TAU * ((1900.0f + 350.0f * (float)i) * u + 4200.0f * u * u)) * 0.24f * expf(-u / 0.05f) * fade_in(u, 0.006f);\n        }\n    }\n    return (shatter + squeak) * fade_in(t, 0.002f) * fade_out(t, 0.55f);"),
 ("mouse_cheer", "MOUSE_CHEER", "a freed mouse hops: one small squeak", 0.16, 0.34, "",
  "(void)chip;\n    return sinf(TAU * (2300.0f * t + 3400.0f * t * t)) * 0.4f * expf(-t / 0.05f) * fade_in(t, 0.008f) * fade_out(t, 0.16f);"),
 ("mice_freed", "MICE_FREED", "all five mice are free: the music box plays up its comb and they squeak along", 1.2, 0.65, NOTE,
  "(void)chip;\n    static const float k_tune[6] = { 1046.5f, 1318.5f, 1568.0f, 1318.5f, 1760.0f, 2093.0f };\n    float sum = 0.0f;\n    for (int i = 0; i < 6; i++) {\n        sum += tine(t, 0.13f * (float)i, k_tune[i]);\n    }\n    const float u = t - 0.82f;\n    const float squeak = u > 0.0f ? sinf(TAU * (2200.0f * u + 3800.0f * u * u)) * 0.14f * expf(-u / 0.09f) : 0.0f;\n    return (sum + squeak) * fade_out(t, 1.2f);"),
 ("watch_pickup", "WATCH_PICKUP", "he takes the Chrono Pocket Watch: its lid clicks and the music box inside chimes up", 0.8, 0.65, NOTE + TAP,
  "const float tune = tine(t, 0.08f, 880.0f) + tine(t, 0.18f, 1108.7f) + tine(t, 0.28f, 1318.5f) + tine(t, 0.38f, 1760.0f);\n    return (tap(chip, t, 0.0f, 2600.0f) + tune + tap(chip, t, 0.56f, 3100.0f) * 0.4f + tap(chip, t, 0.68f, 2600.0f) * 0.4f) * fade_out(t, 0.8f);"),
 ("watch_charged", "WATCH_CHARGED", "the watch is wound full: two quick ticks and a high ting", 0.32, 0.5, TAP,
  "const float u = t - 0.11f;\n    const float ting = u > 0.0f ? sinf(TAU * 2794.0f * u) * 0.3f * expf(-u / 0.09f) * fade_in(u, 0.002f) : 0.0f;\n    return (tap(chip, t, 0.0f, 2200.0f) + tap(chip, t, 0.055f, 2600.0f) + ting) * fade_out(t, 0.32f);"),
 ("watch_pulse", "WATCH_PULSE", "time stops: a shimmering swell that sags down, its ticks drawing apart", 0.8, 0.65, TAP,
  "const float sag = sinf(TAU * (880.0f * t - 380.0f * t * t)) * 0.22f + sinf(TAU * (1320.0f * t - 560.0f * t * t)) * 0.14f;\n    const float ticks = tap(chip, t, 0.05f, 2000.0f) + tap(chip, t, 0.17f, 1700.0f) * 0.8f + tap(chip, t, 0.34f, 1400.0f) * 0.6f + tap(chip, t, 0.58f, 1100.0f) * 0.45f;\n    return (sag * expf(-t / 0.3f) * fade_in(t, 0.02f) + ticks * 0.6f) * fade_out(t, 0.8f);"),
 ("watch_wide", "WATCH_WIDE", "the charged pulse: a deep stroke under a wider, longer sag of time", 1.3, 0.8, NOTE + TAP,
  "const float deep = (sinf(TAU * (196.0f * t - 45.0f * t * t)) * 0.3f + sinf(TAU * (294.0f * t - 70.0f * t * t)) * 0.16f) * expf(-t / 0.55f);\n    const float high = tine(t, 0.0f, 1568.0f) + tine(t, 0.07f, 1175.0f) + tine(t, 0.16f, 784.0f);\n    const float ticks = tap(chip, t, 0.3f, 1600.0f) + tap(chip, t, 0.55f, 1300.0f) * 0.7f + tap(chip, t, 0.9f, 1000.0f) * 0.5f;\n    return (deep * fade_in(t, 0.02f) + high * 0.7f + ticks * 0.5f) * fade_out(t, 1.3f);"),
 ("watch_end", "WATCH_END", "time runs true again: ticks hurrying back up", 0.45, 0.45, TAP,
  "const float ticks = tap(chip, t, 0.0f, 1100.0f) * 0.6f + tap(chip, t, 0.15f, 1500.0f) * 0.8f + tap(chip, t, 0.25f, 1900.0f) + tap(chip, t, 0.32f, 2400.0f);\n    return ticks * fade_out(t, 0.45f);"),
 ("midnight_toll", "MIDNIGHT_TOLL", "the great bell tolls midnight: one vast, slow stroke", 2.2, 0.9, BELL,
  "const float hum = sinf(TAU * 65.4f * t) * 0.24f * expf(-t / 1.3f);\n    const float clapper = noise(chip, 0, 2400.0f) * 0.2f * expf(-t / 0.025f);\n    return (bell(130.8f, t, 1.1f) + bell(196.0f, t, 0.7f) * 0.5f + hum + clapper) * fade_in(t, 0.004f) * fade_out(t, 2.2f);"),
 ("gear_free", "GEAR_FREE", "the jammed gear snaps free: a crack of metal and the whole works whirring up", 1.4, 0.75, TAP,
  "const float crack = noise(chip, 0, 6000.0f) * 0.34f * expf(-t / 0.05f) + sinf(TAU * 120.0f * t) * 0.34f * expf(-t / 0.1f);\n    float ticks = 0.0f;\n    float at = 0.16f;\n    for (int i = 0; i < 14; i++) {\n        ticks += tap(chip, t, at, 700.0f + 90.0f * (float)i);\n        at += 0.16f * powf(0.86f, (float)i);\n    }\n    const float whirr = saw(chip, 0, 40.0f + 90.0f * t) * 0.09f * fade_in(t, 0.9f);\n    return (crack + ticks * 0.7f + whirr) * fade_in(t, 0.002f) * fade_out(t, 1.4f);"),
 ("runner_clang", "RUNNER_CLANG", "the sleigh runner lands on the boards: a ringing clang and a shake of sleigh bells", 0.9, 0.7, BELL,
  "const float land = (sinf(TAU * 620.0f * t) * 0.26f + sinf(TAU * 1490.0f * t) * 0.16f) * expf(-t / 0.18f);\n    const float jingle = bell(2093.0f, t - 0.14f, 0.12f) + bell(2637.0f, t - 0.24f, 0.1f) + bell(2349.0f, t - 0.36f, 0.12f) * 0.8f;\n    return (land + jingle * 0.6f + noise(chip, 0, 1200.0f) * 0.2f * expf(-t / 0.03f)) * fade_in(t, 0.002f) * fade_out(t, 0.9f);"),
]

for name, sid, what, length, peak, helpers, body in V:
    head = "/*\n * voice_%s.[ch] - SOUND_%s: %s\n */\n" % (name, sid, what)
    guard = "BERNIE_VOICE_%s_H" % sid
    with open("include/sound/voice_%s.h" % name, "w") as f:
        f.write(head + "#ifndef %s\n#define %s\n\n#include \"sound/chip.h\"\n\nfloat voice_%s(Chip *chip, float t);\n\n#endif /* %s */\n" % (guard, guard, name, guard))
    with open("src/sound/voice_%s.c" % name, "w") as f:
        f.write(head + "#include \"sound/voice_%s.h\"\n\n#include <math.h>\n\n#include \"core/mathutil.h\"\n#include \"sound/synth.h\"\n\n" % name)
        if helpers:
            f.write(helpers + "\n")
        f.write("float voice_%s(Chip *chip, float t)\n{\n    %s\n}\n" % (name, body))

# The registry rows, printed for synth.h and synth.c.
import re
def patch(path, anchor, text, before=True):
    s = open(path).read()
    if text.strip().split('\n')[0] in s:
        return
    assert anchor in s, (path, anchor)
    s = s.replace(anchor, text + anchor if before else anchor + text, 1)
    open(path, 'w').write(s)

patch('include/sound/synth.h', '    SOUND_BLOW,', '    /* The Clocktower: its three sentries, its works, the clock-mice, the Chrono Pocket Watch and midnight (net new, 2026-12-21) */\n' +
      ''.join('    SOUND_%s,  /* %s */\n' % (sid, what.replace('*/', '')) for _, sid, what, *_ in V))
rows = ''.join('    [SOUND_%s] = { %.2ff, %.2ff, %du, voice_%s, false },\n' % (sid, length, peak, 500 + i, name) for i, (name, sid, what, length, peak, *_) in enumerate(V))
s = open('src/sound/synth.c').read()
if '[SOUND_COG_TICK]' not in s:
    i = s.index('    [SOUND_BLOW]')
    s = s[:i] + rows + s[i:]
    last = s.rindex('#include "sound/voice_')
    j = s.index('\n', last) + 1
    s = s[:j] + ''.join('#include "sound/voice_%s.h"\n' % v[0] for v in V) + s[j:]
    open('src/sound/synth.c', 'w').write(s)
print(len(V))
