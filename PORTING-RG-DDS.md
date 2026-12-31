# BananaOS on the Anbernic RG DDS (SM7675 “palawan”)

**SD development target, not hardware-qualified.** Build and recovery instructions are in §3–6.
Sections 1, 2 and 7 preserve the original `4323ca9d` survey and earlier device evidence. Paths,
version numbers and observations there are historical, not verification of this image.

## 1. Repository survey (commit `4323ca9d`)

BananaOS (`github.com/Bananalinux/BananaLinux`, `VERSION` 0.7.0) is a Buildroot 2026.02.3 external tree for two
Anbernic RK3568 handhelds: the RG DS (`rgds`) and RG DS Plus (`rgds-plus`), plus the combined `universal` card.

| Path | What it is |
|---|---|
| `Makefile` | `make rgds`, `rgds-plus`, `universal` (now also `rgdds`): clones Buildroot `.buildroot/`, runs `BR2_EXTERNAL=buildroot` with `output/<board>`, then Buildroot's default image target. Board defconfigs are `buildroot/configs/banana_<board>_defconfig`. |
| `buildroot/configs/` | `banana_rgds_defconfig`, `banana_rgds_plus_defconfig`, `banana_universal_defconfig` (all use external Bootlin aarch64 glibc stable toolchain, ccache, custom OHC/GregKH kernel tarball, squashfs zstd root, Banana packages). |
| `buildroot/board/rgds/` | RK3568 board: kernel patches copied from ROCKNIX (`linux-patches/`, `ROCKNIX` pin, `tools/sync-rocknix-hw.sh`), RK3568 DTS + dts-patches, with-tree drivers (`panel-generic-dsi.c`, RK3568 `rocknix-singleadc-joypad.c`, IMU), kernel config (`linux-rocknix.config` + `linux-banana.fragment` + OTG), U-Boot patches/fragment/rkbin, `genimage.cfg.in`, `extlinux.conf.in`, `post-image.sh`, `post-build.sh`. |
| `buildroot/package/` | Banana packages (`banana-ui`, `bananad`, `bananads`, `superdrastic`, `pocket-native`, `pokedaisy`, `ppsspp`, RetroArch/libs, `mesa3d-panfrost` 25.0.7, `rocknix-extra-firmware` (only RK3566 `aw88166_acf.bin`), `rocknix-extra-firmware`, `dodakvarter`, `rocknixds-store`, firmware, etc.). `external.mk` wires custom kernel patch/driver hooks, SDL2 flags, BT firmware, codec options. |
| `system/rootfs/` | Busybox init overlay: `etc/init.d/rcS` (mounts, panels-on, `/data`, `bananad`, launches `banana-ui` via `banana-ui-session`), `rcK`, `usr/libexec/banana/*` launchers/tools (`firstboot`, `boot-guard`, `update`, `panel-tune`, `one-panel`, `wifi`, `bluetooth`, `volume`, `run-*`), default settings. |
| `system/bananad/` | C daemon: sleep/lid/power, LEDs, backlights, volume/asound routing (rk817/aw88166 assumptions), battery guard, hotkeys. |
| `ui/` | `banana-ui` C++17 direct-KMS two-panel menu, settings, input, ALSA, Bluetooth/WiFi helpers; `ui/rnds` imported engine; headless tests. Opens any `/dev/dri/card*` with two connected DSI connectors; defaults `DSI-2` top and bottom touch path fragment `fe5e0000.i2c`. |
| `store/`, `tools/`, `docs/`, `web/` | Store/apps; launchers/tests/generators/QEMU; documentation. |

### Existing image and boot flow (RK3568; not reusable as-is for RG DDS)

- Image: GPT with raw U-Boot at sector 64 (16 MiB reserved), p1 FAT `BANANA-BOOT` 64 MiB (extlinux, `a/Image`,
  DTB), p2/p3 squashfs root slots 256 MiB (`banana-root-a/b`), p4 exFAT `BANANA` made by `firstboot` from the rest
  of the card [verified in `buildroot/board/rgds/genimage.cfg.in`, `post-image.sh`, `system/rootfs/usr/libexec/banana/firstboot`].
- Boot: Rockchip boot ROM -> U-Boot -> `extlinux.conf` -> kernel with `root=PARTLABEL=banana-root-a rootfstype=squashfs ro`.
  No initramfs; drivers needed before the menu are built in [verified in `docs/ARCHITECTURE.md`,
  `board/rgds/linux-banana.fragment`].
- Updates/rollback: `update` and `boot-guard` rewrite `extlinux.conf` `DEFAULT` and check `LINUX /<slot>/Image` and
  `FDT`/`FDTDIR`; `banana-panel-tune` rewrites the DTB on `/boot`; `firstboot` hard-codes the GPT layout above
  [verified in scripts].
- Board addition convention: add defconfig, board dir (kernel config/fragment/patches/DTS/image scripts), package
  entries if needed, host/toolchain config, and wire new packages in `buildroot/Config.in`; tests in
  `system/tests/`, `ui/tests/` [verified in repo].

### Existing RG DDS-related pieces in BananaOS before this branch

None. The RK3568 `rocknix-singleadc-joypad.c` is the RK3568 IIO-ADC class and must **not** be reused for RG DDS
(ROCKNIX's SM7675 joypad is the SPI-MCU `singleadc-joypad` in patch `0084`, matching Android's MCU) [verified in
HW matrix §4 and ROCKNIX 0084]. `panel-generic-dsi.c` is not the NV3051F driver; `mesa3d-panfrost` targets Mali-G52,
not Adreno 735; `rocknix-extra-firmware` only ships RK3566's `aw88166_acf.bin`.

## 2. ROCKNIX / hardware foundation (verified sources and live device)

### Source trees found / fetched

- **ROCKNIX fork**: `https://github.com/beebono/distribution`, branch `sm7675-rg-dds`,
  commit `5ffe6d8c6b6a915157e5ea33364ef6058b56f889` ("SM7675: initial support for RG DDS"), fetched read-only into
  `/tmp/rocknix-src`. Contains under `projects/ROCKNIX/devices/SM7675/`:
  - `patches/linux/` — 54 SM7675/palawan/lamma patches (`0001`..`0106`, GPL-2.0), including mainline palawan GCC/
    interconnect/rpmhpd/pinctrl/LLCC, MDSS/DPU/dispcc, Adreno 735, PM7550 PWM, palawan/lamma DTS, NV3051F panel
    (`0087`), RG DDS singleadc joypad (`0084`), AW86937 (`0098`), WCD939x/aw88166/q6apm/audio fixes (`0097`,`0102`,
    `0103`,`0105`), SMMU MDSS compat (`0104`), Bluetooth hci_qca retry (`0106`).
  - `linux/dts/qcom/sm7675-anbernic-rg-dds.dts` (1652 lines; includes `lamma.dtsi`, `pm7550*.dtsi`, etc.).
  - `linux/linux.aarch64.conf` (ROCKNIX SM7675 kernel config).
  - `filesystem/usr/share/alsa/ucm2/Anbernic/RGDDS/{AnbernicRGDDS.conf,HiFi.conf}` and
    `conf.d/sm8650/AnbernicRGDDS.conf`; `filesystem/usr/share/inputplumber/...`; udev touch calibration rules.
  - `options` (`BOOTLOADER="arm-efi"`, `KERNEL_TARGET="Image"`, `DEBUG_TTY="/dev/ttyMSM0"`, `EXTRA_CMDLINE`,
    `FIRMWARE="extra-firmware"`, `ADDITIONAL_PACKAGES="openabl inputplumber"`).
  - `bootloader/update.sh` (updates dtbs/loader/openabl on `/flash`; not used by Banana's separate card).
- **ROCKNIX kernel package**: base `OpenHandheldCollective/linux` commit
  `66fca582bc040f959280a73546b35dc264697185` ("OHC: Add CI", 7.4.0-rc3 base; built since 0.8.3 from v7.4-rc3 and `linux-patches/0000-*`) +
  the 54 SM7675 patches + ROCKNIX `packages/linux/patches/default` if any [verified `packages/linux/package.mk` SM7675
  case]. The archived test kernel `7.4.0-rc3-dds3` (artifacts `/home/dev/artifacts/c4c5`) additionally carries 7
  upstream-accepted backports (GMU/adreno series + DSI AHB clock suspend fix) and diagnostic instrumentation. The
  backports are copied into this tree as `linux-patches/9001-*.patch`..`9007-*.patch` (small, GPL, upstream commit
  provenance in each patch header).
- **ROCKNIX extra-firmware**: `ROCKNIX/extra-firmware` commit
  `c7345cf08a5761988a280c1151ed418c496cf891` (pinned in ROCKNIX `package.mk`, SHA-256
  `228ed33eab434273520004166091628370a2413dd71d6be7c15e2450c45e6e8a`). Fetched to `/tmp/extra-firmware`; contains
  `SM7675/`:
  - `qcom/sm7675/anbernic/rgdds/{adsp2.mbn,adsp2_dtb.mbn,cdsp.mbn,cdsp_dtb.mbn,wpss.mbn,vpu33_4v.mbn,gen71100_zap.mbn,aw883xx_acf.bin,adsp*.jsn,cdsp*.jsn,battmgr.jsn}`,
  - `qcom/gen71100_sqe.fw`, `qcom/gen71100_gmu.bin`,
  - `qcom/sm8650/AnbernicRGDDS-tplg.bin` (ALSA topology for the sm8650 sndcard),
  - `ath11k/WCN6750/hw1.0/{board.bin,regdb.bin}`, `qca/{msbtfw12.mbn,msnv12.bin}`.
- **OpenABL**: `https://github.com/OpenHandheldCollective/OpenABL`, local clone commit
  `550129e5cefbc42bb7d71a522203947e70ac2112` (`VERSION` 1.3). It is already flashed on this device (per
  `HANDOFF-labd-v2.md` and HW matrix: "OpenABL on `abl_a` boots Linux by default; Vol− opens its menu"). It boots a
  FAT partition's BLS entries under `\loader\entries\*.conf`, supports `linux`, `devicetree`, `options`, `initrd`,
  auto-selects the `\dtbs` model if no entry devicetree, loads EFI-stub PE kernels (and gzip-decompresses them), and
  defaults to the first/dflt entry when no `loader.conf` timeout is set [verified in OpenABL README + `Core/Bls.c`,
  `Boot/BootEntries.c`, `Boot/LinuxBoot.c`]. **No U-Boot, no raw loader, no extlinux is needed**; OpenABL must be
  left untouched on `abl_a`.
- **Prebuilt artifacts** (`/home/dev/artifacts/c4c5`, read-only): `DDS3` kernel `84bac66e...05b1` (has
  `CONFIG_EFI_STUB=y`, EFI PE `MZ` header, built-in diagnostic initramfs `diag/init.cpio`, config has UFS disabled
  in the tested DTBs), `DDS4.dtb` (`ab540fc5...b91c`, stock SD-only DTB with ICE `crypto@1d88000` disabled), DDS5
  variants (cdsp/cxret/qce/all), recipes, campaign patches. The prebuilt `DDS3` cannot be used unmodified as a Banana
  kernel because its built-in initramfs is the campaign diagnostic init; rebuild from source instead.

### Live device facts read from `/sys` (read-only) — [verified]

- Kernel: `7.4.0-rc3 #1`, cmdline `boot=LABEL=ROCKNIX disk=LABEL=STORAGE rootwait quiet video=efifb:off console=tty0 ...`;
  `/sys/firmware/efi` present (UEFI/OpenABL); `serial0 = /soc@0/geniqup@ac0000/serial@a94000`, `ttyMSM0` is the
  debug UART, chosen `stdout-path = "serial0:115200n8"`.
- DRM: `/sys/class/drm/card1-DSI-1` connected, mode **720x1200** (top); `card1-DSI-2` connected, **720x960**
  (bottom); `card1-DP-1` disconnected. (Node name is `card1`, not `card0`; Banana's KMS code scans all
  `/dev/dri/card*` [verified in `ui/src/kms.cpp`].)
- Backlights: `/sys/class/backlight/backlight-top` and `backlight-bottom` (max 4095), **not** `backlight1`/`backlight0`.
- LEDs: `amber:charging` (gpio4, max 1), plus `green:power` and `red:status` (max 511, present from ROCKNIX
  userspace/DT); Banana bananad expects `green:power`, `red:status`, `amber:charging` names and finds them by suffix.
- Input:
  - `event2`: `Anbernic RG DDS Gamepad` (`platform/singleadc-joypad/input/input2`) — d-pad, ABXY, L/R, L2/R2,
    L3/R3, Select/Start, F10/F11/F12, Back; **no BTN_MODE / BTN_Z**.
  - `event3`: `gpio-keys` (volume up, lid switch); `event4`: `Anbernic RG DDS Keys` (F11); `event0/1`: pmic pwrkey/resin.
  - `event5`: `aw86927-haptics`; `event6`: `top_touchscreen` path `.../a90000.i2c/i2c-2/2-0038`; `event7`:
    `bottom_touchscreen` path `.../a8c000.i2c/i2c-1/1-0038`.
  - Banana UI defaults are wrong for RG DDS: top `DSI-2`, bottom touch fragment `fe5e0000.i2c`. Bottom touch
    fragment on RG DDS is **`a8c000.i2c`**, top is `a90000.i2c`, top connector is **DSI-1** (see §4/M2).
- Sound: ALSA card 0 `[AnbernicRGDDS]`: `sm8650 - AnbernicRGDDS` (`AnbernicRGDDS`); PCM devices `pcm0p` (speaker),
  `pcm1p` (headphones), `pcm2c` (mic), `pcm3p` (DP); jack inputs `AnbernicRGDDS Headset Jack`, `DP0 Jack`.
  ROCKNIX UCM files are in `/tmp/rocknix-src/.../alsa/ucm2/Anbernic/RGDDS/`.
- Power/battery: `battery` (type Battery, capacity/status), `qcom-battmgr-usb`, `qcom-battmgr-wls`,
  `ucsi-source-psy-pmic_glink.ucsi.01`; battery currently 52%. Banana's `bananad` scans `/sys/class/power_supply`
  for `type=Battery` and non-battery `online`, so it can see them (but check `power_now` scaling, known ~5× high).
- Remoteprocs: `remoteproc0=adsp`, `remoteproc1=cdsp`, `remoteproc2=wpss`; GPU devices `3d00000.gpu`,
  `3d6a000.gmu`; display subsystem `ae00000.display-subsystem/ae01000.display-controller`.
- Thermal/fan: many `hwmon*` zones; `hwmon39` = `pwmfan`, cooling_device4 `pwm-fan` max_state 1; current CPU zones
  ~52–57 °C idle. `/sys` read-only in this sandbox; `/storage` and `/flash` are not visible from here [blocked for
  inspecting `/storage/dds3` modules directly].
- Device resources: `nproc` = 2 in this sandbox, RAM 10 GiB, swap 10 GiB, `/home/dev` 111 GiB free, `/tmp` tmpfs 1 GiB
  (do **not** put kernel/Buildroot trees in `/tmp`; use `/home/dev`).

### ROCKNIX DTS vs SD-only safety [important]

ROCKNIX's `sm7675-anbernic-rg-dds.dts` sets `&ufs_mem_hc` and `&ufs_mem_phy` `status = "okay"` (lines ~1597–1615),
while the tested SD-only DTBs in `/home/dev/artifacts/c4c5` keep UFS host/PHY disabled (and disable ICE
`crypto@1d88000`; Campaign 4/5 also tested QCE/CDSP/cx-ret). For a dev SD card that must preserve Android, **add a
board DTS patch disabling UFS host/PHY and crypto on the SD DTB before first boot** (verify exact nodes/statuses in
the compiled DTB with `fdtget`); do not let Banana claim internal UFS/Android storage. This is a release blocker for
any SD image used alongside Android [inference based on ROCKNIX DTS + matrix/c4c5].

## 3. Build and inspect

Run `make rgdds` from the BananaOS tree. `output/rgdds/images/` contains `banana-rgdds.img.gz`
and `banana-rgdds-<version>.update.tar`. Use a fresh output directory after changing board
configurations; Buildroot does not uninstall old packages. The build needs the pinned kernel,
hardware patches and firmware in `buildroot/board/rgdds/UPSTREAM-SOURCES.md`, not a ROCKNIX
installation, boot partition, service or runtime. Observe the separate firmware distribution terms.

This image runs BananaOS init, bananad, banana-ui and BananaFront. The included cores are Gambatte
(GB/GBC) and mGBA (GBA). Shared catalog entries do not imply that every emulator, GPU shader or
desktop service is installed. The menu and unshaded games use direct DRM/KMS and CPU rendering.
Settings > Network > File sharing serves the card over SMB, and over SFTP with a name and password, as on the
RG DS and RG DS Plus.

Run `sh system/tests/rgdds-image-test.sh` with host util-linux, coreutils, dtc and the Buildroot host
tools. It reads the actual ESP and root, checks the update against them and rehearses GPT growth
on a temporary regular file. Kernel partition notifications and exFAT formatting are simulated.
`bash ui/tests/update-apply.sh` and `bash ui/tests/boot-guard.sh` exercise file-backed slots,
failed writes, trial confirmation and rollback. None of these runs OpenABL or qualifies an SD card.

## 4. SD boot and safety boundary

Requires an already working OpenABL with BLS and gzip EFI support. This is not an installer for
OpenABL. Do not flash Android, ABL, recovery, UFS or userdata. Test only with a separate backed-up
microSD. The EFI system partition begins at 16 MiB and is 64 MiB; `loader/loader.conf` selects
`banana-a.conf` with timeout zero (OpenABL matches the whole file name, and without a match boots the
first entry by `sort-key`). `loader/entries/banana-a.conf` names `/a/Image.gz`, the matching
SM7675 DTB and `root=PARTLABEL=banana-root-a`. Each root slot is 256 MiB; B starts empty.
First boot adds exFAT data at sector 1212416. Only the exact pending `banana-new` layout can
resume formatting after interruption. Back up games and saves separately; A/B does not back up data.

The SD kernel excludes the UFS host driver. Both the image builder and updater require disabled
UFS host, PHY and ICE nodes in the compiled DTB. Init resolves the running root via mountinfo and
sysfs and requires an SD partition numbered 2 or 3. Never bypass a storage refusal or substitute
a guessed disk name. Package checksums detect corruption, not publisher identity; install only
trusted DDS builds, never RK3568 “universal” packages.

## 5. Update and recovery

Install the matching DDS update in Settings. Keep power connected. The inactive slot gets its
root, boot files and BLS entry before the default changes. Confirm the menu starts and check
`/usr/libexec/banana/update status`. Previous version needs a complete other slot. The boot guard
can revert an unconfirmed trial only if Linux reaches the guard. Firmware failure, a kernel panic
before init or an unreadable ESP cannot be repaired by that userspace timer.

For an early failure, power off, remove the SD and back it up. On a PC inspect the FAT partition.
Choose the last known-good slot only if its entry, matching kernel, DTB and intact root are present.
Set the single `default` line in `loader/loader.conf` to `default banana-a.conf` (or `banana-b.conf` for a
known-good B), remove the stale `trial` file from the FAT root, eject cleanly and retry. If neither
slot is good, use a fresh spare card and restore data from backup. Leave the original card and
internal Android installation intact. Do not use a blank B slot as recovery.

## 6. Hardware acceptance still required

No RG DDS was attached for the consolidation checks. Earlier observations in §2 are not a pass.
Before release capture a real cold boot and restart, confirm the mounted root and exFAT growth,
no internal UFS exposure, independent Android boot, an update in each direction, missed menu
confirmation and manual recovery. Check both DSI panels, margins, all touch corners, controls,
a game on each panel and return to menu. Test speaker/headphone transitions and levels, Wi-Fi,
Bluetooth pairing and audio, battery reporting, fan, thermals, suspend/resume and idle drain.
Measure frame pacing and input latency on the handheld; host rendering is not timing evidence.
USB-C display, haptics, microphones, advanced suspend and GPU acceleration remain unqualified.

## 7. Historical smoke tests (original survey)

- `git clone https://github.com/Bananalinux/BananaLinux /home/dev/bananaos` -> ok, HEAD `4323ca9d...`; branch
  `rg-dds-dev`.
- `make -C .buildroot O=... BR2_EXTERNAL=... banana_rgds_defconfig` -> rc 0; same for `banana_rgdds_defconfig` -> rc 0;
  only dropped options are legacy Bootlin lines also dropped by the existing target.
- Kernel: fetched OHC `66fca582` (git), applied 54 ROCKNIX + 7 backport patches cleanly; `olddefconfig` rc 0;
  `make ... qcom/sm7675-anbernic-rg-dds.dtb` rc 0, 107 KiB. Fragment config verified (`VT` off, `SWAP` off,
  `DRM_MSM=m`, `SCHEDUTIL`).
- ROCKNIX/OpenABL/extra-firmware source trees fetched read-only to `/tmp`; device `/sys` facts read read-only.
- No flash, no partition writes, no reboot, `/home/dev/work` untouched; no long builds started.
