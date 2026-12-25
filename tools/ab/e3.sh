#!/bin/sh
# E3, bananad while the menu is dimmed: it used to wake every 0.2 s to read the touchscreen so a touch could light the
# panels; B (branch exp/bananad-dimmed-wake) puts the touchscreens' descriptors in its wait instead. On battery: the
# menu dims (dim_minutes set to 15 s for this run), stays dimmed for DIM_S seconds untouched (bananad's wake-ups), then
# TOUCHES taps, each after it dims again: the time from the touch to the backlight going back up.
# The flight recorder stays off for the run: recording keeps the 0.2 s reads in both arms, so its timestamps can't
# show B's path; the kit times the undim itself (a dd waiting for the touchscreen's first event, then the backlight's
# brightness read in a loop, both on the kit's clock: see undim_probe for the resolution).
# Accept: dimmed.bananad.wakes_per_min_net <= 2 (wake-ups per minute less the touches counted); every undim within
# one frame (lat.undim_ms_max <= 16.7).
#   sh e3.sh A|B <run>
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
DIM_S=${DIM_S:-200}
TOUCHES=${TOUCHES:-5}
AB_RECORDER_OK=1
AB_PLAN="Plan (on battery; this run sets bananad's dim to 15 s and the flight recorder off, and puts both back):
  1. put the handheld down: the panels dim within 15 s
  2. hands off while it stays dimmed, $DIM_S s
  3. $TOUCHES times: when told (and the power LED blinks), tap the bottom screen once on a spot that does nothing
     (an empty corner); it dims again 15 s later"
ab_begin e3 "$1" "$2" 5 "bananad while the menu is dimmed"

# the bottom panel's touchscreen: the input device whose sysfs path holds BANANA_TOUCH (run-bananads' default), else
# one named like a touchscreen
touch_dev() {
    [ -n "${AB_TOUCH_DEV:-}" ] && { echo "$AB_TOUCH_DEV"; return 0; }
    for e in "$SYS"/class/input/event*; do
        case $(readlink -f "$e/device" 2>/dev/null) in *"${BANANA_TOUCH:-fe5e0000.i2c}"*) echo "/dev/${e##*/}"; return 0 ;; esac
    done
    for e in "$SYS"/class/input/event*; do
        ab_rd n "$e/device/name"
        case $n in *[Tt]ouch*) echo "/dev/${e##*/}"; return 0 ;; esac
    done
    return 1
}
# the top panel's backlight (bananad's BL[0]), else the first
backlight() {
    for b in "$SYS/class/backlight/backlight1" "$SYS"/class/backlight/*; do
        [ -r "$b/brightness" ] && { echo "$b/brightness"; return 0; }
    done
    return 1
}
dimmed() { [ -e "$RUN/dim" ]; }
wait_dim() {
    [ "$DRY" = 1 ] && return 0
    n=$(($1 * 2))
    while [ "$n" -gt 0 ]; do dimmed && return 0; sleep 0.5; n=$((n - 1)); done
    return 1
}
# undim_probe <touch device> <backlight file>: ms from the touch's first event to the brightness changing.
# The wait for the touch costs nothing: a dd blocks on the touchscreen and the script waits for it (timeout ends it
# after PROBE_MS). The kit's clock is read when dd has returned (the first event, plus the exit and the script's wake,
# well under a millisecond) and again when the brightness is seen changed. The brightness is read back to back for the
# first SPIN_MS (25 ms, while a background sleep lives: no clock read in the loop, so no /proc/timer_list and its
# hrtimer locks), resolution well under a millisecond, which covers the 16.7 ms rule; after that every 5 ms (a sleep of
# 0.005 s, about 6-7 ms a turn with the sleep's own start on an RK3568), so a slow undim reads up to that much late.
# A brightness already changed when dd returns counts as 0.
undim_probe() {
    pdev=$1; pbl=$2
    ab_rd b0 "$pbl"
    timeout "$(( (${PROBE_MS:-30000} + 999) / 1000 ))" dd if="$pdev" of=/dev/null bs=24 count=1 2>/dev/null &
    dp=$!
    wait "$dp" || { echo NA; return 0; }
    ab_now_ms; tt=$AB_NOW
    tb=
    ab_rd b "$pbl"
    if [ "$b" = "$b0" ]; then
        spf=00$(( ${SPIN_MS:-25} % 1000 )); spf=${spf#"${spf%???}"}
        sleep "$(( ${SPIN_MS:-25} / 1000 )).$spf" 2>/dev/null & sp=$!
        while kill -0 "$sp" 2>/dev/null; do
            ab_rd b "$pbl"; [ "$b" != "$b0" ] && break
        done
        kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null
    fi
    if [ "$b" = "$b0" ]; then
        n=$(( ${PROBE_MS:-30000} / 5 ))
        while [ "$n" -gt 0 ]; do
            sleep 0.005 2>/dev/null || usleep 5000 2>/dev/null || sleep 1
            ab_rd b "$pbl"; [ "$b" != "$b0" ] && break
            n=$((n - 1))
        done
    fi
    [ "$b" != "$b0" ] && { ab_now_ms; tb=$AB_NOW; }
    if [ -n "$tb" ]; then echo $((tb - tt)); else echo NA; fi
}
# touches in a raw capture of input_event records (aarch64: 24 bytes, 12 u16 words: type at 8, code at 9, value at
# 10-11): BTN_TOUCH presses, else ABS_MT_TRACKING_ID starts
touch_downs() {
    [ -s "$1" ] || { echo 0; return 0; }
    od -An -v -tu2 "$1" | awk '{ for (i = 1; i <= NF; i++) a[n++] = $i }
        END { for (e = 0; e + 11 < n; e += 12) { t = a[e + 8]; c = a[e + 9]; v = a[e + 10]; w = a[e + 11]
                  if (t == 1 && c == 330 && v == 1 && w == 0) b++
                  if (t == 3 && c == 57 && !(v == 65535 && w == 65535)) m++ }
              print (b > 0 ? b : m + 0) }'
}

ab_bananad_conf "dim_minutes = 0.25
recorder = off"
TDEV=$(touch_dev) || TDEV=
BLF=$(backlight) || BLF=
[ -n "$TDEV" ] && ab_say "touchscreen: $TDEV" || ab_say "no touchscreen found: touches not counted, undims not timed"
ab_cue "put the handheld down: the panels dim in 15 s; touch nothing until told"
wait_dim 60 || ab_say "the panels didn't dim within 60 s (a game running? a button held?)"
CAP=
if [ -n "$TDEV" ] && [ "$DRY" != 1 ]; then cat "$TDEV" > "$AB_DIR/touch-dimmed.raw" 2>/dev/null & CAP=$!; fi
ab_phase dimmed "$DIM_S" "hands off: the panels stay dimmed"
[ -n "$CAP" ] && { kill "$CAP" 2>/dev/null; wait "$CAP" 2>/dev/null; }
# (the PC's selftest: a capture made up beforehand, to check the counting)
[ "$DRY" = 1 ] && [ -f "${AB_TOUCH_RAW_TEST:-}" ] && cp "$AB_TOUCH_RAW_TEST" "$AB_DIR/touch-dimmed.raw"
if dimmed || [ "$DRY" = 1 ]; then echo "stayed=1" > "$AB_DIR/dimmed.txt"; else echo "stayed=0" > "$AB_DIR/dimmed.txt"; fi
: > "$AB_DIR/undim-ms.txt"
ab_mark lat start
i=1
while [ "$i" -le "$TOUCHES" ]; do
    wait_dim 40 || ab_say "not dimmed again within 40 s"
    if [ -z "$TDEV" ] || [ -z "$BLF" ]; then break; fi
    ab_cue "tap the bottom screen once, on a spot that does nothing (tap $i of $TOUCHES)"
    ms=$(undim_probe "$TDEV" "$BLF")
    ab_say "undim: $ms ms"
    echo "$ms" >> "$AB_DIR/undim-ms.txt"
    i=$((i + 1))
    [ "$DRY" = 1 ] && [ "$i" -gt 2 ] && break
done
ab_mark lat end

ab_extra() {
    downs=$(touch_downs "$AB_DIR/touch-dimmed.raw")
    awk -v downs="$downs" -F= '
        $1 == "dimmed.bananad.wakes_per_s" { w = $2 } $1 == "dimmed.duration_s" { d = $2 }
        END { if (d > 0 && w != "") { printf "dimmed.bananad.wakes_per_min=%.2f\n", w * 60
                                      printf "dimmed.touch.downs=%d\n", downs
                                      n = w * 60 - downs * 60 / d; if (n < 0) n = 0
                                      printf "dimmed.bananad.wakes_per_min_net=%.2f\n", n } }' "$AB_DIR/metrics.txt" >> "$AB_DIR/metrics.txt.new"
    cat "$AB_DIR/metrics.txt.new" >> "$AB_DIR/metrics.txt"; rm -f "$AB_DIR/metrics.txt.new"
    sed 's/^/dimmed./' "$AB_DIR/dimmed.txt" >> "$AB_DIR/metrics.txt"
    grep -E '^-?[0-9]+$' "$AB_DIR/undim-ms.txt" | sort -n | awk '
        { v[n++] = $1 } END { if (!n) exit
            printf "lat.n=%d\nlat.undim_ms_median=%s\nlat.undim_ms_max=%s\n", n, (n % 2 ? v[int(n / 2)] : (v[n / 2 - 1] + v[n / 2]) / 2), v[n - 1] }' \
        >> "$AB_DIR/metrics.txt"
}
ab_finish
