# Draft proposal for #505 — Pokémon companion guide stuck after Gym 8 on Spanish LeafGreen

## Status

Proposal only. This draft PR contains no production code or data patch. It records the three verified blocker families and an implementation/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #505 (tracking reference only; do not auto-close from this proposal)

## Root cause

The GBA Pokémon companion guide has three related verified defects that can each leave late-game milestones stuck:

1. **Localized trainer names cannot resolve to IDs:** `ui/src/nds/guide.cpp` loads milestones with optional `trainer_ids`; otherwise it resolves `foe` using localized runtime trainer names/classes. The English guide JSONs (`system/rootfs/usr/share/banana/companions/gba-pokemon/leafgreen.json`, `firered.json`, and likely other GBA guides) omit explicit IDs for late-game rival/Elite Four/rematch milestones. On Spanish (and other localized) ROMs, displayed trainer names/classes such as “ALTO MANDO”/“CAMPEÓN” do not match the guide’s `foe`, so beaten-trainer flags never resolve.
2. **Postgame milestones with `"none"` can never complete:** `ui/src/nds/logic.cpp` `milestoneDone()` treats `doneWhen == "later"` as true only when a later milestone is done via a known rule or resolved foe. The Champion entry (`champion-rival`) uses `"later"` and the postgame entries after it use `"none"`, none with an intrinsic rule, and trailing `"none"` entries have no later completion to piggyback on. Even an English save can leave Champion/postgame milestones stuck after the League.
3. **GBA snapshot does not propagate clear/story flags:** `ui/src/gba/gen3live.cpp::toLive()` never copies `Snapshot.champion` (derived from the game-clear flag in `ui/src/pokemon.h`/`pokemon.cpp`) or relevant story flags into `nds::Live::flags`. Therefore rules such as `flag:2092` (game clear; FireRed/LeafGreen 0x82C — Emerald's is 0x864 = 2148, Ruby/Sapphire's 0x800, `ui/src/pokemon.cpp:73-75`) cannot evaluate on GBA, so the Champion milestone cannot complete through the flag rule.

## Affected files

- `ui/src/nds/logic.cpp`, `ui/src/nds/logic.h` — milestone completion semantics and later/none handling.
- `ui/src/nds/guide.cpp` — trainer/foe resolution and explicit-ID matching.
- `ui/src/gba/gen3live.cpp` — Snapshot → `nds::Live` flag conversion.
- `ui/src/pokemon.h`, `ui/src/pokemon.cpp` — snapshot champion/story flag fields if needed.
- `system/rootfs/usr/share/banana/companions/gba-pokemon/*.json` — at minimum `leafgreen.json`, `firered.json`, `emerald.json`, `ruby.json`, `sapphire.json`; audit other guides for late-game milestones with missing `trainer_ids` or trailing `"none"` rules.
- `ui/src/pokemon.cpp`/`pokemon.h` — the Snapshot has no story-flag field and the reader fetches only flags 0x800-0x87F (`pokemon.cpp:1305, 1435-1440`), so carrying story flags means changing the reader.
- Tests in `ui/tests/nds-logic-test.cpp` (later/none cases at 142-164), `ui/tests/guide-test.cpp` and `ui/tests/gba-live-test.cpp`; the validator to extend is `tools/companions/nds-validate.py` (both gba-pokemon and nds-pokemon). `system/tests` is for launchers.

## Implementation plan

1. Make trainer-id resolution the primary path for late-game milestones: add explicit `trainer_ids` to localized LeafGreen/FireRed (and other affected GBA guides) for Rival/Elite Four/Champion/rematches, preserving localized `foe` text for display. Validate IDs against the known trainer tables and document the source table/version.
2. Define and implement terminal milestone semantics in `logic.cpp`: an explicit rule (for example `flag:2092` or trainer IDs) must be able to complete Champion/postgame entries without a later milestone. Ensure trailing `"none"` entries cannot remain permanently false merely because no later milestone exists; if a milestone is genuinely optional/unknown, represent it explicitly rather than using `"none"` as a dead end. Keep `"later"` working for ordinary badge progression.
3. In `gen3live.cpp`, copy `Snapshot.champion` and the relevant story flags into `nds::Live::flags` using the same flag ID space as the guide rules. Add a small centralized conversion helper and test it with an explicit mapping so `flag:2092` evaluates correctly for LeafGreen/FireRed/Emerald as appropriate.
4. Audit all GBA companion JSON files with a validation script so late-game milestones either have explicit `trainer_ids`/rules or are intentionally display-only; do not silently mark unknown content complete.
5. Add fixture-based tests for English and Spanish LeafGreen saves/states around Gym 8, League, and Champion, and for at least one other GBA game to ensure later/none semantics are generic.

## Regression tests

- Unit tests for `milestoneDone()` covering: rule-matched milestone, later milestone chain with last entry, trailing `"none"`, and missing/unresolved foe; assert old dead-end behavior fails.
- Unit/integration test for `guide.cpp` resolving explicit `trainer_ids` with localized Spanish display strings and an English fallback.
- Unit test for `gen3live.cpp::toLive()` asserting `Snapshot.champion`/clear flag produces `flag:2092` (or exact guide flag) in `nds::Live`.
- Fixture tests for Spanish LeafGreen after 8 badges and after Champion, plus English LeafGreen, Emerald/Ruby/Sapphire; validate JSON/guide schema and trainer IDs.
- Existing companion tests and `make test` must pass; no milestones falsely complete before their rule is met.

## Hardware acceptance criteria

Requires a device (RG DS/Plus) with legitimate test saves/fixtures for the affected games:

- Load a Spanish LeafGreen save after Gym 8 with the relevant trainers defeated; the companion guide advances past the reported Rival/League milestones and shows the next objective correctly on both panels.
- After beating the Champion, Champion/postgame milestones complete and the guide does not loop on stale `"none"` entries; test English LeafGreen and at least one other GBA title (FireRed/Emerald) for regressions.
- Verify `flag:2092`/game-clear state is read from a real GBA save/snapshot and persists across closing/reopening the companion, game reset, and device suspend/resume.
- Confirm no premature completion for a new save before the required badges/trainers/champion are reached.

## Risks and open questions

- Trainer ID tables differ by game/ROM revision and localization; use verified IDs rather than guessed indices and document provenance.
- Do not mark genuinely unknown milestones complete just to make the guide advance; choose a clear display-only/unknown state if data is missing.
- No open PR covers this fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: LeafGreen's Champion is `"later"`, not `"none"`; the game-clear flag differs per game; story flags need `pokemon.cpp` changes; tests and the validator are named.

Still to settle before implementing:

- Plan step 1 cannot finish the Champion by trainer IDs: as #505 explains, the Hall of Fame script clears the champion trainer flags, so the Champion and its rematch need the game-clear flag (step 3), not IDs.
- #505's comment (Dec 18) reports Spanish Emerald on 0.8.0 stuck at Wally, and that the DS guides (Platinum, HeartGold, Black) also lack `trainer_ids`. This document is GBA-only; say whether the DS guides are in scope.
- `"none"` milestones do get the "done once a later one is" pass (`logic.cpp:309-316`); what blocks them is that a later `"none"` milestone's beaten foe doesn't count (:316) and none has a rule.
