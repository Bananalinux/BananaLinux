# EasyPSP and EasyCast: every PSP and Dreamcast game came straight back to the menu (0.8.0 Beta)

Owner report, RG DS Plus, 0.8.0 Beta: EasyPSP and EasyCast are installed from the Store and are what PSP and
Dreamcast games are meant to start in. Picking a game returns to the HOME menu at once: no emulator, no message.

**Status: cause found and fixed on the 0.8.0 Beta tree (`feat/0.8.0-beta-build-prep`, commit `e0168d29`); the
handheld check is still to be made.** The fix is four commits on `fix/080-easy-launch`, a branch off `e0168d29`.

## 1. The cause

`systems.conf` starts those games with the launcher itself:

    [psp]       run = /usr/libexec/banana/run-easy easypsp %ROM%
    [dreamcast] run = /usr/libexec/banana/run-easy easycast %ROM%

The menu runs that line as it is (`execl("/bin/sh", "sh", "-c", cmd)`, `ui/src/main.cpp`), and in the Beta image
`/usr/libexec/banana/run-easy` has no executable bit:

    usr/libexec/banana/run-easy   -rw-r--r--      (every other launcher: -rwxr-xr-x)

So `sh` answers `Permission denied`, the child ends at once with status 126, and `runGame` only logs
`game ended after 0 s (status 126)` and brings the menu back. The launcher's own words went to
`banana/logs/banana-ui.log` (the menu's stderr), never to the screen. One launcher, one cause, both emulators: a
shared launcher regression, not two emulator problems.

Where the bit went: `run-easy` was added executable (`100755`) in `04cde0e1`, and merge `c6efaea5`
("Merge #320: PSP and Dreamcast in EasyPSP and EasyCast") recorded it as `100644`. Every branch carrying that
launcher has it as `100644`: `main`, `int/0.8.0-final`, `int/0.8.0-modern-full`,
`feat/0.8.0-beta-build-prep`. Nothing in the build restores it (the rootfs overlay is copied as the tree has it;
`post-build.sh` only writes `/etc/banana/board` and the build id).

The same merge left `/usr/libexec/banana/board` without its bit, and three things run it as a program:
`run-easy` (which handheld this is), `run-retroarch` (the joypad profile by board) and PortMaster's
`mod_BananaOS`. With it failing, `joypad_dir ""` gives `/usr/share/libretro/autoconfig`, so an RG DS Plus ran
every RetroArch game with the two-stick profile instead of `autoconfig-one-stick` (#438): a second, silent
consequence of the same bit.

## 2. What it was not

- **The kernel or the emulators' Mali module.** The Beta's kernel is `7.2.7-banana`, the same as 0.7.0's; the
  kernel config, the kernel patch series and the device trees are identical to `main` (the only change under
  `buildroot/board/rgds` is `post-image.sh`'s image assembly), and the defconfigs differ only in the ccache
  size. The failure happens before `run.py` runs, so no emulator code is involved.
- **The Store install layout.** `store/catalog.json` installs both with their own installer into
  `/data/banana/<id>` (`current`, `runtime/<version>/run.py`, `userdata`), which is what `run-easy` looks
  for; `store/test-banana.py`'s stand-in writes exactly that.
- **A default-emulator setting.** On the 0.8 trees there is no PSP/Dreamcast emulator picker: `pickRun` returns
  the system's own `run` line (no `pick` for either system), and Settings offers `core.<system>` rows only for
  the RetroArch systems. Nothing in `ui/src` names `easypsp` or `easycast`. The run line is what decides, and
  the card's own `banana/systems.conf` still merges over it (`systems-merge`).
- **The image's other launchers.** Only `run-easy` and `board` lack the bit among the programs a run line
  starts; `one-panel`, `kv-env`, `nds-unpack` and `save-put.sh` are sourced with `.` and rightly have none.

## 3. Evidence

- The Beta image itself: `output/rgds-plus/images/rootfs.squashfs` and all three Beta update packages
  (`0.8.0-beta-00f39b32`, `-8e94fdf7`, `-e0168d29`) hold `run-easy` and `board` as `-rw-r--r--`. The image's
  `/etc/banana/build` is `0.8.0-beta-e0168d29`, and its `run-easy` is byte-identical to the tree at `e0168d29`.
- On the host, the menu's own way of starting a game, with the launcher as the Beta ships it:

      $ sh -c ".../run-easy easypsp /g.iso"
      sh: line 1: .../run-easy: Permission denied
      status=126

  and with the bit back the launcher runs (on a PC it then refuses, as it should: "EasyPSP is for the RG DS Plus
  only (this handheld: unknown)").

## 4. The fix (`fix/080-easy-launch`, four commits, one topic each)

1. **`d18be581` Launchers: run-easy and board keep their executable bit.** Mode only.
2. **`e068dbec` Launchers test: every program a run or pick line starts can be started.** The suite started
   `run-easy` with `sh`, which needs no bit, so the loss went unseen. It now checks the bit of every program a
   `run`/`pick` line starts, starts `run-easy` the way the menu does, and checks the helpers the launchers run
   as programs (`board`).
3. **`1594fd64` Menu: a game that cannot start says why, and the launcher's words are kept.** A run line whose
   program is missing or not executable is refused before anything is let go, with the reason on screen and in the
   log. The launcher's stdout and stderr go to `banana/logs/game.log` and from there into the menu's log when the
   game ends, as before; a game that ended within three seconds with a failing status shows the launcher's own
   first line.
4. **`3c2a5e87` Tools: a script that says why EasyPSP and EasyCast do not start, on the handheld.**
   `tools/easy-launch-diag.sh`.

Nothing else changed: no kernel, driver or Mesa change, no Store catalog change, no settings or user configuration
touched, and the launchers' own behaviour is as it was.

## 5. Test evidence (host)

- `sh system/tests/launchers-test.sh`: 361 passed, 7 failed. The same 7 fail on a pristine checkout of `e0168d29`
  (357 passed there); they are the `run-easy` installer cases that count files left in the stand-in `/run`, and
  are not touched by this work. The four new checks pass.
- `make ui`: builds clean, no new warnings.
- `make test`: see the note at the end of this document.

## 6. What still needs the handheld

The fix is a file mode in the image, so the Beta on the card cannot be corrected in place (the root is a read-only
squashfs). Either a new image/update package carries it, or, to check on the card today, the card's own
`banana/systems.conf` can start the same launcher through `sh` (it merges over the image's `run` line):

    [psp]
    run = sh /usr/libexec/banana/run-easy easypsp %ROM%
    [dreamcast]
    run = sh /usr/libexec/banana/run-easy easycast %ROM%

`tools/easy-launch-diag.sh` (run on the handheld over SSH) prints the build id, how PSP and Dreamcast are set to
start, what the card holds for the two emulators, and starts each system's first game through its own run line
with stdout, stderr and the exit status kept. "The game reached a playable state" is a handheld claim: it needs a
real PSP and a real Dreamcast game, and it has not been made yet.

## 7. Open points

- `main` (0.7.0) carries the same `100644` for `run-easy` and `board`; it needs the same two-line fix, which
  is not part of this branch.
- There is no default-emulator choice for PSP/Dreamcast on the 0.8 trees; if one is wanted, it is a feature, not
  a fix.
