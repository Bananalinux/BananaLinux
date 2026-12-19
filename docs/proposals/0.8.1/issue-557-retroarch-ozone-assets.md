# Draft proposal for #557 — Package RetroArch Ozone assets

## Status

Proposal only. This draft PR contains no production code or binary assets. It records the verified packaging mismatch and an implementation/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #557 (tracking reference only; do not auto-close from this proposal)

## Root cause

`buildroot/package/retroarch/retroarch.mk` configures RetroArch v1.22.2 with `--enable-ozone --disable-materialui --disable-xmb --enable-rgui`, but its `RETROARCH_EXTRA_DOWNLOADS`/install logic fetches only individual RGUI bitmap fonts from `retroarch-assets` (pinned commit `d9f969054dc7fbb6fa89519036d2b971e0855b51`) and installs them under `/usr/share/retroarch/assets/rgui/font/`.

RetroArch’s Ozone driver expects the full `ozone/` asset tree under `/usr/share/retroarch/assets/`: at least `regular.ttf`, `bold.ttf`, PNG theme/background/cursor textures, and `ozone/png/icons`. Missing files clear `OZONE_FLAG_HAS_ALL_ASSETS`, leaving broken icon/texture paths as reported. The driver is enabled but its required package assets are absent.

## Affected files

- `buildroot/package/retroarch/retroarch.mk` — pin/download the Ozone asset source and install the full `ozone/` subtree; preserve existing RGUI fonts.
- A `retroarch.hash` file: there is none today and `BR2_DOWNLOAD_FORCE_CHECK_HASHES` is unset in all three defconfigs, so add one if a tarball is pinned.
- No config change for the path: it is already set (`etc/banana/retroarch.cfg:33`, and `run-retroarch:194-195` forces it); do not add an `--ignore-missing-assets` workaround or fake fallback.
- Build-time asset assertion script/hook in the package or CI.

## Implementation plan

1. Today the package fetches single raw files; for a whole `ozone/` tree, follow the joypad tarball already in `retroarch.mk` (`EXTRA_DOWNLOADS` plus a post-extract hook). Pin the `retroarch-assets` archive (or required archive/tree) at a known-good commit/tag compatible with RetroArch v1.22.2 and the existing pinned RGUI font commit; prefer one reproducible source that contains both the RGUI fonts and the complete Ozone tree, or pin both coherently.
2. Install `ozone/` to `/usr/share/retroarch/assets/ozone/` with the exact paths Ozone expects: fonts (`regular.ttf`, `bold.ttf`), PNG theme/background/cursor files, and `ozone/png/icons` (plus any required fallback/localized font files). Keep existing RGUI fonts and Russian/CJK/Polish localization paths intact; avoid duplicating or overwriting them with a conflicting version.
3. Install under the assets path the config already sets. Preserve file modes/permissions only where needed.
4. Add a build-time assertion that enumerates required Ozone files (at minimum the fonts, icon directory set, and core PNG theme assets) and fails the package build if any are missing; do not let the build succeed with partial assets.
5. Verify package install size and clean-build reproducibility; do not introduce a network fetch at runtime.

## Regression tests

- Run a clean RetroArch package build and execute the asset assertion; deliberately removing one required Ozone file must make the assertion fail.
- Verify `/usr/share/retroarch/assets/rgui/font/` still exists with the previous RGUI fonts and localized variants, and `/usr/share/retroarch/assets/ozone/` contains the full required tree.
- Run CI package/build checks and any RetroArch config sanity tests; confirm no runtime network dependency for assets.
- Static review confirms the package pin is reproducible and the installed tree matches RetroArch v1.22.2 expectations.

## Hardware acceptance criteria

Requires RG DS and RG DS Plus (or the supported model) hardware with the rebuilt image:

- Set RetroArch to the Ozone menu/driver; menu navigation, settings pages, icons, cursors, and backgrounds render correctly with no missing/black icon boxes or placeholder squares.
- Test Ozone on both panels and both orientations/layouts used by RetroArch; check text renders with the packaged fonts.
- Switch to RGUI and verify existing RGUI fonts/localizations still render correctly.
- Restart RetroArch and reboot; assets load from the read-only image with networking off, and the package is not re-downloaded at runtime.

## Risks and dependencies

- Asset tree size increases image size; measure and accept the delta.
- The pinned asset commit/tag must match the RetroArch version’s expected Ozone asset layout; verify the exact required file list from the pinned source rather than guessing.
- Keep the fix scoped to packaging; do not paper over missing assets with fallback icons.
- No open PR covers this fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: there is no hash file to update; the assets path is already set in `retroarch.cfg` and `run-retroarch`; the tarball pattern in `retroarch.mk` is the precedent for a whole tree. What Ozone needs at v1.22.2 beyond `ozone/` (e.g. `xmb/` or `pkg/` fonts) was not checked against RetroArch's source.
