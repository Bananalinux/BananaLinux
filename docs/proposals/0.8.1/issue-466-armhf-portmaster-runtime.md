# Draft proposal for #466 — Provide an armhf runtime for PortMaster ports

## Status

Proposal only. This draft PR contains no production code, Buildroot config, or binary bundle. It records the verified AArch32 runtime gap and a staged implementation plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #466 (tracking reference only; do not auto-close from this proposal)

## Root cause

The RK3568 kernel supports AArch32 EL0 (`COMPAT`), but the BananaOS userspace is AArch64-only. PortMaster ports such as the BioShock loader are 32-bit ARM ELF binaries and require:

- the armhf ELF interpreter (`/lib/ld-linux-armhf.so.3` or the loader path the ELF requests),
- 32-bit glibc libraries under the documented search path (for example `/usr/lib32/libc.so.6`),
- any 32-bit shared libraries the runtime needs (SDL/ALSA/etc. as required by the port),
- loader configuration and environment wiring.

Without them, the port’s dynamic loader fails before the game runs. This is a verified image/userspace gap, not a PortMaster metadata problem.

## Affected files

- Buildroot configuration/package files for a 32-bit ARM userspace or runtime bundle (likely under `buildroot/package/` and a new package or rootfs overlay; follow existing Buildroot conventions and ROCKNIX parity evidence).
- Rootfs staging for `/lib/ld-linux-armhf.so.3`, `/usr/lib32/`, and `/etc/ld.so.conf.d/arm-lib32.conf`.
- `Makefile` / build scripts / `tools` used for image builds and caching, plus CI checks.
- PortMaster launcher/helper if a loader search-path wrapper is required (only after confirming how PortMaster invokes ELFs).
- Documentation of supported armhf ports and image-size/build-time impact.

## Implementation plan

1. Confirm the exact failing ELF/interpreter and library expectations from the BioShock PortMaster loader and at least one other armhf port; do not infer requirements from a single binary.
2. Choose the narrowest maintainable mechanism: either Buildroot dual-arch runtime packages or a licensed/prebuilt armhf runtime bundle derived from the matching ROCKNIX/Buildroot toolchain, pinned and checksummed. Prefer reproducible Buildroot packages if the build budget allows; document the tradeoff.
3. Install the loader at the path expected by the binaries (and a compatibility symlink only if both layouts are required), place the 32-bit libs in `/usr/lib32`, and add `/usr/lib32` to the 32-bit loader configuration. Do not clobber 64-bit `/lib` or `/usr/lib`.
4. Integrate into the image build with caching and a bounded build-time budget; add deterministic asset/loader checks rather than relying on a runtime failure. Update PortMaster runtime documentation and supported-architecture notes.
5. Validate that no 64-bit app picks up a 32-bit library by accident and that the image remains bootable within the expected size budget.

## Regression tests

- Build-time assertions: required loader path, `/usr/lib32/libc.so.6`, and a tiny armhf dynamic test binary execute on a kernel with COMPAT (host build check can verify file architecture/layout and interpreter resolution; execution of armhf requires an arm64 kernel/device or qemu-user if available in CI).
- Build an image cleanly and record image size/build-time delta; run existing image/defconfig/CI checks.
- Run existing PortMaster launcher/store tests plus a fixture that checks an armhf ELF’s `PT_INTERP` is resolvable with the staged rootfs.
- Confirm no duplicate or conflicting 64-bit libraries are introduced.

## Hardware acceptance criteria

Requires RG DS and RG DS Plus hardware (real of both models if possible):

- The BioShock PortMaster loader starts and reaches its expected runtime stage without missing-interpreter or missing-library errors.
- At least one additional armhf PortMaster port launches, renders, plays audio, and exits cleanly; check logs for loader mismatches.
- AArch64 native apps, emulators, GPU rendering (Mali/Panfrost), audio, WiFi, and updates remain unaffected.
- Measure boot time, image size, and free storage; confirm the image fits the documented SD layout and no 32-bit library shadows a 64-bit dependency.

## Risks and open questions

- Sizeable image/build-time and maintenance cost; armhf glibc/toolchain version and license/SBOM provenance must be tracked.
- AArch32 EL0 is kernel-configured, but actual GPU/EGL driver and PortMaster loader behavior needs hardware proof.
- Coordinate with ROCKNIX-derived packaging and avoid bundling unrelated 32-bit binaries; no open PR covers this.
