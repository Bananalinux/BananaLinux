# Draft proposal for #79 — High sleep power use (original RG DS)

## Status

Proposal only. This draft PR intentionally contains no production code, DTS change, or kernel patch. It records the verified gap, the hardware gate, and an implementation/test plan for 0.8.1. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #79 (tracking reference only; do not auto-close from this proposal)

## Evidence and classification

- **Partially fixed / hardware-gated.** The RG DS Plus sleep fix `45dc805d` is in both `origin/main` and `origin/release/0.8.0`.
- The non-Plus RG DS device tree does not contain those suspend changes. The Plus fix cannot be assumed safe or sufficient for the original RG DS: the models differ in fitted peripherals and board wiring, and no original RG DS is available on the development host.
- The issue does not establish which model/firmware the reporter used, and no 0.8.0 sleep-current measurement for the original RG DS is recorded.
- Existing open PR #295 addresses charging/off-state drain behavior, not the non-Plus suspend configuration.

## Verified root-cause gap

The verified gap is a **board-support parity gap**, not a proven single register fix: the RG DS Plus suspend path was tuned and validated in `45dc805d`, while the original RG DS DTS still uses the older suspend configuration. The actual largest wake/power consumer on the non-Plus board must be identified by measurement before copying any Plus power-rail or pin-state changes.

## Affected files (expected)

- `buildroot/board/rgds/dts/rk3568-anbernic-rg-ds.dts` (only after board-level evidence)
- `buildroot/board/rgds/linux-patches/` (only if a kernel suspend/quirk change is proven necessary)
- `docs/` or investigation notes recording measured sleep current and enabled wake sources (if the project chooses to keep the evidence in-tree)
- No change to the RG DS Plus DTS unless a shared bug is proven and regression-tested.

## Implementation plan

1. Ask the reporter for handheld model, BananaOS version/build ID, accessories, how sleep was entered, and sleep duration; confirm whether this is the original RG DS or RG DS Plus.
2. On RG DS Plus 0.8.0, confirm the shipped Plus fix with a baseline measurement so the test method is trustworthy.
3. On an original RG DS with a known-good 0.8.0 image, measure deep-sleep current over a fixed window and collect wake-source counters / PMIC, WiFi, SD, audio, display, and lid state before and after suspend. Compare against the Plus configuration and the non-Plus DTS.
4. Attribute the drain to a specific rail/peripheral/wake source from measurements. Only then prepare the smallest DTS/kernel change supported by that evidence; do not blindly copy Plus rail or pin settings.
5. Re-measure the same window, verify repeated suspend/resume, and document the measured current and remaining hardware limits.

## Regression tests

- DTS/kernel build checks for all RK3568 DTS targets after any DTS or patch edit.
- Existing suspend/lid tests must pass: `system/bananad/tests/sleep-test.sh` (CI's "Sleep" step, as root) and `make test`.
- A repeatable measurement script or documented procedure must record current, duration, image build ID, and wake counters; the procedure must not report a pass from a short sample alone.
- Static review must confirm no Plus-only board change is carried into the non-Plus DTS without board evidence.

## Hardware acceptance criteria

Requires an **original RG DS** (not RG DS Plus) with a bench power measurement or a verified battery-drain method:

- Deep sleep over a meaningful soak window shows drain materially below the baseline and consistent with the project's target; record the measured value rather than claiming a percentage improvement without data.
- At least 3 suspend/resume cycles, including lid close/open, leave display, WiFi, audio, SD card, RTC, and input working.
- No kernel warnings, lost filesystem state, or failed suspend retries in the device log.
- RG DS Plus 0.8.0 sleep behavior remains unchanged in a regression check.

## Dependencies and open questions

- Blocked on original RG DS hardware and a reporter/model clarification.
- If the drain is off-state/charger leakage rather than suspend, route the relevant part to #295 instead.
- Risk: copying Plus DTS values could disable a fitted peripheral or regulator on the non-Plus board; measurement is mandatory.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document:

- `45dc805d` has three parts, and only one is Plus-only. The kernel side, `2-linux-1020-soc-rockchip-rk3568-bl31-suspend-mode.patch` (the `rk3568_pm_config` driver that passes the sleep and wake-up config to BL31), is built into the one kernel both handhelds use, and the joypad's amux deselect in `joypad_suspend()` is shared driver code. What the original RG DS lacks is the device-tree side: the `rockchip_suspend` node, `&pmic_pins` on `&rk817` and the regulator suspend states in `rk3568-anbernic-rg-ds-plus.dts`. The likely change is therefore DTS-only, still gated on measurement as above.
- The sleep test is `system/bananad/tests/sleep-test.sh`, not under `system/tests`.
