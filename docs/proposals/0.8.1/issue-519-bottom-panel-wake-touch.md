# Draft proposal for #519 — Swallow the whole first touch gesture when waking a dimmed bottom game panel

## Status

Proposal only. This draft PR contains no production code. It records the verified input-routing defect and an implementation/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #519 (tracking reference only; do not auto-close from this proposal)

## Root cause

With `bottom_idle_mode` enabled, the bottom game-panel screen dims after the configured idle time. The touch that wakes the panel is also dispatched to the panel UI in the same input path:

- `ui/src/main.cpp` `BottomIdle::activity()` (around lines 2632–2711) currently returns `void`; `runGame()` touch handling (around lines 3585–3618) calls `bottomIdle.activity(nowMs())` and then forwards the same touch to `settingsView.gameTouch(...)`.
- `ui/src/settings_gamepanel.cpp` `Settings::gameTouch()` (around line 760) activates controls on release by matching the release against the stored down/prior `gDown` state.

Consequently a single tap both wakes the panel and activates the control underneath on `TOUCH_UP`. Consuming only `TOUCH_DOWN` is insufficient: the release must also be suppressed, or stale `down`/`gDown` state can activate the control when the finger lifts.

## Affected files

- `ui/src/main.cpp` — `BottomIdle::activity()` wake return value, `runGame()` touch dispatch and swallow state, wake handling for notifications/achievements/SIGUSR1.
- `ui/src/settings_gamepanel.cpp` / `ui/src/settings_gamepanel.h` (or equivalent game-panel input handler) — ensure the swallowed gesture leaves no pending `down`/`gDown` state that a later event can complete.
- `ui/src/settings.cpp` if touch dispatch is centralized there.
- Headless input/UI tests under `ui/tests/` (and/or a bottom-idle test seam) for deterministic coverage.
- `system/rootfs/etc/banana/settings.conf` documentation or help text only if behavior needs clarification.

## Implementation plan

1. Change `BottomIdle::activity()` to report whether the panel was dormant and this activity caused the wake (preserve existing behavior for non-touch wake sources).
2. In `runGame()` touch handling, when the waking event is `TOUCH_DOWN`, set an explicit per-gesture `swallowTouch` state before any UI dispatch; do not call `gameTouch()` for that down event. While `swallowTouch` is set, ignore `TOUCH_MOVE` and `TOUCH_UP` UI dispatch, and clear the state on `TOUCH_UP` (with a safe reset on touch cancel/focus loss so a lost up event cannot swallow future taps forever).
3. Make sure the panel UI’s down/gDown state is not updated during the swallowed gesture, so the release cannot match a stale press. Touch-up of the waking gesture must not synthesize or forward a click.
4. Preserve wake-only behavior for button/other inputs consistently, and preserve notification/achievement/SIGUSR1 wake paths and backlight-owner restoration. When the panel is already awake, input dispatch is unchanged.
5. Add logging only if existing diagnostics need it; do not introduce sleeps or frame-loop allocations in the 60 fps path.

## Regression tests

- Add a deterministic headless test with mocked idle state, backlight owner, and queued touch/button events:
  - dimmed panel + `TOUCH_DOWN`/`TOUCH_UP`: first gesture wakes and performs zero UI actions; a second tap activates the intended control exactly once.
  - dimmed panel + `TOUCH_DOWN` then delayed `TOUCH_MOVE`/`TOUCH_UP`: no activation on release.
  - already-awake panel: normal tap down/up activates once; no change to scroll/drag behavior.
  - notification/achievement/SIGUSR1 wake while dimmed still wakes without requiring a touch.
- Assert backlight owner/brightness restored and no stale `down`/`gDown` state remains after the swallowed gesture.
- Existing `ui/tests/ux.sh`, settings/game-panel tests, and CI checks pass; the old code must fail the first test (release activates stale control).

## Hardware acceptance criteria

Requires RG DS and RG DS Plus hardware (bottom-panel behavior may differ by model; test both if possible):

- In a game with the bottom panel dimmed, the first tap only wakes/restores brightness and triggers no save/load/quick-settings/button action; the second deliberate tap activates the intended control.
- Test with quick taps, a held/slightly moving finger, and a very short tap; none activate an underlying control on release.
- Wake via notification/achievement/SIGUSR1 and verify normal touch behavior resumes immediately after the wake.
- Verify the panel remains awake after waking and normal input latency/drag behavior is unchanged when the panel is already lit.

## Risks and dependencies

- A lost `TOUCH_UP` (focus/overlay transition) could leave the swallow flag stuck; the reset path must be explicit and tested.
- Do not apply wake suppression to the already-awake screen or to non-touch wake sources.
- No open PR covers this fix.
