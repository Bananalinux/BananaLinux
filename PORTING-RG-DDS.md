# BananaOS on the Anbernic RG DDS (SM7675 "palawan"): port survey and plan

Status: first-turn survey, scaffolding and smoke tests. Working branch: `rg-dds-dev` in `/home/dev/bananaos`,
branched from official `main` commit `4323ca9d7caeda0cf92d28e6c52359a2d1a19ada` (2026-12-18). Nothing was pushed;
no device partition, Android, OpenABL or boot/recovery area was written.

Labels: **[verified]** = observed in this session (repo, source, or live read-only `/sys`); **[inference]** =
reasoning not yet tested on hardware; **[blocked]** = needs a tool/access we do not have in this sandbox.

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
  `66fca582bc040f959280a73546b35dc264697185` ("OHC: Add CI", 7.4.0-rc3 base) +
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

## 3. Minimal path to a bootable microSD dev image

1. **Use OpenABL as the bootloader** (already on device `abl_a`; never write it or shared boot/recovery partitions).
   Banana card GPT: p1 FAT (64 MiB at 16 MiB) with `loader/entries/banana.conf` + `a/Image.gz` +
   `a/sm7675-anbernic-rg-dds.dtb`; p2/p3 squashfs root slots (`banana-root-a/b`, 256 MiB each); p4 exFAT data made
   by existing `firstboot`. No U-Boot region needed; keep the same partition-start layout so `firstboot`'s hard-coded
   GPT checks and `/boot` mount logic continue to work (verify `firstboot`'s backup GPT check on the produced image).
2. **Kernel**: OHC `66fca582` + 54 ROCKNIX patches + 7 upstream backports + board DTS + `linux-rocknix.config` +
   `linux-banana.fragment` (already added). `CONFIG_EFI_STUB=y` (from ROCKNIX config) lets OpenABL load `Image.gz`;
   fragment sets no initramfs, squashfs root, no VT/fbdev, `DRM_MSM=m` so firmware on rootfs is present when it
   probes, `rcS` modprobes `msm` before `banana-ui --panels-on`.
3. **Firmware**: new Buildroot package `rocknix-extra-firmware-rgdds` (pinned ROCKNIX commit, proprietary blobs
   downloaded, not committed) installs `/lib/firmware/{qcom,ath11k,qca}/...`. Needed from first boot: GPU
   `gen71100_*` + `qcom/sm7675/anbernic/rgdds/gen71100_zap.mbn`; later audio/ADSP/WPSS and WiFi/BT.
4. **Rootfs**: existing Banana Buildroot userland/overlay; first milestone can use existing `system/rootfs/rcS`
   plus a minimal init/serial check, then the full Banana UI. Existing `post-build.sh` reuses board name `rgdds`.
5. **Kernel cmdline** in BLS: `root=PARTLABEL=banana-root-a rootfstype=squashfs ro rootwait quiet
   console=ttyMSM0,115200n8 init=/sbin/init rcupdate.rcu_expedited=1 cpufreq.default_governor=performance`.
6. **Do not rely on `extlinux.conf`, U-Boot, `banana-panel-tune`, or boot-guard trial rollback until adapted**:
   `boot-guard`/`update` check extlinux paths and `DEFAULT`; on first dev image either keep them inert
   (`boot-confirm`/trial absent) or add a BLS backend (write/copy `loader/entries/banana.conf`, use
   `linux /<slot>/Image.gz`, `devicetree /<slot>/<dtb>`, `options root=PARTLABEL=banana-root-<slot>`).

## 4. Milestones, exact files, commands and verification

### M0 — build environment + repo build smoke test

Done in this turn:

- Cloned official repo to `/home/dev/bananaos`, created branch `rg-dds-dev` at `4323ca9d`.
- Cloned Buildroot 2026.02.3 into `.buildroot` (gitignored) at commit `679b9ead7620bbf193620d1ebf56f53c1764d37a`
  [verified].
- `make -C .buildroot O=/home/dev/br-out-rgds BR2_EXTERNAL=/home/dev/bananaos/buildroot banana_rgds_defconfig`
  -> **rc 0**, config generated for existing RK3568 target [verified]. Same for new
  `banana_rgdds_defconfig` -> **rc 0** [verified]. Note: Buildroot drops the two legacy Bootlin lines in both old
  and new `.config`s (`BR2_TOOLCHAIN_EXTERNAL_BOOTLIN*` — existing repo mismatch); needs checking before a full build.
- Fetched OHC kernel commit `66fca582...` (git shallow fetch works; GitHub archive/codeload returned HTTP 429 in
  this sandbox), extracted to `/home/dev/rg-dds-work/linux` (outside repo; `/tmp` only 1 GiB), applied all 54
  ROCKNIX patches + 7 backports cleanly with `patch -p1 -N`, copied DTS/config, ran `olddefconfig` and built
  `qcom/sm7675-anbernic-rg-dds.dtb` (107 KiB) in 23 s [verified]. Host cross compiler: `aarch64-linux-gnu-gcc`
  (GCC 16.1.1, actually `aarch64-unknown-linux-gnu` target) + shared host binutils 2.46 (supports `aarch64linux`);
  missing `aarch64-linux-gnu-*` binutils names were shimmed under `/home/dev/bin` (not in repo).
- Host dependency check: missing `wget`, `unzip` and Perl modules (`ExtUtils::MakeMaker`, `Thread::Queue`,
  `IPC::Cmd`); no sudo (`no new privileges`). For Buildroot full build either install these on a PC or provide local
  shims / use a Buildroot-supported environment. Buildroot `dl/` cache should be kept outside `/tmp`.
- Kernel config fragment merge verified with `scripts/kconfig/merge_config.sh` + `olddefconfig`:
  `CONFIG_EXPERT=y`, `CONFIG_VT` off, `CONFIG_DRM_FBDEV_EMULATION` off, `CONFIG_SWAP`/`ZRAM` off,
  `CONFIG_DRM_MSM=m`, `CONFIG_CPU_FREQ_DEFAULT_GOV_SCHEDUTIL=y` [verified].
- Built-in built-in? [none]; no full image/kernel build attempted (per instruction no long builds this turn).
- Added port scaffolding (committed on `rg-dds-dev`): `buildroot/board/rgdds/` (pin, 54+7 patches, DTS, ROCKNIX
  config, Banana fragment, BLS template, genimage, post-image), `buildroot/configs/banana_rgdds_defconfig`,
  `tools/sync-rocknix-hw-rgdds.sh`, `buildroot/package/rocknix-extra-firmware-rgdds/`,
  `buildroot/package/mesa3d-freedreno/` (Mesa 26.2.4 + ROCKNIX A735 patch + ROCKNIX's source SHA-256), external.mk
  board guard/new hooks, `Config.in` sources, `Makefile` `rgdds` target, `rcS` RG DDS `modprobe msm`.

Exact next commands for M0 completion on a build host (PC preferred):

```sh
cd /home/dev/bananaos
# verify deps on the build host (Debian/Ubuntu per CONTRIBUTING.md):
sudo apt-get install -y build-essential bc bison flex libssl-dev libelf-dev unzip rsync cpio file wget \
  python3-dev swig libgnutls28-dev libfreetype-dev libdrm-dev libasound2-dev zlib1g-dev
# keep downloads/build caches on big disk, not /tmp:
make rgdds            # full image (long); or make -C output/rgdds linux-rebuild for kernel only
```

### M1 — bootable microSD dev image (kernel + DTB + minimal init)

Files already scaffolded / still to adjust:
- `buildroot/board/rgdds/linux-patches/900x-*.patch` (done), `dts/qcom/sm7675-anbernic-rg-dds.dts` (done),
  `linux-banana.fragment` (done), `loader.conf.in`/`genimage.cfg.in`/`post-image.sh` (done; need adapt:
  `post-image.sh` currently uses `banana.conf` with `/a/...`, matches genimage; add DTS patch to disable
  UFS/ICE for SD-only; verify `loader.conf` default entry ordering; add update tar/BLS backend later).
- `buildroot/package/mesa3d-freedreno/mesa3d-freedreno.hash` (added from ROCKNIX's `package.mk` SHA-256; verify
  download URL/hash on the build host). Build test on PC; until then full defconfig has this package enabled and
  will try to download Mesa.
- `system/rootfs/usr/libexec/banana/boot-guard` / `update` / `panel-tune` / `firstboot`: adapt or disable trial
  paths for BLS; `panel-tune` must exit early for `rgdds` (it assumes RK3568 DSI nodes/debugfs clock); `firstboot`
  GPT check verify against genimage output without U-Boot loader.
- `system/rootfs/etc/init.d/rcS`: currently only adds `modprobe msm` for rgdds; add RG DDS module loading
  (`qcom_q6v5_pas`, `ath11k*`, `qcom_battmgr`, audio stack) once M1/M3 drivers verified. For minimal M1, serial console
  at `ttyMSM0` and `/data` creation + `banana-ui` launch are the smoke points.
- Kernel config: verify built-in `CONFIG_EXTRA_FIRMWARE` vs `DRM_MSM=m`; ensure `CONFIG_QCOM_Q6V5_PAS=m` etc are
  loaded. Optionally add reserved-memory `ramoops` node if PSTORE_RAM/console crash logs wanted.
- Image risks: 64 MiB FAT holds gz Image + DTB; `firstboot` hard-coded GPT layout; OpenABL boot source/device model
  selection (set `Device model` to the card's DTB if auto-select doesn't choose `sm7675-anbernic-rg-rds`; DTB root
  compatible `"anbernic,rg-dds","qcom,lamma","qcom,sm7675"`; OpenABL scans `\dtbs\qcom` and entry devicetree).
- Verification on hardware (separate microSD; never touch internal partitions):
  1. Write image to a **separate** SD card, `sync`; leave internal Android/OpenABL/recovery untouched.
  2. Boot with Vol− menu if needed to select Linux/SD; serial console `ttyMSM0` 115200 (or `banana.console=1` on
     cmdline; kernel console `ttyMSM0,115200n8`); confirm kernel release `7.4.0-rc3-banana-rgdds`, `/sys/class/drm`
     has both DSI connected, `/sys/class/backlight/backlight-*`, `/sys/class/input` names; `dmesg` no probe
     failures; `/data` partition created by firstboot; thermal under 70 °C and fan `pwmfan` responds; `reboot` back
     to stock works. Keep existing stock ROCKNIX card untouched.

### M2 — both displays, touchscreen, physical controls

Exact likely files/changes:
- `ui/src/main.cpp` (Options defaults at ~line 372: board-aware top connector `DSI-1`, bottom touch fragment
  `a8c000.i2c`; alternatively keep cmdline `banana.top=DSI-1 banana.touch=a8c000.i2c` in BLS; read `/etc/banana/board`
  or derive from sysfs/DT), `system/rootfs/usr/bin/banana-ui-session`, `system/rootfs/usr/libexec/banana/run-3ds`,
  `run-bananads`, `run-store`, `run-port`, etc. (all default `BANANA_TOP=DSI-2`, `BANANA_TOUCH=fe5e0000.i2c`).
- Backlights: `system/bananad/bananad.c` (`BL[2] = {"backlight1","backlight0"}` → resolve `backlight-top`/`bottom` or
  DT panel backlight phandles as `one-panel` already does), `ui/src/settings.cpp` (`BACKLIGHT[2] = {"backlight1",
  "backlight0"}`), `system/rootfs/etc/init.d/rcK` (`backlight1/backlight0`), `system/rootfs/usr/libexec/banana/one-panel`
  (hardcoded RK3568 DSI addresses `fe060000`/`fe070000` and DSI-1/2 mapping; adapt to RG DDS `ae94000/ae96000` or DT
  phandle lookup).
- Inputs: `ui/src/input.cpp` (`mapKey` lacks `KEY_BACK`; maps `BTN_MODE`/`KEY_F1` to MENU; RG DDS emits KEY_BACK,
  KEY_F10/F11/F12, no BTN_MODE/BTN_Z); `system/bananad/bananad.c` (`BTN_MODE` F modifier, `BTN_Z` back double-tap,
  `read_held` EVIOCGKEY); choose/map RG DDS F-key (likely F11 or F10; verify physical labels on hardware) and Back
  (`KEY_BACK` to backup/back). Update `run-*`/`nds-buttons`/`retroarch` config assumptions (`retroarch_joypad` map,
  `settings_defaults.cpp`) for the RG DDS pad (D-pad is `ABS_HAT0X/Y` in singleadc, face buttons BTN_SOUTH/EAST/
  NORTH/WEST match Nintendo layout already; left stick ABS_X/Y; triggers TL2/TR2; L3/R3 THUMBL/R).
- Touch: verify FT8201/FT7411 chip IDs (HW open question #1) and DT `touchscreen-inverted-x/y`; `ui/src/input.cpp`
  uses ABS_MT ranges and bottom path fragment, no udev calibration; test both touchscreens mapped to correct panels.
- `system/rootfs/usr/libexec/banana/panel-tune`: skip for `rgdds` (RK3568 timing reader).
- `system/rootfs/usr/libexec/banana/firstboot`/`boot-guard`/`update`: BLS backend or inert trial for dev card; update
  package layout (`a/Image.gz`, `a/sm7675-anbernic-rg-dds.dtb`) if shipping updates.
- Verification: `make ui`/`make test` host still pass; hardware: both panels show banana-ui, touch top/bottom land on
  correct screen, all buttons/axes/sticks/lid/volume/power verified with `evtest`/`banana-ui` logs; `Settings`
  brightness writes correct backlight; `F+volume`, sleep/wake check (known bottom backlight resume regression exists
  in stock; not a blocker for M2).

### M3 — GPU acceleration, audio, Wi-Fi, storage

- GPU: finish `mesa3d-freedreno` package (hash, build test), enable `BR2_PACKAGE_MESA3D_FREEDRENO=y` (already in
  defconfig), `BR2_PACKAGE_LIBDRM_FREEDRENO=y` selected; remove `mesa3d-panfrost` from defconfig; confirm kernel
  `DRM_MSM=m` + `gen71100_{sqe.fw,gmu.bin,zap.mbn}` from firmware package; test `drm_info`, `vulkaninfo`/Turnip,
  SuperDrastic shaders, RetroArch GLES; `glmark2`/frame pacing optional.
- Audio: port ROCKNIX UCM (`AnbernicRGDDS.conf`, `HiFi.conf`, `conf.d/sm8650/AnbernicRGDDS.conf`, plus required
  `/codecs/wcd939x/*`, `/codecs/qcom-lpass/*` from alsa-ucm-conf) into rootfs `/usr/share/alsa/ucm2/...` or write
  minimal direct ALSA setup; adapt `system/bananad/bananad.c`:
  - `audio_find_cards` recognizes `AnbernicRGDDS` single card (not rk817/aw88166 separate cards),
  - `audio_route` chooses PCM0 speaker vs PCM1 headphones vs PCM2 capture vs PCM3 DP; current code writes
    `hw:%d` and assumes two cards / rk817 mux (`amixer Internal Speakers Switch`, Master/Mic gain) — replace with
    RG DDS controls (`Left/Right PCM Playback Volume`, `RX_RX0/RX_RX1 Digital Volume`, `HPHL/HPHR Volume`,
    `ADC1_*`, `TX_*` from UCM);
  - `system/rootfs/usr/libexec/banana/volume` card/control parsing; `run-bananads`/`run-drastic` expect
    `/run/banana/asound.conf` capture plug format; set `48 kHz`/S16 stereo as needed.
  - load `snd_soc_qcom`, `snd_soc_qdsp6_*`, `qcom_q6v5_pas` (ADSP firmware), `soundwire_qcom`, wcd939x and lpass
    macro modules in `rcS` (modules are `=m` in ROCKNIX config); audio topology `qcom/sm8650/AnbernicRGDDS-tplg.bin`
    from extra firmware; verify speaker, headphones jack, mic (AMIC1/2/3 question), volume keys, no kernel errors;
    known Campaign 6 issue: PipeWire/audio runtime-PM stays active (not relevant to Banana's no-PipeWire design, but
    check ALSA playback releases ADSP clocks before suspend).
- Wi-Fi: `ath11k_ahb`/`ath11k` modules + WCN6750 `board.bin`/`regdb.bin`; add `modprobe ath11k_ahb` to `rcS`; check
  `wlan0`, `wpa_supplicant` existing `system/rootfs/usr/libexec/banana/wifi`, `sleep.d/10-wifi` (currently checks
  `rtw88_8821cs`; generalize for ath11k), WPSS kept awake while ath11k loaded (known), test scan/connect/ping.
- Bluetooth: WCN6750 on `uart10` (`hci_qca`, not `hci_uart`/`btrtl`), `qca/msbtfw12.mbn` + `qca/msnv12.bin`; adapt
  `system/rootfs/usr/libexec/banana/bluetooth` module/serdev/UART and firmware paths; test BT controllers/audio.
- Storage: confirm SD (`sdhci-msm`) root/data; keep UFS disabled in SD DTB so internal Android untouched; test
  `/data` exFAT, second SD slot if hardware has one (`sd2` script), update slot writes; verify firstboot/update GPT.
- Deferred improvements (do not block functional build): Campaign 4/5 power DT fixes (cx-ret, CDSP off on SD, QCE
  disable, ICE/UFS GDSC), AOSD/CXSD power goal, backlight resume regression, battery `power_now` scale, fan GP-clock
  PWM, TEO/schedutil tuning, USB-C DP alt-mode, haptics AW86937/aw86927 ID, amp IRQs, AMIC3, gpio4 LED label,
  upstreaming NV3051F driver/bindings/joypad binding.

## 5. Risks / release blockers vs deferred

Release blockers for a usable dev image: (1) kernel built from our source without initramfs and EFI-stub PE; (2)
SD DTB must disable UFS/ICE to preserve Android; (3) OpenABL BLS entry/DTB selection and GPT/firstboot compatibility;
(4) `DRM_MSM=m` + firmware/`rcS modprobe msm` ordering (or embed firmware in kernel); (5) correct panel connector
and backlight/touch sysfs names for RG DDS; (6) input mapping for missing `BTN_MODE`/`BTN_Z`; (7) audio card/control
mapping; (8) firmware package download hash/provenance and Mesa hash/build. Deferred: suspend power efficiency,
advanced audio/FM/IMU/NFC/DP, upstreaming, full update OTA, fan PWM optimization. [inference for untested items]

## 6. Exact immediate next actions

1. On a PC/build host with deps (or finish host shims), run `make -C /home/dev/bananaos/.buildroot ... banana_rgdds_defconfig`
   then `make rgdds` (or `make -C output/rgdds`), first with a **minimal** package set if needed; add
   Mesa `mesa3d-freedreno` download hash (now added) by verifying the tarball once on the build host.
2. Add SD-only DTS patch disabling `&ufs_mem_hc`, `&ufs_mem_phy`, `crypto@1d88000` and check built DTB; add
   `loader.conf`/BLS verification and `post-image.sh` output test (`fdtget`/mtools).
3. Adapt `boot-guard`/`update`/`panel-tune` for BLS/rgdds; test `firstboot` GPT check on a loop-mounted image.
4. Build kernel + modules + rootfs + `banana-rgdds.img.gz`; write a **separate** SD, boot via OpenABL, capture
   `ttyMSM0` log, check `/sys` facts vs §2; then M2 UI/touch/controls and M3 GPU/audio/Wi-Fi.

## 7. What was run (exact results)

- `git clone https://github.com/Bananalinux/BananaLinux /home/dev/bananaos` -> ok, HEAD `4323ca9d...`; branch
  `rg-dds-dev`.
- `make -C .buildroot O=... BR2_EXTERNAL=... banana_rgds_defconfig` -> rc 0; same for `banana_rgdds_defconfig` -> rc 0;
  only dropped options are legacy Bootlin lines also dropped by the existing target.
- Kernel: fetched OHC `66fca582` (git), applied 54 ROCKNIX + 7 backport patches cleanly; `olddefconfig` rc 0;
  `make ... qcom/sm7675-anbernic-rg-dds.dtb` rc 0, 107 KiB. Fragment config verified (`VT` off, `SWAP` off,
  `DRM_MSM=m`, `SCHEDUTIL`).
- ROCKNIX/OpenABL/extra-firmware source trees fetched read-only to `/tmp`; device `/sys` facts read read-only.
- No flash, no partition writes, no reboot, `/home/dev/work` untouched; no long builds started.
