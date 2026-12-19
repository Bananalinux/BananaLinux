# Draft proposal for #376 — `Sound::release()` must wait for actual PCM close (ALSA EBUSY race)

## Status

Proposal only. This draft PR contains no production code. It records the verified ALSA race and an implementation/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #376 (tracking reference only; do not auto-close from this proposal)

## Root cause

`Sound::release()` waits only a fixed bounded interval (~500 ms) for the audio thread to finish, while ALSA `snd_pcm_close()` can take longer because the close path waits for the driver's playback drain tail.

When a sound is still draining and a game is launched immediately after UI feedback, the new audio open can race the still-closing PCM device and fail with `EBUSY`. The failure is timing-dependent and reproduces more easily with longer clips and quick launch transitions. This is a synchronization bug in `ui/src/sound.cpp`, not an ALSA or game problem.

## Affected files

- `ui/src/sound.cpp` / `ui/src/sound.h` — `Sound::release()`, audio thread lifecycle, close-state signaling.
- Audio call sites in `ui/src/main.cpp` and launcher paths that call `release()` before handing audio to a game, if they rely on the fixed timeout.
- `ui/tests/` audio/sound tests (extend existing sound test/`sound-reload-test` harness where available) for deterministic close-wait coverage.

## Implementation plan

1. Add an explicit closed state protected by the existing mutex/condition variable. The audio worker signals completion only after `snd_pcm_close()` and all cleanup paths have returned, including error exits.
2. Change `Sound::release()` to wait on the condition until the worker reaches closed, not until a 500 ms timer expires. Keep a warning/timeout only as a diagnostic guard; do not silently return early and allow a new PCM open while the old handle is alive.
3. Prevent new play/queue requests from being accepted while release is pending; define the state transition clearly (`open -> releasing -> closed`) so callers cannot enqueue after release starts.
4. Ensure shutdown/exit paths cannot hang if the worker is already stopped or if ALSA close blocks; bound only the diagnostic wait, preserve cleanup and join semantics, and avoid holding the mutex while blocking in ALSA calls.
5. Audit headphone/output switching and suspend paths for the same close/open race; keep the fix at the `Sound` ownership boundary rather than adding retry loops in individual callers.

## Regression tests

- Extend the headless `sound-reload-test`/audio harness with a test that makes PCM close take longer than the old 500 ms bound (fake/delayed close or a controlled long drain under a test seam): the old implementation fails the assertion that a new open does not overlap; the fixed implementation waits until the worker reports closed.
- Assert `release()` is immediate and safe when the worker is already idle/closed, and that repeated release/open cycles do not hang or leak threads.
- Cover an error path where `snd_pcm_open`/close fails: closed state must still be signaled and no stuck mutex remains.
- Existing `make test`, launcher tests, and audio build checks must pass.

## Hardware acceptance criteria

Requires RG DS and RG DS Plus hardware with speaker, headphone, and (where available) Bluetooth routes:

- Rapidly trigger UI sounds, launch a game immediately, and repeat 20+ times; no ALSA `EBUSY` in logs and audio opens cleanly each time.
- Repeat with the longest UI sound/clip and with speaker-to-headphone switch around launch; no stale handle or missing audio.
- Suspend/resume during or immediately after sound playback leaves audio working on resume and does not block teardown.
- If Bluetooth/bluez-alsa is involved, verify its route separately; do not assume the PCM close fix resolves all Bluetooth audio complaints from #376.

## Risks and dependencies

- Do not replace the race with an unbounded UI stall: if ALSA/DMA genuinely hangs, the close diagnostic must surface the fault in logs; hardware testing should measure worst-case close time.
- The Bluetooth earbud/channel and other parts of #376 need separate hardware/log evidence and are out of scope for this concrete fix.
- No open PR covers this fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). No factual errors found. `Sound::release(true)` waits at most 100 x 5 ms = 500 ms (`ui/src/sound.cpp:136-152`). One addition from #376 itself: the `EBUSY` the reporter saw was on the Bluetooth route (`bluealsa`, launching MKDS with Menu sounds on), so the hardware check must include a Bluetooth headset, not only the speaker and headphone routes.
