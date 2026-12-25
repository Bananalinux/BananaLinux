#!/bin/sh
# The A/B kit checked on a PC, without a handheld: every script parsed by sh, dash and busybox's ash (when there),
# then run whole in DRY mode (DRY=1: a second a phase, nothing launched, asked or signalled) under dash and busybox's
# ash against a small fake sysfs (SYS), the PC's own /proc (two sleeping processes stand in for banana-ui and the
# others), fake logs and a fake card (DATA), so the sampler's CSV, the snapshots, the metrics and the summary are made
# for real. AB_CHANGES=1 makes each run change the fake card's settings files as on a handheld (bananad.conf,
# bananads.env, systems.conf and E7's wrapper, the logs E4's launches move, E8's slot, which a stand-in "game" rewrites
# mid-run): after every run every file on the fake card and in its /run must be back byte for byte, with no journal
# left. Then the same after a Ctrl-C in the middle (kill -INT, twice), and after a power cut (kill -9) put back by the
# next run's start and by restore.sh, also replayed twice (a power cut while putting back) and with a damaged journal.
# Last, ab-compare.py on result folders made up to give a PASS, a FAIL and an INSIDE-NOISE.
#   sh tools/ab/selftest.sh   BUSYBOX=<path> names a busybox; BB_APPLETS=1 puts its applets first on PATH (awk, sed,
#                             grep, od, md5sum... as on the handheld); KEEP=1 keeps the temporary folder
# It prints "selftest: N passed, M failed" and exits 1 on any failure.
K=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d /tmp/ab-selftest.XXXXXX) || exit 1
pass=0; fail=0
ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }
check() { if eval "$2"; then ok; else bad "$1"; fi; }
BB=${BUSYBOX:-}
[ -n "$BB" ] || BB=$(command -v busybox 2>/dev/null)
if [ "${BB_APPLETS:-0}" = 1 ] && [ -n "$BB" ]; then
    mkdir -p "$T/bb-bin"
    for a in $("$BB" --list); do ln -s "$BB" "$T/bb-bin/$a"; done
    PATH=$T/bb-bin:$PATH; export PATH
    echo "busybox's applets first on PATH ($("$BB" --list | wc -l) of them)"
fi
SLEEPERS=
cleanup() { for p in $SLEEPERS; do kill "$p" 2>/dev/null; done; [ "${KEEP:-0}" = 1 ] && echo "kept $T" || rm -rf "$T"; }
trap cleanup EXIT

# ---- syntax ----------------------------------------------------------------------------------------------------------
for f in "$K"/*.sh; do
    check "sh -n $f" "sh -n '$f' 2>&1"
    command -v dash >/dev/null && check "dash -n $f" "dash -n '$f' 2>&1"
    [ -n "$BB" ] && check "busybox sh -n $f" "'$BB' sh -n '$f' 2>&1"
done
check "argv-dump parses" "sh -n '$K/argv-dump'"
check "ab-compare.py compiles" "python3 -I -c 'import ast,sys; ast.parse(open(sys.argv[1]).read())' '$K/ab-compare.py'"

# ---- a fake handheld ---------------------------------------------------------------------------------------------------
fake() {    # fake <root>: the sysfs files the kit reads, as an RG DS's look (kernel 7.2, rk817, panfrost)
    S=$1/sys
    P=$S/devices/system/cpu/cpufreq/policy0
    mkdir -p "$P/stats"
    echo "408000 600000 816000 1104000 1416000 1608000 1800000 1992000" > "$P/scaling_available_frequencies"
    echo 408000 > "$P/cpuinfo_min_freq"; echo 1992000 > "$P/cpuinfo_max_freq"
    echo 1416000 > "$P/scaling_cur_freq"; echo 1992000 > "$P/scaling_max_freq"; echo 408000 > "$P/scaling_min_freq"
    echo schedutil > "$P/scaling_governor"
    printf '408000 1000\n1416000 200\n1992000 50\n' > "$P/stats/time_in_state"
    for c in 0 1 2 3; do
        for s in 0 1; do
            d=$S/devices/system/cpu/cpu$c/cpuidle/state$s
            mkdir -p "$d"
            [ $s = 0 ] && echo WFI > "$d/name" || echo cpu-sleep > "$d/name"
            echo $((1000 + c * 10 + s)) > "$d/usage"; echo $((500000 + c)) > "$d/time"
        done
    done
    for z in 0 1; do
        mkdir -p "$S/class/thermal/thermal_zone$z"
        echo 40000 > "$S/class/thermal/thermal_zone$z/temp"
    done
    echo soc-thermal > "$S/class/thermal/thermal_zone0/type"; echo gpu-thermal > "$S/class/thermal/thermal_zone1/type"
    mkdir -p "$S/class/thermal/cooling_device0"
    echo cpufreq-cpu0 > "$S/class/thermal/cooling_device0/type"; echo 0 > "$S/class/thermal/cooling_device0/cur_state"
    G=$S/class/devfreq/fde60000.gpu
    mkdir -p "$G"
    echo 200000000 > "$G/cur_freq"
    printf '     From  :   To\n           : 200000000 400000000   time(ms)\n*  200000000:         0         3      9000\n   400000000:         3         0      1000\nTotal transition : 6\n' > "$G/trans_stat"
    B=$S/class/power_supply/rk817-battery
    mkdir -p "$B" "$S/class/power_supply/rk817-charger"
    echo Battery > "$B/type"; echo 60 > "$B/capacity"; echo Discharging > "$B/status"
    echo -350000 > "$B/current_now"; echo 3800000 > "$B/voltage_now"
    echo USB > "$S/class/power_supply/rk817-charger/type"; echo 0 > "$S/class/power_supply/rk817-charger/online"
    for b in backlight0 backlight1; do
        mkdir -p "$S/class/backlight/$b"; echo 120 > "$S/class/backlight/$b/brightness"; echo 255 > "$S/class/backlight/$b/max_brightness"
    done
    mkdir -p "$S/class/leds/rgds:green:power"; echo 255 > "$S/class/leds/rgds:green:power/brightness"
    mkdir -p "$1/etc/banana" "$1/run" "$1/data/banana/logs/bananads" "$1/data/roms/gba" "$1/data/states/nds" "$1/launchers"
    echo 0.7.0 > "$1/etc/banana/version"; echo rgds-plus > "$1/etc/banana/board"
    printf 'NAME=BananaOS\nVERSION="0.7.0"\n' > "$1/etc/os-release"
    echo rom > "$1/data/roms/gba/test.gba"
    # the card's settings the runs change and put back (bananads.env and bananafront.1.log not there: put back = gone)
    printf 'dim_minutes = 2\n# the owner'"'"'s\n' > "$1/data/banana/bananad.conf"
    printf '[nds]\nrun = /usr/libexec/banana/run-nds %%ROM%%\n' > "$1/data/banana/systems.conf"
    printf 'nds_emulator = bananads\n' > "$1/data/banana/settings.conf"
    printf 'the last game'"'"'s log\n' > "$1/data/banana/logs/bananafront.log"
    # run-bananafront as far as E4 needs it: the log moved aside as the real one does, the program it was given started
    # with the arguments
    printf '#!/bin/sh\nL=$DATA/banana/logs\n[ -f "$L/bananafront.log" ] && mv -f "$L/bananafront.log" "$L/bananafront.1.log"\necho launched > "$L/bananafront.log"\nexec "$BANANAFRONT_BIN" --system "$BANANA_SYSTEM" --save-dir /data/saves/gba "$@"\n' > "$1/launchers/run-bananafront"
    chmod +x "$1/launchers/run-bananafront"
    for m in "rcS: started:0.42" "rcS: slot b booted:1.10" "rcS: data partition ready:2.35" "rcS: bananad ready:2.50" \
        "banana-ui: panels open:3.10" "banana-ui: the menu:4.00"; do
        printf '%-28s %6.2f s\n' "${m%:*}" "${m##*:}"
    done > "$1/run/boot-times"
}
now_ms() { awk '$1 == "now" && $2 == "at" { printf "%d\n", $3 / 1000000; exit }' /proc/timer_list 2>/dev/null; }
logs() {    # logs <root>: BananaFront's stats, banana-ui's overlay log (both in fake/: the "game" writes them mid-run) and
    # BananaDS's log over the next 3 minutes
    mkdir -p "$1/fake"
    n=$(now_ms); [ -n "$n" ] || n=0
    read -r up _ < /proc/uptime
    awk -v n="$n" -v u="$up" -v R="$1" 'BEGIN {
        for (i = -20; i < 1800; i++) {
            t = n + i * 100; b = u + i * 0.1
            if (i % 20 == 0) printf "%d stats fps 59.73 vblank 59.730 Hz run 4.10/4.00/6.20 ms (avg/p50/p99) cpu 31.5%% dupes 0 late 1 audio underruns 0 fill 0.50 ratio 1.00000/1.00000 dropped 0 clock 1416 input-age 7.5 ms missed 0 caught-up 0 frontend 0.900 ms/frame (copy 0.410 audio 0.050 commit 0.300) mhz 1416/1416 (avg/min) ff-late 0\n", t > R "/fake/ab-bf-stats.txt"
            printf "%.1f idle 120 touch %d %d tick 30 draw 0 comp 0 send 0 rect 0,0 0x0 gap %.1f\n", t, (i % 7 == 0), (i % 7 == 0 ? 3 + i % 5 : -1), (i % 10 == 0 ? 16.7 : 0) > R "/fake/ab-nds-perf.log"
            if (i % 5 == 0) printf "%.3f [kms] 30 frames shown in 0.50 s (60.00/s), 59.83 emulated/s: %d refreshes without a new frame, 0 dropped\n", b, (i % 150 == 0 ? 2 : 0) > R "/data/banana/logs/bananads/bananads.log"
            if (i % 5 == 0) printf "%.3f [touch] down at 10,10 on the panel: the companion overlay'"'"'s\n", b > R "/data/banana/logs/bananads/bananads.log"
            if (i > 0 && i % 150 == 0 && i <= 600) printf "%.3f [kms] kms.input: frame %d state saved to slot 3\n", b, i * 6 > R "/data/banana/logs/bananads/bananads.log"
        }
        printf "%.3f [kms] kms.input: done at frame 3601\n", u + 60 > R "/data/banana/logs/bananads/bananads.log"
    }'
    head -c 18000000 /dev/zero > "$1/data/states/nds/hg.3.mst"; head -c 393216 /dev/zero > "$1/data/states/nds/hg.3.mst.pic"
    # what the "game" saves to slot 3 in E8: the same size, other bytes
    head -c 18000000 /dev/zero | tr '\0' '\1' > "$1/fake/hg.3.mst"; head -c 393216 /dev/zero | tr '\0' '\2' > "$1/fake/hg.3.mst.pic"
    # a touch capture: two presses (BTN_TOUCH 1 and 0, twice) as aarch64 input_event records
    python3 -I -c 'import struct,sys
f = open(sys.argv[1], "wb")
for v in (1, 0, 1, 0):
    f.write(struct.pack("<qqHHi", 1, 2, 1, 330, v)); f.write(struct.pack("<qqHHi", 1, 2, 0, 0, 0))' "$1/touch.raw"
    head -c 24 /dev/zero > "$1/touch.bin"
}

# the counters move while the runs go: cpuidle, time_in_state and the GPU's trans_stat a little every 0.3 s
ticker() {
    i=0
    while :; do
        i=$((i + 1))
        for R in "$T"/*/; do
            S=$R/sys
            [ -d "$S" ] || continue
            printf '408000 %d\n1416000 %d\n1992000 50\n' $((1000 + i * 20)) $((200 + i * 10)) > "$S/devices/system/cpu/cpufreq/policy0/stats/time_in_state"
            printf '     From  :   To\n           : 200000000 400000000   time(ms)\n*  200000000:         0         3      %d\n   400000000:         3         0      %d\nTotal transition : 6\n' \
                $((9000 + i * 200)) $((1000 + i * 100)) > "$S/class/devfreq/fde60000.gpu/trans_stat"
            for st in "$S"/devices/system/cpu/cpu*/cpuidle/state*; do echo $((1000 + i * 7)) > "$st/usage"; echo $((500000 + i * 90000)) > "$st/time"; done
        done 2>/dev/null
        sleep 0.3
    done
}
ticker & SLEEPERS="$SLEEPERS $!"
sleep 600 & SLEEPERS="$SLEEPERS $!"; P1=$!
sleep 600 & SLEEPERS="$SLEEPERS $!"; P2=$!
FAKE="banana-ui=$P1 bananad=$P2 bananafront=$P2 bananads=$P2"

metric() { grep -h "^$2=" "$1"/*/metrics.txt 2>/dev/null | tail -n 1 | cut -d= -f2; }
# tree_sum <root>: every folder and file of the fake card (but the results' folder) and of its /run: path, kind, mode
# bits that matter, md5
tree_sum() {
    find "$1/data" "$1/run" -path "$1/data/banana/ab" -prune -o -print | sort | while IFS= read -r f; do
        if [ -d "$f" ]; then echo "d $f"
        else x=-; [ -x "$f" ] && x=x; echo "f $x $(md5sum < "$f" | cut -c1-32) $f"; fi
    done
}
# SIGINT back to its default for a run started in the background (a shell's background job starts with it ignored,
# and a script can't trap a signal ignored from its start)
PYDFL='import os,signal,sys
signal.signal(signal.SIGINT, signal.SIG_DFL)
os.execvp(sys.argv[1], sys.argv[1:])'

shells="sh"
command -v dash >/dev/null && shells="dash"
[ -n "$BB" ] && shells="$shells bb"
for sh in $shells; do
    R=$T/$sh
    fake "$R"; logs "$R"
    case $sh in bb) SH="$BB sh" ;; *) SH=$sh ;; esac
    O=$R/data/banana/ab
    TS=$T/tree-$sh
    # the environment of a run: DRY, the files changed and put back for real, against the fake handheld
    runenv() {
        env DRY=1 AB_CHANGES=1 SYS="$R/sys" PROC=/proc ETC="$R/etc" RUN="$R/run" DATA="$R/data" LAUNCHERS="$R/launchers" \
            AB_FAKE_PIDS="$FAKE" NDS_ROM=/data/roms/nds/hg.nds AB_TOUCH_DEV="$R/touch.bin" PROBE_MS=3000 \
            AB_TOUCH_RAW_TEST="$R/touch.raw" "$@"
    }
    # (in the background: exec, so that $! is the script's own pid, not a subshell's, for kill -INT and kill -9)
    runenv_bg() { exec env DRY=1 AB_CHANGES=1 SYS="$R/sys" PROC=/proc ETC="$R/etc" RUN="$R/run" DATA="$R/data" \
        LAUNCHERS="$R/launchers" AB_FAKE_PIDS="$FAKE" NDS_ROM=/data/roms/nds/hg.nds AB_TOUCH_DEV="$R/touch.bin" \
        PROBE_MS=3000 "$@"; }
    run() {    # run <script> <args...>: in DRY mode against the fake handheld; then the card checked byte for byte
        tree_sum "$R" > "$TS.before"
        # shellcheck disable=SC2086
        runenv $SH "$K/$@" > "$R/out-$1-$3.txt" 2>&1
        _rc=$?
        [ -n "$HELPER" ] && { wait "$HELPER"; HELPER=; }
        tree_sum "$R" > "$TS.after"
        check "$sh $1 $2 $3: the card and /run back byte for byte ($(diff "$TS.before" "$TS.after" 2>&1 | grep '^[<>+-][^-+]' | head -n 3 | tr '\n' ' '))" \
            "cmp -s '$TS.before' '$TS.after'"
        check "$sh $1 $2 $3: no journal left" "[ ! -e '$O/.pending' ] && [ ! -e '$O/.pending.d' ]"
        return $_rc
    }
    # at_phase <exp> <arm>-<run> <phase> <command>: in the background, the command once that run's phase has started
    # (the "game" writing its files); run waits for it
    HELPER=
    at_phase() {
        ( n=0
          while ! grep -qs "^$3 start" "$O/$1/$2"-*/markers.txt && [ $n -lt 300 ]; do sleep 0.1; n=$((n + 1)); done
          eval "$4" ) &
        HELPER=$!
    }
    wait_phase() {    # wait_phase <exp> <arm>-<run> <phase>
        n=0; while ! grep -qs "^$3 start" "$O/$1/$2"-*/markers.txt && [ $n -lt 600 ]; do sleep 0.05; n=$((n + 1)); done
    }
    for e in e0 e1 e2 e5 e6 e7 e8; do
        case $e in
        e5) at_phase e5 A-1 closed "cp '$R/fake/ab-nds-perf.log' '$R/run/ab-nds-perf.log'" ;;
        e7) at_phase e7 A-1 game "cp '$R/fake/ab-bf-stats.txt' '$R/run/ab-bf-stats.txt'" ;;
        e8) at_phase e8 A-1 game "cp '$R/fake/hg.3.mst' '$R/fake/hg.3.mst.pic' '$R/run/' && mv -f '$R/run/hg.3.mst' '$R/run/hg.3.mst.pic' '$R/data/states/nds/'" ;;
        esac
        run $e.sh A 1; rc=$?
        check "$sh $e: exits 0 ($(tail -n 3 "$R/out-$e.sh-1.txt" 2>/dev/null | tr '\n' ' '))" "[ $rc -eq 0 ]"
        d=$(ls -d "$O/$e"/A-1-* 2>/dev/null | head -n 1)
        check "$sh $e: a result folder" "[ -d '$d' ]"
        check "$sh $e: summary.txt" "[ -s '$d/summary.txt' ]"
        check "$sh $e: samples.csv has a line besides its header" "[ \$(wc -l < '$d/samples.csv') -ge 2 ]"
        check "$sh $e: meta says complete, valid and restored" "grep -q '^complete=1' '$d/meta.txt' && grep -q '^valid=1' '$d/meta.txt' && ! grep -q '^restored=0' '$d/meta.txt'"
        check "$sh $e: banana-ui's wake-ups counted" "grep -q 'banana-ui.wakes_per_s=' '$d/metrics.txt' && grep -q 'banana-ui.threads_gone=0' '$d/metrics.txt'"
        check "$sh $e: cpuidle and the GPU in the metrics" "grep -q 'idle.cpu-sleep.time_pct=' '$d/metrics.txt' && grep -q 'sys.gpu_mean_mhz=' '$d/metrics.txt'"
        check "$sh $e: battery figures valid at 60%, discharging" "grep -q 'batt.valid=1' '$d/metrics.txt' && grep -q 'batt.mean_mw=1330.0' '$d/metrics.txt'"
    done
    check "$sh e1: the questions left for checks.txt" "grep -q '^check.sounds_ok=unknown' $O/e1/*/metrics.txt"
    check "$sh e2: game and idle phases" "grep -q '^game.banana-ui.wakes_per_s=' $O/e2/*/metrics.txt && grep -q '^idle.banana-ui.wakes_per_s=' $O/e2/*/metrics.txt"
    check "$sh e5: touch ages from banana-ui's overlay log" "grep -q '^open.touch.age_ms_p95=' $O/e5/*/metrics.txt && [ -s \"\$(ls -d $O/e5/A-1-*)/nds-perf.log\" ]"
    check "$sh e5: BananaDS's overlay touches" "grep -q '^closed.touch.bds_downs=[1-9]' $O/e5/*/metrics.txt"
    check "$sh e5: bananads.env made for the run" "grep -q 'BANANADS_KMS_STATS=60' $O/e5/*/console.txt"
    check "$sh e6: the clock pinned and put back" "grep -q '^pinned_khz=1416000' $O/e6/*/meta.txt && grep -q '^game.pinned_ok=1' $O/e6/*/metrics.txt && [ \"\$(cat $R/sys/devices/system/cpu/cpufreq/policy0/scaling_governor)\" = schedutil ] && [ \"\$(cat $R/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq)\" = 1992000 ]"
    check "$sh e7: BananaFront's stats read" "grep -q '^game.bf.copy_ms=0.410' $O/e7/*/metrics.txt && grep -q '^game.bananafront.cpu_pct_x_mhz=' $O/e7/*/metrics.txt"
    check "$sh e7: systems.conf and the wrapper were changed, then put back" "grep -q 'put back: .*/systems.conf' $O/e7/*/console.txt && grep -q 'removed: .*/ab-kit/wrap/run-bananafront' $O/e7/*/console.txt"
    check "$sh e8: four saves, the repeats in the windows around them (2 each)" "[ \"\$(metric '$O/e8' saves.count)\" = 4 ] && [ \"\$(metric '$O/e8' saves.repeats)\" = 8 ]"
    check "$sh e8: the slot file's size, and the game's save in it before the put back" "[ \"\$(metric '$O/e8' saves.state_bytes)\" = 18000000 ] && [ \"\$(metric '$O/e8' saves.state_md5)\" = \"\$(md5sum < '$R/fake/hg.3.mst' | cut -c1-12)\" ]"
    check "$sh e8: slot 3 and bananads.env put back" "grep -q 'put back: .*/hg.3.mst\$' $O/e8/*/console.txt && grep -q 'removed: .*/bananads.env' $O/e8/*/console.txt"
    # E8 refuses without a .nds named (a game started by hand: its slot wouldn't be copied aside)
    runenv NDS_ROM= $SH "$K/e8.sh" A 5 > "$R/out-e8-nonds.txt" 2>&1; rc=$?
    check "$sh e8: refuses without NDS_ROM" "[ $rc -eq 2 ] && grep -q 'NDS_ROM=.* is needed' '$R/out-e8-nonds.txt' && ! ls -d $O/e8/A-5-* >/dev/null 2>&1"
    runenv NDS_ROM=/data/roms/nds/hg.zip $SH "$K/e8.sh" A 5 > "$R/out-e8-zip.txt" 2>&1; rc=$?
    check "$sh e8: refuses a zipped game" "[ $rc -eq 2 ] && grep -q \"isn't a .nds\" '$R/out-e8-zip.txt'"
    # E3: the backlight comes up a moment after the probe starts (the fake touch file answers dd at once)
    ( n=0; while ! grep -qs 'tap 1 of' "$O"/e3/*/console.txt && [ $n -lt 300 ]; do sleep 0.1; n=$((n + 1)); done
      sleep 1; echo 200 > "$R/sys/class/backlight/backlight1/brightness" ) &
    run e3.sh A 1; rc=$?
    check "$sh e3: exits 0" "[ $rc -eq 0 ]"
    check "$sh e3: an undim timed (hundreds of ms: the backlight changes a second after the cue, whose blinks take 0.6 s)" "grep -Eq '^lat.undim_ms_max=[1-9][0-9][0-9][0-9]?\$' $O/e3/*/metrics.txt"
    check "$sh e3: two touches counted in the capture" "grep -q '^dimmed.touch.downs=2' $O/e3/*/metrics.txt && grep -q '^dimmed.bananad.wakes_per_min_net=' $O/e3/*/metrics.txt"
    check "$sh e3: bananad.conf changed for the run and put back" "grep -q 'put back: .*/bananad.conf' $O/e3/*/console.txt"
    echo 120 > "$R/sys/class/backlight/backlight1/brightness"
    run e4.sh A 1
    check "$sh e4: launches timed" "grep -q '^launch.n=20' $O/e4/A-1-*/metrics.txt && grep -q '^launch.median_ms=' $O/e4/A-1-*/metrics.txt"
    check "$sh e4: the arguments recorded" "grep -qx -- '--save-dir' $O/e4/A-1-*/argv.txt && grep -q '^launch.argv_md5=' $O/e4/A-1-*/metrics.txt"
    check "$sh e4: the logs the launches moved put back" "grep -q 'removed: .*/bananafront.1.log' $O/e4/A-1-*/console.txt"
    # DRY alone (AB_CHANGES not set): no launch, nothing on the card touched
    tree_sum "$R" > "$TS.before"
    env DRY=1 SYS="$R/sys" PROC=/proc ETC="$R/etc" RUN="$R/run" DATA="$R/data" LAUNCHERS="$R/launchers" AB_FAKE_PIDS="$FAKE" \
        $SH "$K/e4.sh" A 3 > "$R/out-e4-dry.txt" 2>&1; rc=$?
    tree_sum "$R" > "$TS.after"
    check "$sh e4 DRY: no launch, no journal, nothing changed" "[ $rc -eq 0 ] && ! grep -q '^launch.n=' $O/e4/A-3-*/metrics.txt && grep -q 'would launch' '$R/out-e4-dry.txt' && cmp -s '$TS.before' '$TS.after' && [ ! -e '$O/.pending' ]"
    run e4.sh B 2 boot
    check "$sh e4 boot: milestones" "grep -q '^boot.slot_to_data_s=1.25' $O/e4/B-2-*/metrics.txt && grep -q '^boot.banana_ui_the_menu_s=4.00' $O/e4/B-2-*/metrics.txt"
    # a hot run is thrown out: a cooling device in use
    echo 1 > "$R/sys/class/thermal/cooling_device0/cur_state"
    run e0.sh A 2
    check "$sh e0: a throttled run marked invalid" "grep -q '^valid=0' $O/e0/A-2-*/meta.txt"
    echo 0 > "$R/sys/class/thermal/cooling_device0/cur_state"
    # ...and one whose CPU limit fell within a phase, with no cooling device engaged (the governor left alone)
    ( wait_phase e0 A-3 menu; sleep 0.4; echo 1416000 > "$R/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq" ) &
    AB_SAMPLE_S=0.2; export AB_SAMPLE_S
    run e0.sh A 3
    unset AB_SAMPLE_S
    check "$sh e0: a run whose max clock fell marked invalid" "grep -q '^valid=0' $O/e0/A-3-*/meta.txt && grep -q '^menu.cpu_max_dropped=1' $O/e0/A-3-*/metrics.txt"
    echo 1992000 > "$R/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq"
    # the pre-flight: a charger plugged in stops the run (exit 3) unless FORCE=1; the brightness reference isn't set
    echo 1 > "$R/sys/class/power_supply/rk817-charger/online"
    rm -f "$O/e1/brightness.ref"
    run e1.sh A 3; rc=$?
    check "$sh pre-flight: refuses on the charger" "[ $rc -eq 3 ] && grep -q 'FAIL  battery: a charger' '$R/out-e1.sh-3.txt'"
    check "$sh pre-flight: a refused run sets no brightness reference" "[ ! -e '$O/e1/brightness.ref' ]"
    echo 0 > "$R/sys/class/power_supply/rk817-charger/online"
    check "$sh: no usage error with a bad arm" "! $SH '$K/e1.sh' C 1 > /dev/null 2>&1"

    # ---- interrupted runs ------------------------------------------------------------------------------------------
    BASE=$T/tree-$sh.base
    tree_sum "$R" > "$BASE"
    # Ctrl-C in the middle of E7 (systems.conf, the wrapper and its folder, the stats file), twice: the second lands
    # while it puts things back
    runenv_bg python3 -I -c "$PYDFL" $SH "$K/e7.sh" A 7 > "$R/out-e7-int.txt" 2>&1 &
    pid=$!
    wait_phase e7 A-7 game
    cp "$R/fake/ab-bf-stats.txt" "$R/run/ab-bf-stats.txt"
    check "$sh INT: systems.conf changed while E7 runs" "grep -q 'tools/ab e7' '$R/data/banana/systems.conf' && [ -x '$R/data/banana/ab-kit/wrap/run-bananafront' ]"
    kill -INT "$pid"; sleep 0.2; kill -INT "$pid" 2>/dev/null
    wait "$pid"; rc=$?
    tree_sum "$R" > "$TS.after"
    check "$sh INT: E7 stopped (130), marked unfinished" "[ $rc -eq 130 ] && grep -q '^complete=0' $O/e7/A-7-*/meta.txt"
    check "$sh INT: everything back byte for byte, no journal ($(diff "$BASE" "$TS.after" | grep '^[<>+-][^-+]' | head -n 3 | tr '\n' ' '))" \
        "cmp -s '$BASE' '$TS.after' && [ ! -e '$O/.pending' ] && [ ! -e '$O/.pending.d' ]"
    # a power cut in the middle of E8 (kill -9: no trap runs): the changes stay, the journal says how to undo them...
    runenv_bg $SH "$K/e8.sh" A 8 > "$R/out-e8-kill.txt" 2>&1 &
    pid=$!
    wait_phase e8 A-8 game
    cp "$R/fake/hg.3.mst" "$R/data/states/nds/hg.3.mst"
    kill -9 "$pid"; wait "$pid" 2>/dev/null
    sleep 1.5    # (the sampler notices its parent is gone)
    check "$sh kill -9: E8's changes left, with a journal" "grep -q 'BANANADS_KMS_INPUT=' '$R/data/banana/bananads.env' && [ -s '$O/.pending' ] && grep -q '^file .*/hg.3.mst\$' '$O/.pending'"
    # ...and the next run puts them back before it starts
    runenv $SH "$K/e0.sh" A 9 > "$R/out-e0-replay.txt" 2>&1; rc=$?
    tree_sum "$R" > "$TS.after"
    check "$sh kill -9: the next run replays the journal first ($(diff "$BASE" "$TS.after" | grep '^[<>+-][^-+]' | head -n 3 | tr '\n' ' '))" \
        "[ $rc -eq 0 ] && cmp -s '$BASE' '$TS.after' && [ ! -e '$O/.pending' ] && grep -q '^replayed_journal=1' $O/e0/A-9-*/meta.txt"
    # a power cut in the middle of E3 (bananad.conf), put back by restore.sh...
    runenv_bg $SH "$K/e3.sh" A 8 > "$R/out-e3-kill.txt" 2>&1 &
    pid=$!
    wait_phase e3 A-8 dimmed
    kill -9 "$pid"; wait "$pid" 2>/dev/null
    sleep 1.5
    check "$sh kill -9: bananad.conf left changed" "grep -q 'dim_minutes = 0.25' '$R/data/banana/bananad.conf'"
    cp "$O/.pending" "$T/pending-$sh"; cp -R "$O/.pending.d" "$T/pending.d-$sh"
    runenv $SH "$K/restore.sh" > "$R/out-restore-1.txt" 2>&1; rc=$?
    tree_sum "$R" > "$TS.after"
    check "$sh restore.sh: puts back a power cut's changes" "[ $rc -eq 0 ] && cmp -s '$BASE' '$TS.after' && [ ! -e '$O/.pending' ] && [ ! -e '$O/.pending.d' ]"
    # ...again with the same journal (a power cut after the files went back, before the journal was deleted), its last
    # line cut short by the power cut (it names a file that must not be touched), and a line naming a path off the card
    cp "$T/pending-$sh" "$O/.pending"; cp -R "$T/pending.d-$sh" "$O/.pending.d"
    echo keep > "$T/outside-$sh"
    printf 'none 98 %s\n' "$T/outside-$sh" >> "$O/.pending"
    printf 'none 99 %s' "$R/data/banana/settings.conf" >> "$O/.pending"
    runenv $SH "$K/restore.sh" > "$R/out-restore-2.txt" 2>&1; rc=$?
    tree_sum "$R" > "$TS.after"
    check "$sh restore.sh: a second replay of the same journal changes nothing, a cut line and a path off the card left alone" \
        "[ $rc -eq 0 ] && cmp -s '$BASE' '$TS.after' && [ -s '$T/outside-$sh' ] && [ -s '$R/data/banana/settings.conf' ] && [ ! -e '$O/.pending' ]"
    runenv $SH "$K/restore.sh" > "$R/out-restore-3.txt" 2>&1; rc=$?
    check "$sh restore.sh: nothing to put back" "[ $rc -eq 0 ] && grep -q 'nothing to put back' '$R/out-restore-3.txt'"
    # a journal whose run is still going is left alone
    sh -c 'sleep 20; :' e5.sh & owner=$!
    mkdir -p "$O/.pending.d"; printf 'owner %s\nnone 1 %s\n' "$owner" "$R/data/banana/bananad.conf" > "$O/.pending"
    runenv $SH "$K/restore.sh" > "$R/out-restore-4.txt" 2>&1; rc=$?
    check "$sh restore.sh: a running run's journal left alone" "[ $rc -eq 2 ] && [ -s '$R/data/banana/bananad.conf' ] && [ -e '$O/.pending' ]"
    runenv $SH "$K/e0.sh" A 10 > "$R/out-e0-busy.txt" 2>&1; rc=$?
    check "$sh a run refuses to start while another's journal is live" "[ $rc -eq 2 ] && [ -s '$R/data/banana/bananad.conf' ]"
    kill "$owner" 2>/dev/null; wait "$owner" 2>/dev/null
    rm -rf "$O/.pending" "$O/.pending.d"
done

# ---- ab-compare.py on made-up results ----------------------------------------------------------------------------
C=$T/cmp
mk() {    # mk <exp> <arm> <run> <day-hour> <key=value>...
    d=$C/$1/$2-$3-$4; mkdir -p "$d"
    printf 'exp=%s\narm=%s\nrun=%s\nboard=rgds-plus\nbuild_id=%s\nstarted=2026-12-26T%s\ncomplete=1\nvalid=1\nwifi=off\n' \
        "$1" "$2" "$3" "build$2" "$4" > "$d/meta.txt"
    shift 4
    : > "$d/metrics.txt"
    for kv in "$@"; do echo "$kv" >> "$d/metrics.txt"; done
}
# E2: game wake-ups well down (PASS); idle wake-ups the same within the A/A and B/B spread (INSIDE-NOISE)
mk e2 A 1 10:00 game.banana-ui.wakes_per_s=10.0 idle.banana-ui.wakes_per_s=10.0
mk e2 B 2 10:10 game.banana-ui.wakes_per_s=2.0 idle.banana-ui.wakes_per_s=10.2
mk e2 B 3 10:20 game.banana-ui.wakes_per_s=2.2 idle.banana-ui.wakes_per_s=10.3
mk e2 A 4 10:30 game.banana-ui.wakes_per_s=10.4 idle.banana-ui.wakes_per_s=10.5
# E6: banana-ui's CPU time up beyond the noise (FAIL)
mk e6 A 1 11:00 game.banana-ui.cpu_s=5.0 game.pinned_ok=1
mk e6 B 2 11:10 game.banana-ui.cpu_s=6.0 game.pinned_ok=1
mk e6 B 3 11:20 game.banana-ui.cpu_s=6.1 game.pinned_ok=1
mk e6 A 4 11:30 game.banana-ui.cpu_s=5.1 game.pinned_ok=1
# E4: launches halved (PASS), the same arguments (PASS); a throttled run left out
mk e4 A 1 12:00 launch.median_ms=180 launch.argv_md5=abc
mk e4 B 2 12:10 launch.median_ms=80 launch.argv_md5=abc
mk e4 B 3 12:20 launch.median_ms=85 launch.argv_md5=abc
mk e4 A 4 12:30 launch.median_ms=175 launch.argv_md5=abc
mk e4 A 5 12:40 launch.median_ms=999 launch.argv_md5=abc
sed -i 's/^valid=1/valid=0/' "$C"/e4/A-5-*/meta.txt
# E8: one repeat around a save in a B run (FAIL by the zero rule)
mk e8 A 1 13:00 saves.repeats=6 saves.state_bytes=18000000
mk e8 B 2 13:10 saves.repeats=0 saves.state_bytes=18000000
mk e8 B 3 13:20 saves.repeats=1 saves.state_bytes=18000000
mk e8 A 4 13:30 saves.repeats=5 saves.state_bytes=18000000
# E1: the answers filled in by hand in checks.txt after the runs (metrics.txt still says unknown); a thread gone
mk e1 A 1 14:00 idle.banana-ui.wakes_per_s=5.0 check.sounds_ok=unknown
mk e1 B 2 14:10 idle.banana-ui.wakes_per_s=1.0 check.sounds_ok=unknown idle.banana-ui.threads_gone=2
mk e1 B 3 14:20 idle.banana-ui.wakes_per_s=1.1 check.sounds_ok=unknown
mk e1 A 4 14:30 idle.banana-ui.wakes_per_s=5.2 check.sounds_ok=unknown
for d in "$C"/e1/B-*; do echo sounds_ok=1 > "$d/checks.txt"; done
# E5: the touch age a little up, inside the floor: "not worse" passes
mk e5 A 1 15:00 open.touch.age_ms_p95=10 closed.banana-ui.wakes_per_s=100
mk e5 B 2 15:10 open.touch.age_ms_p95=11 closed.banana-ui.wakes_per_s=5
mk e5 B 3 15:20 open.touch.age_ms_p95=13 closed.banana-ui.wakes_per_s=6
mk e5 A 4 15:30 open.touch.age_ms_p95=12 closed.banana-ui.wakes_per_s=104
python3 -I "$K/ab-compare.py" "$C" > "$T/compare.txt" 2>&1; rc=$?
check "compare: runs" "[ $rc -eq 0 ]"
check "compare: E2 game wake-ups PASS" "grep -E '^ +game.banana-ui.wakes_per_s .* PASS \[lower\]' '$T/compare.txt' >/dev/null"
check "compare: E2 idle wake-ups INSIDE-NOISE" "grep -E '^ +idle.banana-ui.wakes_per_s .* INSIDE-NOISE' '$T/compare.txt' >/dev/null"
check "compare: E6 CPU time FAIL" "grep -E '^ +game.banana-ui.cpu_s .* FAIL \[lower\]' '$T/compare.txt' >/dev/null"
check "compare: E4 launch halved PASS" "grep -E '^ +launch.median_ms .* PASS \[drop:50\]' '$T/compare.txt' >/dev/null"
check "compare: E4 arguments the same" "grep -E '^ +launch.argv_md5 .* PASS \[equal\]' '$T/compare.txt' >/dev/null"
check "compare: E4 the throttled run left out" "grep -q 'left out: 2 values from runs throttled' '$T/compare.txt'"
check "compare: E8 a repeat in B FAIL" "grep -E '^ +saves.repeats .* FAIL \[zero\]' '$T/compare.txt' >/dev/null"
check "compare: the A B B A order shown" "grep -q 'order by start: A1 B2 B3 A4' '$T/compare.txt'"
check "compare: E1 answers filled in checks.txt after the run count" "grep -E '^ +check.sounds_ok .* PASS \[true\]' '$T/compare.txt' >/dev/null"
check "compare: E1 a run with a thread gone mid-phase flagged" "grep -q 'WARN: run B2 lost threads mid-phase.*idle.banana-ui=2' '$T/compare.txt'"
check "compare: E5 touch age up inside the floor passes (not worse)" "grep -E '^ +open.touch.age_ms_p95 .* PASS \(inside noise\) \[notup\]' '$T/compare.txt' >/dev/null"
# ...and on the DRY runs above (E0's spread as the floor for one-run arms; nothing to fail, only to read)
python3 -I "$K/ab-compare.py" "$T"/*/data/banana/ab --all > "$T/compare-dry.txt" 2>&1; rc=$?
check "compare: reads the DRY runs" "[ $rc -eq 0 ] && grep -q '== e3 on rgds-plus' '$T/compare-dry.txt'"
sed -n '/== e2 on/,/^$/p' "$T/compare.txt"
sed -n '/== e6 on/,/^$/p' "$T/compare.txt"
tail -n 1 "$T/compare.txt"
echo "selftest: $pass passed, $fail failed"
[ "$fail" = 0 ]
