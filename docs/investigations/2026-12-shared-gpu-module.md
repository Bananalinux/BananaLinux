# One GPU module for EasyPSP, EasyCast and Peel 3DS

December 2026. The original investigation used the sources and files installed on an RG DS Plus (0.8.2-rc2, 7.2.7).
[0.8.2 qualification](2026-12-0.8.2-qualification.md) does not cover the built-in emulators in 0.8.3-dev.

## What was found

- EasyPSP 0.0.5, EasyCast 0.3.3 and Peel 3DS 0.3.2 each bring a `mali_kbase.ko` built for `7.2.7-banana`. On 0.8.2's
  7.2.15 all three refuse it. EasyPSP and EasyCast don't start; Peel draws with OpenGL instead.
- The refusal is right: `struct mm_struct`, which the driver reads, has another layout in 7.2.15.
- All three modules are the same source: [ROCKNIX/mali_kbase](https://github.com/ROCKNIX/mali_kbase) at `39da994b`
  (r54p2, GPL-2.0), ROCKNIX's three RK3566 patches, and a fix for a runtime PM reference Panfrost leaves behind (written
  differently in EasyCast and Peel, same effect). They need the same 301 kernel symbols.
- 7.2.15 still exports all 301. The driver's 110 files pass the compiler's type check against 7.2.15's headers (7.2.7's
  generated configuration), without a warning. That is not a build.

## What 0.8.3-dev does

- `buildroot/package/mali-kbase` builds the driver against the image's own kernel, into `/usr/lib/banana/mali`.
  Not into `/lib/modules`: it claims the same device-tree node as Panfrost. Panfrost stays the GPU's driver.
- EasyPSP and EasyCast are built into the image (`buildroot/package/easypsp`, `easycast`) and load that module themselves.
  Settings and saves stay where the Store's versions kept them, `banana/<id>/userdata`.
- `usr/libexec/banana/mali-module` puts the module over Peel 3DS's own while it runs, only when Peel's is for another
  kernel and both are the same release of the driver. Peel's own check then reads the real module. Nothing on the card is
  changed.

## Arm's library in the image

EasyPSP and EasyCast need Arm's Vulkan library (`libmali`), which is proprietary. Its licence allows passing it on with
programs for Mali devices, but Arm can end that with 30 days' notice. The emulators' author can't grant more than that. It
is a package of its own (`mali-vulkan`), so an image without it is a defconfig change ([terms](../../THIRD_PARTY.md)).

EasyPSP 0.0.5 as released is linked directly to that library, which the GPL does not allow. The image's is linked to Mesa
for OpenGL, and reaches Arm's library only through the Vulkan loader.

## Before removing the Store versions

Keep the listings for older systems until the replacements are qualified. On both boards, check the root fits the
256 MiB slot, the installed `libmali.so.1` matches `mali-vulkan.hash`, and no program lists it as a dependency
(`readelf -d`). Test a clean card and an upgrade with Store saves. Launch from the game list and existing Apps tiles;
compare speed with 0.8.1. On the original RG DS a PSP game still uses PPSSPP. Check sleep and wake, normal quit,
forced quit and launching the next game. Check `dmesg` for warnings and that Panfrost is back with `mali_kbase`
unloaded after each exit. Verify settings and saves after rollback as well.

## Peel 3DS

Peel 3DS stays its author's release on the card, installed and updated from the Store. But after an update from its own menu, until it is closed and opened
again, its games draw with OpenGL and "Restore previous version" says the old one is invalid (it hashes the module, and
reads the system's). Nothing is lost. The lasting fix is Peel's: `vulkan.sh` taking the system's module when it is the
running kernel's. Then `run-store-app` no longer needs its `Peel*.sh` line.

`mali-vulkan` and `mali-kbase` are one release of the driver: move them together, and with Peel's library.
