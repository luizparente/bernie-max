---
name: first-try-quality
description: The pre-delivery protocol that turns the user's rejections into checks Claude runs BEFORE reporting - a requirements ledger (including messages typed mid-turn), a self-critique loop for any art, bounds/reach checks, rule generalisation, reachability and measured percentages, a compact-scene check, a loose-ends sweep. Use at the start of every non-trivial request and again right before the final report; read it with feature-workflow.
---

# First-try quality (what the user's feedback says to do before they see it)

The user plays the result at once and sends the defects. Between 2026-12-07 and 2026-12-10 (the map, the house, Ember Caverns, Glimmer Lake) **dozens of feedback
messages were defects the first pass should have caught**. They fall into twelve classes; each has a gate below. Run the gates *before* the report, not after the user's reply.
The table quotes the user, so a gate is never "taste".

| # | Class of defect the user found | Gate that would have caught it |
| --- | --- | --- |
| 1 | **A second visual language**: the lake's pines, clouds, backdrop, sealion, gull and ice box were "a completely different design style... 100% consistent, no exceptions" | A (style match sheet) |
| 2 | **Creatures/art redone from scratch 2-3 times**: bats "a vampire head", the snake replaced the caterpillar, the sealion "a wolf", gulls "blobs", the "ice cube", the biplane "VERY CAREFUL" | B (design loop) |
| 3 | **A sprite cut off at its edges**: the sealion's breach, the sealion waking, the gull's top, all in one afternoon (the painter's box was smaller than the pose's reach) | C (bounds test) |
| 4 | **A rule applied to one thing, not all of them**: "every item respawns where he fell" was asked for the lantern, then the boomerang, then the sword; Shift/Ctrl/Alt; no snow in the house and the cave | D (siblings) |
| 5 | **Things changed that nobody asked to change**: "the seagull is way too big, the same size as before" | E (frozen list) |
| 6 | **A number or percentage read one way and wanted another**: "50% of the ground must crack, AND IN ADDITION 20% with a sealion"; "+50% at the end, the counter resets"; "at least a double" | F (measure the real value) |
| 7 | **Geometry the player cannot use**: stones "too high... stones at lower levels first"; wide lava with singles; 1-column gaps | G (reachability) |
| 8 | **Scenes too sparse or too wide**: "bring everything closer" asked four times for the upper staircase, the kitchen's gaps, "too much walking" | H (compactness) |
| 9 | **Invented or wrong things in a room**: a radiator cover under a window ("that doesn't exist"), a second door, a piano, ragged curtains, a visible sink basin | I (every piece traces to a photo) |
| 10 | **Traversal that works for one route only**: the stairs (could not walk past; fell through a step; handrails in front of him underneath), the first border touch not triggering a transition | J (state matrix + held keys) |
| 11 | **Forgotten parts of a brief**: stage flags, the money counter on the map, the cave mouth in the forest, net new music / enemy sounds / item sounds ("I hope you didn't forget") | K (the ledger) |
| 12 | **Loose ends**: sub-agents left running, background watches, the player's save file, usage quota burnt by seven parallel agents | L (sweep) |

## Gate K: the requirements ledger (first thing, every request)

1. Copy the user's message into the plan as **numbered atoms**, in their words (a brief of 15 asks is 15 lines). Include **every message that arrived while you were working**
   (they are queued and easy to miss: "also, the top of the seagulls is cut off", "just a few more sealions on the platforms", "and by the way, the map...").
   Re-read the whole tail of the conversation before the report for any atom you did not tick.
2. Next to each atom write **how it will be proven** (test name, shot number, measured count). An atom with no proof is not done.
3. Add the **standing checklists** that belong to this kind of work, without being asked: new stage -> `stage-design` section 0 (music, enemy sounds, item sounds, stage flag, map node, way in, `Carry`); new creature -> its sounds, every striker, spacing;
   new item -> respawn where he fell, `Carry`, every key.
4. The report answers by the same numbers; the unconfirmed readings are listed one line each, with the knob.

## Gate M: the user approves art before it is built (2026-12-21)

Any new stage, creature, item or prop set, and any redesign: run gate B, then `make art-sheet STAGE=<key>`, give the user the file's full path and **wait for their OK** before writing anything that depends on the art (`stage-design`, "Art first"). `make checks` must also pass: it catches what gate B's eye misses (a part detached by one row, a snowball going through a new creature).

## Gate B: the design loop (any sprite, creature, scene, room piece, backdrop; "wow", "AAA", "no slop" demand the same loop, only with more rounds)

The user's refusals were about **silhouette and concept**, not polish. So:
1. **Collect references first.** If the user attached images, open each and write one line per image: what it is good for ("best one despite the angle", "great details, wrong colour"). If none, name the real-world animal/object and write its **five defining features** (a sea lion: long neck held up, propped on stiff front flippers, blunt whiskered muzzle, small ear flaps, hind flippers behind; a Stearman biplane: round radial engine, two wings joined by struts and wires, open cockpits, a tall tail, side view facing right). The painter must show all five at game scale.
2. **Keep what the user praised, replace what they refused.** "Revamp" keeps the concept; "from the ground up" changes the silhouette; praised parts (the bat's ears in the roof) are frozen.
3. **Draw -> look at game scale (1x, then 3x) -> compare in ONE sheet** with the approved neighbour (the forest penguin, the approved bat, the previous version) and every state/pose (asleep, waking, walking, attack, hurt, frozen, the worst angle of a turn). Write down three honest defects of what you see, fix them, look again. **At least two such rounds before the user sees it**, three when the brief says wow. Only show it when you have checked for the exact reading the user would object to ("a wolf", "a blob", "a vampire head").
4. **The defect list to run it against** (each was a real refusal): reads as a different animal; T-rex arms; skeleton legs; legs built differently from the standing pose; a flat single-tone shape; none of the forest's eye language (red eyes, scowling brow); a box or halo round a state instead of changing the thing itself; a ragged end where a clean one was wanted (curtains, cut cabinet runs); a basin or interior you can see into when it should not show; gaps between things that should touch; a thing that exists in neither the photo nor the brief.
5. **Fix the size against the thing it meets before drawing, as a named ratio** (2026-12-11, the birds were "way too big relative to the plane" after two size rounds): write "largest bird <= 1/3 of the plane's length, smallest about a wing's width of it" in the plan, put it in the knobs (`BIRD_SIZE_MIN/MAX`), and check it in the first sheet that shows the creature *beside the plane at game scale*. A creature that is a hazard to the player is smaller than looks impressive on its own sheet.
6. **Finish a per-pixel creature in the first pass, not after the user says "flat"** (the birds got "unfinished", then "flat", two rounds): build the tone ramp, the lit/shadow sides, a rim light and the contrasting parts (wings darker than the body) *first*, then the details (eye glint, nostril, brow, ruff, feather quills and tips, barred tail, feathered thigh, toes) before the first look. Each part must carry at least three tones at 3x.
7. **Say in the report which one or two pieces you are least sure of**, and what each was matched against. The user prefers an honest "the gull is the weakest" to "looks great".

## Gate A: the style match sheet (any new stage, theme, backdrop, tile or creature)

Before reporting, make one shot with the **Frozen Forest asset beside the new asset** for every kind that has a forest equivalent (tree, cloud, mountain, ground tile, snow, goal, penguin-versus-new-creature). Ask for each: same outline weight, same number of tones, same light direction, same level of detail? If the new thing was **not** built by calling the forest's painter (`tree_paint`, `backdrop_parts.c`, the cloud painter, `draw_worm_segment`...), you need a stated reason. See `art-style-consistency`.

## Gate C: nothing is cut off (every painter that draws into a box)

Three reports in one afternoon (sealion breaching, sealion waking, gull) had one cause: **the painter's box (`*_REACH`, a sprite size, a frozen box) was smaller than the farthest pixel of some pose**. The check is mechanical, so do it mechanically:
- Compute the **extreme extent of every pose** (wing straight up, head thrown back mid-breach, the tilt that swings it sideways, the outline, glow and splash), size the box to it plus 2 px, and write the number in a named constant with the reason (`GULL_REACH`).
- Add a **border test**: render every state x every pose phase x both facings into a canvas larger than the box and assert that **no painted pixel lies on or beyond the box edge**. A new pose or creature joins that table (a shot scene in `tools/render_shots.c` plus the assertion).
- Look at the whole animation as a strip, not a still: the breach arc, the wake, the dive, the thaw.
- Cull margins (`sx < -REACH`) and the frozen/hit overlay use the same constant.

## Gate D: when the user states a rule for one thing, it is a rule for the class

Words like "the rule for EVERY item", "same as the snowmen", "like every other enemy", "all of Shift, Ctrl and Alt", "no snow in the house" are **class rules**. On the first one:
1. Grep the siblings: every item he can hold (cane, boomerang, lantern, sword), every creature (penguin, worm, bat, burrower, snowman, gull, sealion), every striker (fist, boomerang, fireball, sword, somersault), every place (house, cave, lake, forest, endless run, map).
2. Apply it to all, with one test per sibling (a table), and record it in the "Standing class rules" list of `stage-design` and in CLAUDE.md so the **next** sibling inherits it.
3. Say in the report which siblings you changed.

## Gate E: the frozen list (redesigns and fixes)

A redesign or fix changes **only the named aspect**. Before editing, write what must not move: **size and hitbox, spawn counts, speed, sounds, position, every knob the user already approved**. After: diff those numbers (sprite w/h, `*_SCALE`, counts over 40 seeds, `git diff` of `tuning.h`) and state "unchanged: ...". The redesigned gull came out too big and the user had to say "the same size as before". A bigger picture box for Gate C is not a bigger creature.

## Gate F: measure every percentage and every rule with edges

- "X% of the ground", "20% of the patches", "+50% at the end", "double the enemies": decide what the percentage is **of** (ground columns? patches? rocks? per level?), write that reading in the plan, then **measure the realised value over 40 seeds x 3 difficulties and quote it** (the ice was "measured 49-54%"). When the user then corrects one number ("down to 10%") change only that knob.
- "And in addition" means two independent knobs, each measured. "At least N" is a clamped constant with a test on every instance. A ramp keeps the base exactly and has its own multiplier; each edge (start, end, next level, exclusions) has a test.
- A **hazard that hurts the player** (birds that throw the plane) is measured with two bots before the report: one that does nothing (an idle plane was hit ~23 times a sky when every "toward" bird attacked) and a naive dodger, and the numbers are quoted. Tune with a rolled trait (`aggressive`, 40%) rather than by shrinking everything; assert idle is bounded and dodger < idle in a test. "Touching it hurts" and "noticing it" are separate rules; state both.
- **Every envelope, scale and easing is sampled at its end points** (`u = 0` and `u = 1`) and asserted finite: `powf(sinf(pi*u), k)` went NaN at `u = 1` because `sinf(pi)` is slightly negative (the witch's scale vanished). Clamp with `fmaxf(.., 0)` and test.
- A pool sized for the old count fills up (`MAX_SEALIONS`, `MAX_THIN_PATCHES` did, twice): raise the cap with the knob and test that the thickest seed does not reach it.

## Gate G: reachability (anything he must stand on or cross)

Every platform, stone or stair the generator places must be reachable **from a lower one he can already reach**, with his real jump numbers (`PLAYER_JUMP_HEIGHT` 50.4 px; in tile multiples: 1 = a hop, 2 = a jump, 3 = barely). The bot test proves a level can be *finished*; add an assertion that **every floating thing is reachable** (the lake's high stones were not). Hazards keep a window to cross; breakables are never the only way; a gap he jumps is >= 2 columns, a stone he lands on is >= 2 wide.

## Gate H: compactness (rooms, runs, the map)

The user counts walking and bare wall as defects. Starting numbers that were accepted after the cuts: the scene ends **<= ~20-25 px past the last door, switch or cabinet**; the rest of the room starts **~50 px after the door** (not 150); neighbouring pieces are **<= ~16 px apart** unless the photo shows a gap; the upper staircase ended at 20 columns (320 px) after three "closer" requests, the kitchen at 41, the staircase at 38. Walk the room with the bot and time entry to exit: any stretch that is only bare wall gets tightened before showing. The same eye applies to a level: no screen of nothing.

## Gate I: every piece traces to evidence

For a room (or any recreation from a photo or reference) the plan lists **piece -> photo/reference evidence**. A piece with no evidence is not drawn (the radiator cover, the piano, the second door). Tidy the clutter the user calls a mess, keep what makes the room. Ends of fabric, cabinet runs, handrails and walls are **clean and straight unless the photo shows otherwise**. What Bernie walks in front of is scenery; what he stands on is solid; a counter he jumps through is one-way. Say how each ambiguous phrase was read.

## Gate J: traversal and transitions, as a matrix

For stairs, ladders, one-way tiles, doors, room links and any mode that changes how he moves: write the matrix **position (floor / each step / top / past the end) x action (walk, jump, hop with the key held, duck, walk off either end) x mode flag (`on_steps`...) x direction**, and test each cell with the bot; test both routes of a fork (past the stairs AND up them). The layering follows the same matrix (handrails over him only while he is on the stairs). For every link: keys he is **already holding** when the fade starts or ends must still take effect (the first border touch "sometimes" did not trigger when keys were pressed before or during the fade), and the guard against an instant bounce back applies **only** when he arrives on the side he left by.

## Gate L: sweep before the report

- No background task, monitor or sub-agent you started is still running (list them, stop each by id; the user asked "anything running in the background?" and "kill any subagents you're no longer using").
- The user's save file (`build/.bernie-max.json`) exists and is untouched; no sandbox directories are left in the scratchpad.
- Usage budget: parallel sub-agents each run long builds; seven at once hit the 5-hour limit and three died. Prefer two or three agents on really independent rooms, have them tail their logs (a 100-line dump costs real budget), and plan to resume them (`SendMessage`).
- The install/uninstall scripts were re-checked for this update (Linux flow run, `.ps1`/macOS re-read; see CLAUDE.md) and the report says which paths were run and which were not.
- `git status`: nothing committed (unless asked), nothing stray.

## The report (short, honest, numbered)

Answer by the ledger's numbers; then **verified** (checks, coverage figures, shots looked at *by number*), **not verified** (audio, live feel), **weakest pieces**, **readings the user has not confirmed** (each with its knob), **things added that were not asked** (each removable, each in its own file).
