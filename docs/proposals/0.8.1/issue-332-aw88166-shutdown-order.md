# Draft proposal for #332 — AW88166 stop latency and shutdown filesystem ordering

## Status

Proposal only. This draft PR contains no production code or kernel patch. It records the remaining verified source-level defects after the 0.8.0 fixes. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #332 (tracking reference only; do not auto-close from this proposal)

## Scope and classification

This proposal covers the two remaining concrete parts of #332:

1. **Audio stop latency:** the AW88166 amplifier stop path can trigger a DSP reload/POST_PMD after the clock is stopped, producing a long close path.
2. **Shutdown filesystem warnings:** the read-only rootfs shutdown path unmounts `/data` but not `/run/sd2`, leaving the second-card filesystem mounted when shutdown continues.

Sections already fixed on 0.8.0 must not be redone: the clock-before-start issue is covered by merged PR #272 / `9ea20444` (`2-linux-0029`), and the off-state drain section belongs to OPEN PR #295. A local commit `00b5af25` was noted in investigation notes as touching the shutdown path but is not on `origin/main` or `release/0.8.0`; its contents must be reviewed before integrating.

## Root cause

- **AW88166 stop latency:** the stop sequence can run `POST_PMD` after the clock has been stopped, forcing a full DSP reload on the next start; two amplifiers can be stopped serially, multiplying the delay. The fix must schedule the stop transition before clock removal and make it idempotent.
- **Shutdown ordering:** `rcK` only unmounts `/data`. The optional second SD card mounted at `/run/sd2` is not unmounted, so FAT/exFAT or overlay state can produce ext4/FAT warnings or unclean state at shutdown. The unmount order must remove the second card before `/data`, with error handling that does not hang poweroff.

## Affected files

- `buildroot/board/rgds/linux-patches/` — AW88166 codec patch (new patch number after the existing `2-linux-0030`, which follows `2-linux-0029`; coordinate with the current patch series).
- `system/rootfs/` shutdown/init scripts (locate the actual `rcK`/shutdown implementation on the audited baseline; likely `system/rootfs/etc/init.d/` and related helpers).
- `system/rootfs/usr/libexec/banana/` or the banana shutdown helper if the unmount path lives there.
- `system/tests/` shutdown/launcher tests covering unmount order and repeated poweroff/sleep transitions.
- Reconcile or supersede local commit `00b5af25` after reviewing its patch; do not create a second divergent shutdown convention. (It is on no branch of `Bananalinux/BananaLinux` as of Dec 19, so only its author's machine has it.)
- `system/rootfs/usr/libexec/banana/sd2` — mounts and unmounts the second card (`sd2 scan`); the shutdown path should reuse it rather than add a second unmount convention.

## Implementation plan

1. Inspect the exact AW88166 driver stop/start state machine and the current `2-linux-0029` patch; move the DSP stop trigger before clock stop, avoid issuing a second `POST_PMD` after stop completion, and keep the driver usable across repeated open/close cycles.
2. Identify all shutdown and poweroff entry points (including battery-guard poweroff, update/restart paths, and suspend-to-poweroff). Add second-card unmount `/run/sd2` before `/data`, ignore already-unmounted state, and add bounded logging/error handling.
3. Ensure the shutdown sequence does not block indefinitely on a busy second card; if unmount fails, log the reason and continue the shutdown contract consistently with existing `/data` behavior.
4. Measure `snd_pcm_close()` latency before and after the codec change on hardware; keep the change minimal rather than hiding the latency behind a wakeup/retry.

## Regression tests

- Kernel build with the patch series applied; checkpatch/static review for the codec patch.
- Shutdown test fixture (shell, POSIX `/bin/sh`) that verifies `/run/sd2` is unmounted before `/data` on each handled restart/poweroff path and that missing `/run/sd2` is a no-op.
- Repeated suspend/resume and audio open/close headless or launcher tests where available; verify no new error in logs.
- Existing `system/tests` and CI shell checks must pass.

## Hardware acceptance criteria

Requires RG DS Plus hardware (both audio amplifiers) and ideally the second SD slot populated:

- Launch and exit several audio-producing games/apps repeatedly; no `pa stop check fail` or DSP reload errors and a perceptibly reduced stop/close delay (record measured close latency, not just a subjective claim).
- Both speaker and headphone routes still start cleanly after repeated stops, and there is no click/pop or stuck amp state.
- Shut down from menu, battery-guard path, sleep/poweroff path, and update restart path with a second SD card mounted; logs show `/run/sd2` unmounted before `/data` and no kernel/filesystem warnings from the second card.
- Re-run suspend/resume 3+ times and confirm the audio path and second card still work.

## Dependencies and risks

- The codec and shutdown fixes are independent; if split into two PRs, keep the original issue references separate and avoid duplicating #295.
- Confirm whether the second card is normally mounted at `/run/sd2` on both models and whether the platform shutdown helper also handles exFAT; test with a card actually mounted.
- Kernel patch ordering/numbering can collide with other pending patches; reserve the next number only at integration time.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: `rcK` (`system/rootfs/etc/init.d/rcK:75`) unmounts only `/data`, as stated. The second card's own helper, `usr/libexec/banana/sd2`, is now listed, and the next free patch number follows `2-linux-0030`, not `0029`.
