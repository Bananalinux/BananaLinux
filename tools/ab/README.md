# A/B hardware tests for the optimization roadmap

Short (1-5 minute) runs on an RG DS or RG DS Plus that compare the main build (arm A) with an experimental one
(arm B), following the Rust audit's method fixes (`rust-audit/R-review.md` §5) and its experiments E0-E8. Each run
writes its numbers to the card; `ab-compare.py` reads them on a PC and gives each metric a verdict.

The kit only reads the handheld, except for the few things listed under "What a run changes", which it puts back
at its end (after a power cut, at the next run's start or with `restore.sh`). Nothing here runs by itself: you start
every run.

## Files

| File | What |
|---|---|
| `ab-lib.sh` | what the scripts share: the pre-flight, the sampler, the counters, the metrics (POSIX sh, busybox ash) |
| `e0.sh` ... `e8.sh` | one experiment each: `sh eN.sh A\|B <run>` |
| `argv-dump` | stands in for bananafront in E4's argument check |
| `restore.sh` | puts back what a run that never ended changed (the journal); the next run does it by itself too |
| `ab-compare.py` | on a PC: `python3 -I ab-compare.py <results folder>` |
| `selftest.sh` | on a PC: every script run in DRY mode against a fake sysfs and card, the put-back checked byte for byte (also after Ctrl-C and kill -9), and the compare on made-up results |

## Putting the kit on the card

BananaOS has no terminal app, so the runs are started over SSH (Settings > Network > File sharing > SSH, with your
public key in `banana/ssh/authorized_keys`) or on the serial console (the getty on ttyS2, 1500000 baud).

    scp -r tools/ab root@<handheld>:/data/banana/ab-kit
    ssh root@<handheld>
    cd /data/banana/ab-kit && sh e0.sh A 1

(Or copy the `ab` folder into `banana/ab-kit` on the BANANA drive from a PC.) Always start the scripts with `sh`:
the card's partition doesn't keep the executable bit.

### Wi-Fi and SSH

The method wants Wi-Fi and Bluetooth off, and SSH needs Wi-Fi. Two ways:

- `DETACH=1 WIFI_DOWN=1 sh e3.sh B 2`: the script prints its plan, goes on in the background with the SSH session
  gone, waits `START_DELAY` seconds (60) so you can put the handheld down, turns Wi-Fi off, runs, and turns Wi-Fi back
  on at the end. Its output is in `/data/banana/ab/<exp>/detached-<arm>-<run>.log`. Read the plan first: with no
  terminal the cues are the power LED blinking twice and the times in the plan.
- `WIFI_OK=1 sh e3.sh B 2`: runs with Wi-Fi on. Do it for every run of that experiment (ab-compare.py warns when
  the runs differ). Bluetooth must be off either way.

### Result folders

`/data/banana/ab/<experiment>/<arm>-<run>-<date>/`: `summary.txt` (the key numbers), `metrics.txt` (what the compare
reads), `samples.csv` (temperatures, clocks and battery once a second), `snap/` (the raw counters at each phase's
ends), `meta.txt`, `preflight.txt`, `console.txt`, `checks.txt` (your yes/no answers; fill in `unknown` by hand as
`key=1` or `key=0` after a detached run: the compare reads `checks.txt` as it is then). Copy them back with
`scp -r root@<handheld>:/data/banana/ab ./ab-results` (`.pending` there means a run's changes weren't put back yet:
run `restore.sh`).

## How to run an experiment

1. The same handheld, the same day, the same card. Brightness the same for every run (the first run's is kept as the
   reference and the pre-flight fails on another), sound at the same volume, Wi-Fi and Bluetooth off.
2. On battery, not charging, between 50 and 70% (`BAT_LO`, `BAT_HI` change the band). The battery's numbers only
   count inside the band and off the charger.
3. Under 50 °C at the start (`WAIT_COOL=1` waits). A run in which a CPU or GPU cooling device engaged, or the pinned
   clock fell while hot, is marked not valid and left out by the compare: let it cool and run it again.
4. After switching builds (a reboot), wait two minutes in the menu before the next run: the boot's own work (the
   boot log at 20 s, the library's scan) is still going on.
5. Order: **A B B A**, numbered 1 to 4: `sh eN.sh A 1`, switch to B, `sh eN.sh B 2`, `sh eN.sh B 3`, switch back,
   `sh eN.sh A 4`. Runs 1 and 4 are the A/A pair and 2 and 3 the B/B pair: the larger of their spreads is each
   metric's noise floor. More rounds (A 5, B 6, B 7, A 8) tighten it; the compare takes medians.
6. E0 first, once per handheld and day: its spread is the fall-back floor for an experiment with one run of an arm.

The pre-flight refuses to start when a check fails; `FORCE=1` runs anyway and marks the run forced.

Each script prints how long it takes and its plan first. The things you do are printed as `==== NOW: ... ====` lines
and the power LED blinks twice at each one (no beep: a sound would be one more ALSA stream in the experiments that
count the menu's sound wake-ups).

## Which build is A and which is B

A is the main build. B is the image built from **exp/optimize-roadmap** with the experiment's branch merged into
that experimental branch only (never into main).

| Exp | What B changes | B's branch | Runs | What you do |
|---|---|---|---|---|
| E0 | nothing: A/A | (A twice) | 2 min menu, 2 min GBA game | nothing (GBA_ROM=...) |
| E1 | a shorter silent ALSA stream after menu sounds (ui/src/sound.cpp:164) | not written yet: measure A now | 2 min moving through the menu, 3 min idle, one press | press Right/Left once a second; answer two questions |
| E2 | the game panel's loop on events, inotify for /run/banana (main.cpp:3567, :3540) | not written yet: measure A now | 3 min GBA game with the companion page, 2 min menu idle | nothing (GBA_ROM=..., GC_TAB=n) |
| E3 | bananad waits for the touchscreen while dimmed | exp/bananad-dimmed-wake | dims (15 s for the run), 200 s dimmed, 5 timed taps | tap the bottom screen 5 times when told |
| E4 | busybox's own commands without exec; settings in one awk; one mkdir | exp/launch-forks and exp/busybox-standalone | 20 timed launches; 5 cold boots | nothing; for boots, power off and on, then `sh e4.sh B <n> boot` |
| E5 | a doorbell for bovl/bcomp in banana-ui and BananaDS | not written yet: measure A now | 3 min DS Pokemon: overlay closed, then open | open the overlay when told, tap it every ~3 s |
| E6 | CompLink's replies as binary | not written yet: measure A now | 3 min GBA Pokemon in BananaFront, clock pinned | nothing (GBA_ROM=...) |
| E7 | none (a setting): B is `BANANAFRONT_PLANE_SCALE=1` | the same build in both arms | 2 min GBA game, on both handhelds | nothing; the menu restarts twice |
| E8 | BananaDS's slot save on a thread of its own | SuperDrastic exp/bananads-save-thread | 60 s HeartGold, a save every 15 s | nothing: BananaDS saves by itself (NDS_ROM=... is required) |

For E4, measure the two branches apart and together if you want to know which helps: run the A B B A set with
`AB_OUT_ROOT=/data/banana/ab-forks` for exp/launch-forks alone, then again with the default folder for both.

Until E1, E2, E5 and E6's changes exist, their scripts measure the baseline: run them on A (A 1, A 2) to have the
numbers and the noise floor ready.

Settings each script takes from the environment: `GBA_ROM` / `NDS_ROM` (the game's path on the card: the menu starts
it by its testing file `/run/banana/launch`; without one you start it when told, except in E8, which refuses to run
without `NDS_ROM` naming the `.nds`: it overwrites that game's slot, which it has to copy aside first), `GC_TAB` (E2: the companion page
0-7), `AUTO_TABS=0` (E6: leave the page as you set it), `PIN_KHZ` (E4, E6: the pinned clock, default 1416000),
`E4_ROM`, `LAUNCHES` (E4), `SLOT` (E8, default 3), and the phase lengths (`MENU_S`, `GAME_S`, `IDLE_S`, `NAV_S`,
`DIM_S`, `TOUCHES`, `CLOSED_S`, `OPEN_S`).

## What the numbers mean

- **wakes_per_s** (the primary number): voluntary context switches per second, summed over the process's threads
  (`/proc/<pid>/task/*/status`). Each is the thread going to sleep and being woken again: a timer, a poll, a pipe.
  Fewer means the cores can stay in their idle states longer. `top_thread` names the thread with the most.
- **nvcsw_per_s**: the times the kernel took the CPU away from it (a busy process, not a waking one).
- **cpu_s / cpu_pct**: utime + stime over the phase. Only comparable at a fixed clock: E4 and E6 pin it
  (`performance`, min = max); the others keep the shipped governor and report the mean clock beside it.
- **run_ms, slices_per_s**: `/proc/<pid>/task/*/schedstat`: time on a CPU and how many times it was given one.
- **pss_kb, private_dirty_kb**: memory from `smaps_rollup` at the phase's end (PSS shares the libraries out fairly;
  VmRSS would count them whole in every process).
- **idle.<state>.usage_per_s, time_pct**: how often the cores entered each cpuidle state (WFI, cpu-sleep) and the
  share of the time spent in it. More time in the deep state means less power.
- **sys.irq_per_s** and the five busiest **irq.<line>**: `/proc/interrupts` per second.
- **sys.cpu_mean_mhz / gpu_mean_mhz**: time-weighted from `cpufreq/stats/time_in_state` and the GPU's devfreq
  `trans_stat` (the mainline kernel has no GPU load file); `cpu_cur_mean_mhz` from the once-a-second samples.
- **temp.max_c, throttled**: the hottest thermal zone; 1 when a cooling device engaged, a pinned clock fell while hot,
  or the CPU's max clock (`scaling_max_freq`, which thermal's cpufreq cooling lowers) fell within the phase
  (`cpu_max_dropped=1`). A throttled run is not valid.
- **threads_gone**: threads of the process there at a phase's start and gone at its end. Their wake-ups and CPU time
  in the phase went with them, so that process's numbers are low in that run; the compare prints a WARN naming it.
- **batt.mean_ma, mean_mw**: the battery's current and power, secondary: only with no charger and inside the band.
  Over 1-5 minutes they are indicative only (the gauge reads the whole board at hundreds of mA, and a change of a few
  mA hides in its noise); real battery-life numbers need the long runs, which are yours.
- **bf.*** (E7): BananaFront's own stats: fps, CPU %, copy and commit ms a frame, late and repeated frames.
- **bds.***, **saves.*** (E5, E8): BananaDS's frame counts (`kms.stats`): refreshes without a new frame, dropped
  frames, around each save.
- **touch.*** (E5): the newest touch's age when banana-ui's overlay read it (its overlay log), and the touches
  BananaDS saw on the overlay. **lat.undim_ms** (E3): from the touch's first event to the backlight going up.
- **launch.*** (E4): run-bananafront's time from start to exec, the median of 20; **argv_md5**: the arguments it
  gave BananaFront (must not change). **boot.*** (E4): `/run/banana/boot-times`' milestones, seconds since the
  kernel started.
- **ui.*** : banana-ui's `BANANA_FRAME_STATS` lines, when the menu was started with that variable set (the image has
  no switch for it: only a developer's deploy). Without it there are none.

## Reading the compare

    python3 -I tools/ab/ab-compare.py ab-results            (--exp e3 for one, --all for every metric)

Per experiment and handheld: the runs' order by start time, the builds of each arm, then per metric the median of A,
of B, the difference, the noise floor and the verdict:

- **PASS / FAIL**: the experiment's acceptance rule (in brackets), when the difference is beyond the noise floor
  ("not worse" rules pass inside the floor: "PASS (inside noise)");
- **INSIDE-NOISE**: A and B differ by no more than the floor: no effect shown;
- **INFO**: no rule (E7, the battery, the context);
- **NO-DATA**: an arm has no value (not run, or every run left out).

"(no floor)" means neither the A/A and B/B pairs nor E0 gave a floor: run more rounds. Runs that didn't finish, were
throttled, or (for battery numbers) were outside the band are left out and counted at the end of the block.

Rules: E1 idle wake-ups lower and both questions yes; E2 game and idle wake-ups lower; E3 at most 2 bananad wake-ups a
minute while dimmed (less the touches counted), every undim within 16.7 ms; E4 median launch down 50% or more, the
same arguments, the data partition ready earlier; E5 banana-ui's wake-ups with the overlay closed down 90% or more,
BananaDS's not up by more than that drop, the touch age not worse; E6 banana-ui's CPU time lower with the clock
pinned; E8 no repeated or dropped frame around B's saves, every save made, the slot file the same size. Checked by
eye or on the PC: E1's sounds and amplifiers (your answers), E2 and E6's companion pages looking the same (the PC
suite's gamecomp and complink tests), E8's file bytes (bananads-tests' writer test: on the handheld a state differs
from run to run with the DS's clock).

## What a run changes, and puts back

Before a run changes a file, it copies it to `banana/ab/.pending.d/` and writes a line in the journal
`banana/ab/.pending` (both on the card, synced). Everything in the journal is put back at the end of the run, also
after Ctrl-C (a second one, a TERM or the SSH session dropping while it puts things back are ignored) or a failed step,
and the journal is deleted only once all of it went back. If the handheld loses power or the script is killed, the
next run puts it all back before it starts, or `sh restore.sh` does it by itself (a run refuses to start, and
`restore.sh` touches nothing, while the run that wrote the journal is still going). Putting back is safe to repeat.

- E3: `banana/bananad.conf` gets `dim_minutes = 0.25` and `recorder = off` (bananad told again with SIGHUP when it's
  put back).
- E4: `banana/logs/bananafront.log` and `.1.log`; the launches run gba-seed, saves-flat and ra-coreopts on the card as
  a real launch does (use a game whose saves you don't mind). `DRY=1` launches nothing.
- E5, E8: `banana/bananads.env` (E8's `BANANADS_KMS_INPUT` line would have every later BananaDS game save to the slot
  by itself: the journal is what keeps a power cut from leaving it); E5 writes `/run/banana/nds-perflog`.
- E7: `banana/systems.conf` gets a `[gba]` run line pointing at a wrapper in `banana/ab-kit/wrap` (on the card, so
  GBA games still start after a power cut until the journal is replayed), and the menu is restarted (SIGINT; init
  starts it again) at both ends.
- E8: the slot `SLOT` (default 3) of the game `NDS_ROM` names, and its picture.
- E4, E6: the CPU clock pinned (governor and limits put back, also from the journal after kill -9; a reboot resets
  them anyway).
- `DETACH=1 WIFI_DOWN=1`: Wi-Fi turned off, and on again at the end (from the journal too).

## Device details the kit could not confirm (no handheld here)

The kit probes each of these and records "NA" or a WARN rather than failing:

- `/proc/timer_list` readable (root) for a ms clock on CLOCK_MONOTONIC; else `/proc/uptime` (10 ms steps;
  `clock=` in meta.txt). BananaFront's stats and banana-ui's overlay log are cut by phase only with timer_list.
- The battery's power_supply name (found by `type = Battery`, as bananad does) and whether it has `current_now`
  (bananad falls back to `current_avg`; so does the kit).
- The GPU's devfreq node (`/sys/class/devfreq/*gpu*`), the cooling devices' types, the thermal zones' names.
- The touchscreen's event device (its sysfs path holding `fe5e0000.i2c`, run-bananads' default, else a name with
  "touch"), the backlights `backlight1` (top) and `backlight0`, and an LED named `*:power` for the cue.
- busybox's `sleep` taking fractions, `nohup`, `timeout` and `od` (in the image's busybox config and fragment).
- The kernel config (`linux-rocknix.config`) has CONFIG_SCHEDSTATS, CPU_FREQ_STAT, ARM_PSCI_CPUIDLE and
  PROC_PAGE_MONITOR; that they appear in sysfs as expected wasn't seen.
- E3's undim time is measured from userspace: the script waits (no CPU) for a `dd` that returns on the touchscreen's
  first event, reads the kit's clock, then reads the brightness back to back for 25 ms (`SPIN_MS`; resolution well
  under a millisecond, enough for the 16.7 ms rule, with no clock read in the loop) and every 5 ms after that (`sleep
  0.005`, about 6-7 ms a turn: a slow undim reads up to that much late). The touch's own way to the dd's return
  (well under a millisecond) isn't counted.
- E5's "touches dropped" is approximate: the taps you made against BananaDS's `[touch] down` lines for the overlay.

## Not here

- E9 (bshare in Rust) is deferred with all Rust work.
- E10 (image decoders) is deferred too. Its C-only arm, written down so it isn't lost: TODO: build banana-ui with
  `-DSTBI_NEON` and `-DSTBI_MAX_DIMENSIONS=4096` (stb_image) against today's build, and compare the time to decode
  the library's box art (a fixed folder of PNGs, decoded at a pinned clock, `cpu_s` and PSS) and that every picture
  decodes to the same pixels. No script yet.

## Checking the kit on a PC

    sh tools/ab/selftest.sh

parses every script with sh, dash and busybox's ash (BUSYBOX=<path>), runs each experiment in DRY mode (a second a
phase, nothing launched or signalled) under dash and busybox ash against a fake sysfs, fake logs and a fake card with
`AB_CHANGES=1` (the settings files changed and put back for real), checks every file on the fake card and in its
`/run` comes back byte for byte after each run, after a Ctrl-C in the middle and after a kill -9 (put back by the next
run and by `restore.sh`, replayed twice, with a damaged journal), and runs ab-compare.py on made-up results that give
a PASS, a FAIL and an INSIDE-NOISE. `BB_APPLETS=1` puts busybox's applets first on PATH, as on the handheld.
