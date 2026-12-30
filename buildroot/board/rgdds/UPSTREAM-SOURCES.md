# RG DDS upstream sources and attribution

The RG DDS (Anbernic RG DDS, Qualcomm SM7675 "palawan"/"lamma") hardware enablement in
this directory is derived from work published by ROCKNIX and the OpenHandheld
Collective. BananaOS vendors the result and does not depend on a ROCKNIX installation
to build, boot or recover. The build downloads the pinned proprietary firmware
below; no ROCKNIX userspace is required at runtime.

## Kernel patches (`linux-patches/`)

- Source: ROCKNIX device support for SM7675, published in the `sm7675-rg-dds` branch of
  <https://github.com/beebono/distribution> at commit
  `5ffe6d8c6b6a915157e5ea33364ef6058b56f889`.
- Each patch keeps its own header: author, `Signed-off-by`, upstream commit reference
  and `GPL-2.0` (or the license it states). Those notices are the attribution and must
  not be stripped when a patch is rebased or dropped.
- The `9001-*` .. `9015-*` patches are not from ROCKNIX: they are upstream Linux
  backports, with the upstream commit named in each header. `9009-*` .. `9015-*` are from
  the `drm-msm-fixes-2026-10-27` pull for 7.4-rc5; `9008-*` came later, in
  `drm-msm-next-2026-12-08`, so a rebase to 7.4 still needs it unless a stable release has it.
- `0107-*` is not from ROCKNIX: it is Shantil Khadatkar's WCN6750 fix from
  <https://github.com/MCC45TR/senemos-uke-kernel-mainline/pull/74> (its first commit).
- `0108-*` is not from ROCKNIX: it backports Xilin Wu's GP clock changes
  (<https://ratatoskr.run/lkml/2026/04/3500437/t>), applied to Palawan's GP1-GP3.
- `0109-*` is BananaOS's own fix for the ROCKNIX `gcc-palawan` driver.
- `0110-*` is not from ROCKNIX: it is reworked from Manikanta Pubbisetty's ath11k low power
  patch
  (<https://patchwork.kernel.org/project/linux-wireless/patch/20230417054145.12359-4-quic_mpubbise@quicinc.com/>),
  which was not merged upstream.
- `0111-*` is BananaOS's own fix for the ROCKNIX `pinctrl-palawan-lpass-lpi` driver.
- `0112-*` is BananaOS's own fix for the upstream `pwm-clk` driver.
- `0113-*` is Qianhui Xu's `aw86927` suspend fix as carried by ArmadaOS
  (<https://github.com/ArmadaOS-Freedom/armadaos-freedom/pull/199>, patch `0208f`), with
  refreshed line offsets. No mainline commit was found.
- `0114-*` is BananaOS's own fix on top of `0113-*`.
- `0115-*` to `0118-*` are BananaOS's own fixes for system sleep with an open sound stream.
  Mainline, broonie's `for-next` and linux-next had none on 2026-12-25. The card's PM ops
  follow `sc7180.c` and `sc7280.c`.

## Kernel

- Base: OpenHandheldCollective Linux, commit
  `66fca582bc040f959280a73546b35dc264697185`. GitHub no longer has that commit (404 since the
  branch was rewritten), so Buildroot downloads mainline's `v7.4-rc3`, whose hash is in
  `patches/linux/linux.hash`, and `linux-patches/0000-linux-7.4.y-ohc-66fca582.patch` turns it into
  that commit's source. `tools/check-rgdds-kernel.sh` proves the result is its git tree,
  `18dbc32f675c3de01e9da0c7d40c3d34508af98d`.
- `linux-dds.config` is ROCKNIX's SM7675 `linux.aarch64.conf` as a starting point.
  `linux-banana.fragment` holds BananaOS's changes on top; the merged result is what
  builds. The config is vendored here and edited as BananaOS's own.

## Device tree

- `dts/qcom/sm7675-anbernic-rg-dds.dts` comes from the same ROCKNIX commit.
  `dts-patches/` holds BananaOS's changes, including disabling UFS and ICE so an SD
  card never claims the internal Android storage.
- `0006` and `0007` (CPU throttling, fan curve): the 95 C throttle point is the GPU
  throttle point in Anbernic's Android device tree and the CPU one in Linux's
  `sm6125-retroid-pocket-duo-lite.dts`; the map layout follows `sm8750.dtsi`. The fan
  steps follow ROCKNIX's SM7675 `fancontrol` "moderate" curve (off below 55 C).

## Firmware (`buildroot/package/rgdds-firmware`)

- Source: <https://github.com/ROCKNIX/extra-firmware> at commit
  `c7345cf08a5761988a280c1151ed418c496cf891` (the commit ROCKNIX's extra-firmware
  package pins). The blobs are proprietary; they are downloaded at build time and are
  not committed here. The `SM7675/` directory holds the Adreno 735 GPU firmware,
  ADSP/CDSP/WPSS, the aw88166 ACF, the AnbernicRGDDS audio topology and the WCN6750
  ath11k/QCA files.

## Audio profiles (`rootfs/usr/share/alsa/ucm2/`)

The earlier BananaOS DDS trial supplied Daniel Martin's ROCKNIX Anbernic/RGDDS
profile and the [ALSA UCM configuration](https://github.com/alsa-project/alsa-ucm-conf)
codec and library files. Keep the author notices and the included BSD-3-Clause
`LICENSE`. `lib/generic.conf` is alsa-ucm-conf 1.2.16.1's; the RGDDS profile includes
it because its control remaps make UCM open `hw:` through a local config.
BananaOS supplies the board-local `ucm.conf` and explicitly restores
the headphone path's off state when selecting the speaker in a new UCM session.

## BananaFront

`patches/bananafront/` carries the BananaOS DDS trial's scanout, input and jack
changes, written against BananaFront `1e087ab`, with DSI card selection for direct
opens. They apply unchanged to this repository's `bananafront/` (`7c88832`), which
the package builds; `package/bananafront` applies them on this board only.
`0002` restores the upright picture when the shader goes off, and `0003` copies
repeated rows of the turned picture. `system/tests/bananafront-rgdds-test.sh`
runs BananaFront's tests with them.

## Updating

There is no automatic sync script. To refresh a source, fetch the named commit, diff it
against the vendored copy, re-apply BananaOS's changes (`linux-banana.fragment`,
`dts-patches/`), and keep every copyright/license header. Record the new commit here in
the same change.
