# Draft proposal for #551 — Correct colour on both DS screens while BananaDS owns the displays

## Status

Proposal only. This draft PR contains no production code or BananaDS change. It records the verified display-architecture limitation and a coordinated fix plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #551 (tracking reference only; do not auto-close from this proposal)

## Root cause

RK3566/RK3568 VOP2 exposes one usable `GAMMA_LUT` CRTC property at a time.

- `ui/src/kms.cpp::applyColors()` applies the hardware colour table to one CRTC and records `softScreen` so banana-ui’s `Display::present()` software-maps the other panel. That works only for frames banana-ui itself presents.
- When a DS game starts, `ui/src/main.cpp` calls `disp.close()` so BananaDS owns both panels.
- BananaDS then presents both screens directly, with no software colour correction on the second panel. Because VOP2 cannot give both CRTCs hardware gamma LUTs concurrently, only the top panel receives the colour correction.
- In-app help at `ui/src/settings.cpp` (around line 3217) documents this limitation: “A game that draws on both screens (the DS) shows only the top one corrected.”

This is a verified cross-component architecture defect; BananaOS alone cannot fix it without BananaDS cooperation.

## Affected files

- `ui/src/kms.cpp`, `ui/src/kms.h` — colour/CRTC ownership contract and cleanup/restore.
- `ui/src/colors.cpp`, `ui/src/colors.h` — `ColorTable` and shared mapping logic.
- `ui/src/main.cpp` — `disp.close()` handoff and settings passing.
- `ui/src/settings.cpp` — help/behavior text once both screens are supported; also verify settings values are persisted/readable by BananaDS.
- External BananaDS source pinned by `buildroot/package/bananads/bananads.mk` (and Banana's local patches in `buildroot/patches/bananads/`, five today, which could carry the change before an upstream merge). SuperDrastic (`run-drastic`, pinned in `superdrastic.mk`) also draws on both panels and comes from the same repository at another commit; it needs the same treatment or a stated reason it doesn't — KMS frontend, frame copying/scanout, gamma LUT lifecycle, software correction, and tests; bump the pin after upstream merge.
- `docs/` or settings help only if the limitation remains for some modes.

## Implementation plan

1. Define an explicit contract between banana-ui and BananaDS for screen colour correction: preferably a documented config file (such as the existing per-screen `screen-colors.conf`/settings) or a simple runtime IPC, including per-panel ColorTable data and a revision/version indicator. BananaDS must read the same resolved values as banana-ui, including `screen-colors` off/neutral and both panels’ distinct settings.
2. In BananaDS’s KMS frontend, when both screens require correction, keep the single hardware gamma LUT on the top CRTC and apply the bottom screen’s `ColorTable` in software while copying/rendering scanout frames. If top/bottom assignment can change, apply the rule deterministically (hardware on one CRTC, software on the other) and document it.
3. Handle lifecycle symmetrically: set/clear gamma LUTs on modeset, CRTC enable/disable, swap requests, exit back to banana-ui, suspend/resume, and error paths so no stale LUT or double correction remains. Banana-ui’s `applyColors()` must not assume the other panel is software-corrected while BananaDS owns it.
4. Share or port `ColorTable` mapping logic to avoid diverging colour transforms; verify performance of the software pass on the RK3568 at 60 fps (especially when only the bottom screen needs mapping).
5. Update the in-app help text only after the feature is supported and hardware-verified; keep the documented limitation while a mode remains unsupported.

## Regression tests

- Extend `ui/tests/colors-test.cpp` (it exists) for the shared `ColorTable` mapping and both-screen colour calculations (normal, neutral/off, distinct top/bottom settings) with fixed expected values.
- BananaDS frontend tests where feasible for frame-copy software correction (pixel-exact fixture) and gamma LUT set/clear on lifecycle transitions; build both BananaOS and BananaDS in CI.
- A contract test/fixture that a settings change invalidates/reloads BananaDS correction without restarting the game where supported, and that cleanup restores banana-ui ownership.
- Existing colour-correction tests/`make test` and launcher tests pass; no performance regression in headless frame path.

## Hardware acceptance criteria

Requires RG DS and RG DS Plus hardware (test both panels and both models if possible):

- In a DS game where both screens show content, set distinct corrections for top and bottom (or a correction that visibly changes the bottom without changing the top); both screens show the expected correction.
- Test settings: correction off, top only, bottom only, both screens with distinct values, and neutral; verify no double correction (e.g. a known test pattern retains correct hue/saturation) and no stale correction after exit/relaunch.
- Verify 60 fps/no dropped frames with software bottom-screen correction on heavy DS games; check CPU/GPU usage stays acceptable.
- Suspend/resume and game exit/restart leave both CRTCs clean and banana-ui colours restored; run the in-app help path and confirm it matches actual behavior.

## Risks and dependencies

- Requires coordinated PR in the BananaDS repository and a BananaOS pin bump; this draft does not implement it.
- VOP2 exposes only one gamma LUT; software correction adds per-frame work on the bottom panel and must be benchmarked.
- Avoid colour-correction ownership races during `disp.close()`/reopen and during fast game switching.
- No open PR covers this fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: DS games also run in SuperDrastic (the default `nds_emulator`), which draws on both panels; `buildroot/patches/bananads/` is a second place the change can go; colour tests extend the existing `ui/tests/colors-test.cpp`. How BananaDS renders, and whether its GPU shader pass (`run-bananads:33`) is a cheaper place for the bottom correction, could not be checked here.
