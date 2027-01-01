# Draft proposal for #339 — RK817 charger driver does not notify battery capacity changes

## Status

Proposal only. This draft PR contains no production code, kernel patch, or device-tree change. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #339 (tracking reference only; do not auto-close from this proposal)

## Root cause

The RK817 charger driver's polling monitor (`rk817_charging_monitor()` in `drivers/power/supply/rk817_charger.c`) updates capacity/display state every ~8 seconds but does not call `power_supply_changed()` when the reported capacity (and/or charging status) changes.

Consequences:

- `bananad` and the UI rely on coarse independent polling (bananad’s battery poll is about 60 seconds), so the displayed percentage and low-battery reactions lag behind the gauge.
- LED low-battery policy is evaluated when `leds_update()` runs; without a charger uevent the red threshold can be missed between coarse polls. The threshold logic itself is correct; the notification path is the defect.

This is a verified kernel-driver integration bug, not a UI threshold bug.

## Affected files

- New kernel patch in `buildroot/board/rgds/linux-patches/` (for example `2-linux-0031-power-supply-rk817-notify-on-capacity-change.patch`; reserve the actual number at integration).
- `drivers/power/supply/rk817_charger.c` (patched upstream source) — state tracking and `power_supply_changed()` calls.
- `system/bananad/bananad.c` / `system/bananad/` — verify the `power_supply` uevent path calls `leds_update()` and UI refresh promptly; make no change unless the audit shows a missing handler path.
- `ui/src/main.cpp` or settings/battery display code only if the uevent consumer is missing; `leds_update()` remains the single threshold policy.

## Implementation plan

1. Add cached previous capacity and charging/status fields to the charger state (or a small per-device state block) in `rk817_charger.c`.
2. In `rk817_charging_monitor()`, after property refresh, compare new capacity/status with the cached values. Call `power_supply_changed(charger->bat_ps)` when battery capacity changed, and notify the charger supply as appropriate when charge status changed. Do not emit an event on every 8-second poll when nothing changed.
3. Preserve existing IRQ/ISR notifications and suspend/resume re-read behavior; ensure no notification is sent before the power_supply device is registered.
4. Verify `bananad`'s uevent reader handles `power_supply` events without blocking or queue spam, and confirm the LED update path runs from that event rather than only on the coarse timer.
5. Keep the patch minimal and upstream-style; include a commit message explaining capacity-change notification and event suppression.

## Regression tests

- Kernel build with the complete RK3568 patch series; checkpatch/static review for atomic/locking rules and no event storm.
- If a driver test harness is available, model a capacity change and assert exactly one notification per changed value and none for unchanged polls; otherwise use a documented dmesg/uevent measurement test on hardware.
- Run existing `bananad`/LED tests and shell/CI checks.
- Confirm LED threshold policy remains unchanged by unit/static inspection (threshold inputs unchanged; only update trigger changes).

## Hardware acceptance criteria

Requires a physical RG DS Plus (and original RG DS if its charger/LED path is in scope):

- Over a battery discharge across at least one 20% span, the displayed percentage and `/sys/class/power_supply` uevents update within the ~8-second monitor interval rather than waiting for the coarse poll.
- When capacity crosses the red LED threshold, the LED changes promptly after the monitor tick without waiting for the 60-second bananad poll.
- Charging status transitions notify correctly and do not produce repeated uevents while capacity is stable.
- Suspend/resume, charging cable insert/remove, and low-battery shutdown still behave correctly; no `bananad` log spam or battery flicker.

## Risks and open questions

- Polling every 8 seconds is still slower than the gauge hardware; this proposal fixes notification latency, not the gauge sampling rate.
- Determine whether the reporter’s model is RG DS or RG DS Plus before claiming model-specific hardware validation.
- Do not duplicate #295 (charging/off-state hardware investigation) or #369 (charger ghost image).

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). No factual errors found. Checked: bananad's battery poll is 60 s (`bananad.c:2653`); it already reads `power_supply` uevents (`bananad.c:16`) and calls `leds_update()`; no local patch in `buildroot/board/rgds/linux-patches` adds `power_supply_changed()` to the RK817 monitor. Note the RK817 patches live in the `5-mainline-rockchip-0xx-power-supply-rk817-*` series, which is where a new RK817 patch belongs, rather than `2-linux-0031`.
