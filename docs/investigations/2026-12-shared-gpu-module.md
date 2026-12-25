# One GPU module for EasyPSP, EasyCast and Peel 3DS

December 2026, for 0.8.2. From reading the sources and the files installed on an RG DS Plus (0.8.2-rc2, 7.2.7). **The
module has not been built for 7.2.15 and has not run on a handheld.**

## What was found

- EasyPSP 0.0.5, EasyCast 0.3.3 and Peel 3DS 0.3.2 each bring a `mali_kbase.ko` built for `7.2.7-banana`. On 0.8.2's
  7.2.15 all three refuse it. EasyPSP and EasyCast don't start; Peel draws with OpenGL instead.
- The refusal is right: `struct mm_struct`, which the driver reads, has another layout in 7.2.15.
- All three modules are the same source: [ROCKNIX/mali_kbase](https://github.com/ROCKNIX/mali_kbase) at `39da994b`
  (r54p2, GPL-2.0), ROCKNIX's three RK3566 patches, and a fix for a runtime PM reference Panfrost leaves behind (written
  differently in EasyCast and Peel, same effect). They need the same 301 kernel symbols.
- 7.2.15 still exports all 301. The driver's 110 files pass the compiler's type check against 7.2.15's headers (7.2.7's
  generated configuration), without a warning. That is not a build.

## What 0.8.2 does

- `buildroot/package/mali-kbase` builds the driver against the image's own kernel, into `/usr/lib/banana/mali`.
  Not into `/lib/modules`: it claims the same device-tree node as Panfrost. Panfrost stays the GPU's driver.
- `usr/libexec/banana/mali-module` puts that file over an emulator's own while it runs, only when the emulator's is for
  another kernel and both are the same release of the driver. The emulators' own checks then read the real module.
- The emulators stay their authors' releases on the card, with their settings, saves and updates. Nothing on the card
  is changed.

## Why the emulators are not in the image

- Arm's Vulkan library (`libmali`) is proprietary. Its licence allows passing it on, but Arm can end it with 30 days'
  notice, and the emulators' author can't grant more than he has. In the image that would be a risk to every download.
- They update several times between two BananaOS releases. An image copy would be behind, beside the Store's.

## What needs the authors

A **new** install or update of EasyPSP or EasyCast still fails on 7.2.15: their installer checks the module in the
package. The installer uses the new package's own `compat.py`, so a release with this is enough, also for the versions
already out there. For both, in `compat.py`:

```diff
+SYSTEM_MODULE = Path('/usr/lib/banana/mali/mali_kbase.ko')
+
+
+def usable(bundled):
+    """BananaOS 0.8.2 and later has the same driver built for its own kernel."""
+    try:
+        if module_vermagic(SYSTEM_MODULE).split()[0] == platform.release(): return SYSTEM_MODULE
+    except (OSError, RuntimeError): pass
+    return Path(bundled)
+
+
 def check(module=None):
     ...
-    module = Path(module) if module is not None else Path(__file__).resolve().parent / 'mali_kbase.ko'
+    module = usable(module if module is not None else Path(__file__).resolve().parent / 'mali_kbase.ko')
```

and in `run.py`, `insmod` with `compat.usable(...)` around the module's path (EasyPSP: `KO`; EasyCast:
`HERE / 'mali_kbase.ko'`). The module in their package stays, for 0.8.1 and older.

Peel 3DS installs and updates without that check. But after an update from its own menu, until it is closed and opened
again, its games draw with OpenGL and "Restore previous version" says the old one is invalid (it hashes the module, and
reads the system's). Nothing is lost. The lasting fix is Peel's: `vulkan.sh` taking the system's module when it is the
running kernel's. Then `run-store-app` no longer needs its `Peel*.sh` line.

This change was run on a PC against both `compat.py` files with made-up modules; the authors have not seen it yet.

When their Vulkan library moves to another driver release, `mali-kbase` has to move with it, for all three at once.
