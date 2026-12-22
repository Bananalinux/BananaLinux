# Calibrate the built-in sticks

This is for the built-in sticks on RG DS and RG DS Plus. It does not change external gamepads. RG DS has two sticks; RG DS Plus has one. Automatic calibration is still the default.

1. Open **Settings → System → Stick calibration**.
2. Choose **Center and range**. Leave the requested sticks at rest while their centre is captured, then move them through their full range and press A to review. **Fine-tune directions** is optional; it samples eight directions independently.
3. Use the live preview to check neutral and travel. Adjust the deadzone with Left/Right (or L/R) if needed, then select **Save and apply** and confirm. B cancels without writing.
4. Choose **Restore automatic calibration** and confirm to reset the built-in sticks.

## What survives a restart

The helper verifies the profile in the driver before atomically persisting it to `/data/banana/gamepad-calibration-physical.conf` on the writable data partition. The profile records its format and board. It does not reuse coordinates from the older fork's differently-referenced format. At boot, after the data partition is available, the helper reapplies a valid profile. No file means automatic calibration. An invalid file or unavailable persistent storage does not stop boot.

## Why it applies to emulators

The analogue correction runs in the native built-in joypad driver **before** it reports evdev `ABS_*` events. Apps that consume that device, directly or through SDL, receive the same corrected values. This does not create a virtual controller and does not replace or rewrite control maps. Existing board rules and emulator-specific deadzones, axis selections and controller modes still apply. An emulator or controller path that does not consume those axes cannot gain analog support from this change alone.

## Hardware check

On each board, save a non-default profile, restart, and verify the same values reappear in the calibration screen. Check neutral, each endpoint, and booting with a stick held then releasing it. Confirm a launch using the built-in joypad still sees the corrected axes and a previously supported uncalibrated external gamepad is unaffected. RG DS Plus must never prompt for or publish a calibrated right stick. Reset and verify that automatic calibration returns.
