---
name: docs-and-memory
description: Keep README.md, CLAUDE.md, the skills and the project memory files in sync with the code, and follow the commit policy. Use at the end of every feature/tweak/restructure, and when the user states a decision, correction or new rule.
---

# Docs and memory upkeep

## README.md

Long-form truth of the game. After a change update, as applicable: **Controls** table; **Levels** / **Mechanics** text and numbers;
the feature's own section (Candy canes, Golden boomerang, Swapping items, Pine trees, Floating presents, Gold coins, Evil penguins,
start menu, Bernie's animation, Sound table + soundtrack); **Layout** (module directories → files; keep it in sync with
`include/<module>/` and `src/<module>/`); Build & run commands; "Suggested next steps" if stale.
Describe the **rule** and the **knob name**, not the code. Remove text for superseded behaviour.

## CLAUDE.md and skills (`.claude/skills/*/SKILL.md`)

- When the user gives a **new standing preference or corrects a mistake**, add it to CLAUDE.md "How the user works" or the "Mistakes made
  before" table (one line: what went wrong → rule) and to the relevant skill.
- When files or modules move/appear, update the CLAUDE.md "Source layout" table, every skill's "Where it goes" table, README Layout,
  and the Makefile header comment in the same change.
- Skills describe *procedure and judgement*; keep numbers that are already in code to those the user decided.

When a file or module is added: README Layout, the CLAUDE.md tables, **and the test that covers it** (`make coverage` fails on
a file nothing runs: "NOT MEASURED"). Every change carries 100% coverage of the code it adds or touches (user's order, 2026-12-07). The coverage rule itself (CLAUDE.md "Code coverage", skill `code-quality`) is the user's,
never to be weakened; do not describe a shortfall as acceptable in any document.

## Project memory (`~/.claude/projects/-home-luiz-code-bernie-max/memory/`)

Files: `project-bernie-max-vision.md` (design decisions by date, judgement calls, corrections), `project-bernie-max-audio.md`,
`project-bernie-max-boomerang.md`, index `MEMORY.md` (one line each: `- [Title](file.md) — hook`; never put content in the index).
Each memory has frontmatter (`name`, `description`, `metadata.type`). Record: the **user's decisions and corrections** (with
dates), what was verified vs unheard/unseen, **judgement calls the user has not confirmed**, and tuning knobs. Don't record code
structure that the repo already shows. Update rather than duplicate; mark superseded entries as superseded or delete them if wrong.

## Commit policy

- **Never commit unless the user asks.** `build/` is git-ignored (an old commit had tracked it; the user hit a stale `.git/index.lock`
  once: check that no git process runs before removing a lock).
- If asked to commit: stage intentionally, split the restructure/rename commit from feature commits when practical (`git mv` keeps
  history), one-line imperative-ish messages like the existing history ("adding coins.", "adding menus."), and end with the
  attribution line the session's system reminder prescribes.
- Don't commit secrets or scratch files (the user's reference drafts, such as the standalone menu HTML, are theirs, not part of the repo).

## End-of-task report (what the user reads)

Plain and short: what changed and which knobs; what was verified (checks, SAN, coverage figures, shots; list every `cov-exempt`
as a deviation) and what was not (audio, live play);
judgement calls to confirm; nothing about process.

## The user's own files and the session's loose ends (2026-12-09)

- The save file `.bernie-max.json` (progress, money, map flag) is the **user's data**: never delete, overwrite or "reset" it, and never let a test or `make clean` do so. If it is lost, recreate it
  exactly as the user describes (e.g. "arrived at the caverns with 250 coins": `last_stage` the stage, `cleared` the stages before it, `money` 250) and say so.
- At the end of a session the user asks for a **recap and a skills audit**: list what was done by the user's own requests (in order), find the skills that say something now untrue (grep the old
  names: Fire Ring, single stones, presents in fields, first-play house), update them, and add a skill only for a repeatable job (`stage-design`). Update the CLAUDE.md skills index and the
  "Mistakes made before" table with one line per lesson.

## The skills audit after a session (the user asks for it: "recap... check if skills need updating", 2026-12-08, 2026-12-10, 2026-12-10)

1. List the user's messages **including the ones typed mid-turn** (the transcript's queued messages) and group them by *class of defect*, not by topic.
2. For each class ask: which gate would have caught it before the user saw it? Put the gate in `first-try-quality` (cross-cutting) and the specific rule in the owning skill; add one line to CLAUDE.md "Mistakes made before".
3. A user-stated rule for one thing becomes a class rule (`first-try-quality` D): record it in `stage-design` "Standing class rules" and CLAUDE.md.
4. Grep the skills for statements that are now untrue (old names, superseded rules) and replace them.
5. Save a `feedback-*` memory for any new working preference, with **Why** and **How to apply**.
