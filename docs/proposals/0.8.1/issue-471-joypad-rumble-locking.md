# Draft proposal for #471 — Atomic-context rumble and lock misuse in the joypad driver

## Status

Proposal only. This draft PR contains no production code, kernel driver patch, or build change. It records the verified high-severity driver defect and a fix/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #471 (tracking reference only; do not auto-close from this proposal)

## Root cause

`buildroot/board/rgds/kernel/rocknix-singleadc-joypad.c` has two locking/concurrency defects in the rumble path (unchanged between main and release):

1. **Sleeping in atomic context:** `rumble_play_effect()` is the `ff-memless` `.playback` callback and runs in atomic context with `dev->event_lock`/IRQs disabled. It takes `mutex_lock(&joypad->lock)` (around lines 982–1006). The same mutex is held by `pwm_vibrator_play_work()` (around lines 292–309) while calling `pwm_vibrator_start()`/`pwm_vibrator_stop()`, which use sleeping PWM APIs such as `pwm_apply_might_sleep`. Contention can therefore sleep in atomic context and leave the motor stuck on.
2. **ABBA deadlock on disable:** `joypad_store_rumble_enable()` (around lines 379–388) holds `joypad->lock` while calling `cancel_work_sync(&joypad->play_work)`. The queued/running work needs the same mutex to finish, so cancelling under the lock can deadlock.

The issue report’s ADC-under-lock hypothesis is not the defect here: `joypad_poll()` calls `joypad_adc_check()` outside the lock, and the lock around lines 695–697 guards polling interval state. The rumble path is the concrete source-level bug.

## Affected files

- `buildroot/board/rgds/kernel/rocknix-singleadc-joypad.c` — `rumble_play_effect()`, `pwm_vibrator_play_work()`, `joypad_store_rumble_enable()`, plus suspend/resume and boost sysfs stores that use `cancel_work_sync()`/`joypad->lock`.
- Kernel patch packaging/`buildroot/board/rgds/kernel/` if the driver is copied or patched through the build layout (follow the existing mechanism; do not fork the driver silently).
- A driver test or documented lockdep/KCSAN verification note if the project has an appropriate test location; `dmesg`/runtime validation procedure for hardware.

## Implementation plan

1. Make `rumble_play_effect()` strictly non-sleeping: remove `mutex_lock`/`mutex_unlock` from the atomic callback. Read `rumble_enabled` and input levels with `READ_ONCE` (or a dedicated spinlock/atomic snapshot if consistency requires it), compute the quantized level, store with `WRITE_ONCE`/atomic field, and call `schedule_work(&joypad->play_work)`.
2. Keep all sleeping PWM calls in `pwm_vibrator_play_work()` (process/workqueue context). Read shared state safely there; keep `joypad->lock` only for process-context state where needed, and never take it in the ff callback.
3. Fix `joypad_store_rumble_enable()`: under the lock set `rumble_enabled=false` and level zero / prevent new scheduling; **release the lock**, then call `cancel_work_sync(&joypad->play_work)` and stop the motor in process context. Handle an already-running work item and repeated disable/enable transitions.
4. Audit `joypad_suspend`/resume (`cancel_work_sync` around lines 764 and 1546) and `boost_strong`/`boost_weak` sysfs stores for the same lock/atomic pattern. Document the driver’s lock and atomic-context rules in comments.
5. Check whether ROCKNIX carries the same driver and prepare an upstream/sync follow-up; do not claim the local patch fixes other kernels.

## Regression tests

- Kernel build and checkpatch/static review of the driver patch; compile with lockdep/KCSAN if the kernel config supports them in a test build.
- If a driver/KUnit-style harness is feasible without hardware, exercise enable/disable while a work item is queued and assert no lock held across `cancel_work_sync` and no callback uses mutexes; otherwise record the static proof and hardware lockdep check.
- Existing stick calibration, input, suspend, and launcher tests must remain green.
- A stress script or manual test procedure that toggles `rumble_enabled` while an application requests/updates rumble; inspect dmesg for sleeping-in-atomic or lockdep reports.

## Hardware acceptance criteria

Requires RG DS Plus hardware (rumble motor fitted) with a port/game that triggers SDL rumble while input polling is active:

- Trigger rumble at launch, during play, and at close; the motor starts and stops reliably, never remains stuck on, and input remains responsive.
- Toggle `rumble_enabled` via sysfs while rumble is active and while scheduling is continuous; no deadlock/hang and no “sleeping function called from invalid context” or lockdep splat in `dmesg`.
- Suspend/resume while rumble has been active; motor is off during suspend and behaves correctly after resume.
- Repeat enough cycles to cover queued/running work cancellation; no crash or unkillable process.
- Original RG DS behavior is unchanged where the driver is shared; note which model has rumble and verify on the fitted hardware.

## Risks and dependencies

- Driver locking changes are high severity; obtain independent kernel review before merging.
- The exact driver location/build integration must be confirmed so the patch is not lost by a later kernel refresh.
- No open PR covers this fix.
