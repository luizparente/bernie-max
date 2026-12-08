---
name: agent-sandboxes
description: How to split work across parallel sub-agents on this project without clobbering the main tree or each other: sandbox copies, the brief, the merge, and what to verify after. Use whenever the user says to delegate to sub-agents, "one agent for each of these", or several independent fixes are requested at once.
---

# Parallel agents on Bernie Max

The user asks for it explicitly ("spin up sub-agents in parallel", "delegate each of the above to a sub-agent, then I'll test again"). Do not spawn agents otherwise.

1. **Prepare the infrastructure first, alone.** Anything two agents would both need (a new layer, a min-width rule, the accessor shape of room data) goes into the main tree *before* spawning, with its tests passing; otherwise agents invent incompatible versions. Say in the brief what is shared and must not be edited.
2. **One sandbox per agent**: `tar --exclude='./build*' --exclude=./.git -cf - . | tar -xf - -C $SCRATCH/wtN/base` then `cp -r base <name>` for each. Agents work only in their copy, never in the main tree or `base`, never commit, never edit README/CLAUDE.md/skills/memory (they put docs notes in the report). Keep a `BRIEF.md` in the scratchpad (rules, definition of done, report format) and give each agent its own task text with the user's words *verbatim* plus how to read ambiguities.
3. **Disk**: the scratchpad is a quota'd tmpfs; delete old sandboxes (`wt*`, `build*` inside them) when a round is merged; agents run `make -j4` only; one full gate (`make`) per agent at the end.
4. **Merge by explicit file list, never by a blanket script.** For each agent: files differing from `base` *restricted to the files that agent was told to touch* (its room's pattern + the shared files it declared). A "copy everything that differs from base" script copies the *stale* versions of other agents' files from an old sandbox (this wiped other rooms' work once). When a follow-up resumes an agent, re-baseline: copy the merged state into a fresh sandbox + `base` first. Check that nothing else in main changed since `base` (`cmp`) before overwriting.
5. **After each merge**: `make test`, look at the new shots, then once at the end the full gate, both sanitizer runs (`make BUILD=build-san SAN=1 test`, `... sdltest`, then `rm -rf build-san`), old shots unchanged. Don't edit sources while a gate/sanitizer run is in flight (build steps read them later).
6. **Agents under usage limits** die with a rate-limit error: when it resets, `SendMessage` them to continue; their work is saved in the sandbox.
7. Relay reports honestly: what each changed, how an ambiguity was read, measured numbers (jump reach!), what was not verified (no live play, no audio). Tell the user which interpretations need their confirmation.
