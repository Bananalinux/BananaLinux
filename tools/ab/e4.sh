#!/bin/sh
# E4, the launch scripts' forks: busybox running its own commands without a PATH search or an exec (PREFER_APPLETS,
# SH_STANDALONE: branch exp/busybox-standalone), the settings read in one awk in run-bananafront and run-retroarch, and
# data-layout's folders made in one mkdir (branch exp/launch-forks).
#   sh e4.sh A|B <run>          20 launches of run-bananafront with BANANAFRONT_BIN=/bin/true (nothing starts), each
#                               timed; then one with a stand-in that writes the arguments it got (they must be the same
#                               in A and B)
#   sh e4.sh A|B <boot> boot    after a cold boot (power off, then on): /run/banana/boot-times' milestones. 5 boots
#                               per arm, numbered 1-5
# Accept: launch.median_ms down by half or more; launch.argv_md5 the same in every run; boot.rcs_data_partition_ready_s
# and boot.slot_to_data_s earlier.
# The launches run the launcher for real on the card: gba-seed and saves-flat look at the saves, ra-coreopts writes the
# game's core options, and each launch moves bananafront.log to bananafront.1.log (both are journaled first and put
# back, after a power cut too). Use a GBA game whose saves you don't mind being looked at (E4_ROM; else the first one
# in /data/roms/gba). DRY=1 launches nothing (AB_CHANGES=1 launches, as the selftest does against its fake launcher).
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
AB_MODE=${3:-launch}
N=${LAUNCHES:-20}

if [ "$AB_MODE" = boot ]; then
    AB_PREFLIGHT=light
    AB_PLAN="Run this right after a cold boot (hold power to turn it off, turn it on, wait for the menu, then run it).
Keep everything else the same for every boot: the card, Wi-Fi's setting, nothing plugged in."
    ab_begin e4 "$1" "$2" 1 "boot milestones"
    read -r up rest < "$PROC/uptime"
    echo "uptime_at_read_s=$up" >> "$AB_DIR/meta.txt"
    [ "${up%.*}" -gt 600 ] && ab_say "WARN: up for ${up%.*} s: is this right after a boot? (the boot's times are kept anyway)"
    cp "$RUN/boot-times" "$AB_DIR/boot-times.txt" 2>/dev/null || ab_die "no $RUN/boot-times"
    ab_extra() {
        # "%-28s %6.2f s" lines (rcS's mark, banana-ui's bootMark); the slot's letter left out of its name
        awk '{ v = $(NF - 1); if (v !~ /^[0-9.]+$/) next
               k = tolower(substr($0, 1, 28)); sub(/ +$/, "", k); sub(/slot [a-z0-9]+ booted/, "slot booted", k)
               gsub(/[^a-z0-9]+/, "_", k); sub(/^_/, "", k); sub(/_$/, "", k)
               if (!(k in t)) t[k] = v }
             END { for (k in t) printf "boot.%s_s=%s\n", k, t[k]
                   if (("rcs_slot_booted" in t) && ("rcs_data_partition_ready" in t))
                       printf "boot.slot_to_data_s=%.2f\n", t["rcs_data_partition_ready"] - t["rcs_slot_booted"] }' \
            "$AB_DIR/boot-times.txt" >> "$AB_DIR/metrics.txt"
    }
    ab_finish
    exit 0
fi

AB_NEED_BATTERY=0
ROM=${E4_ROM:-}
if [ -z "$ROM" ]; then
    for f in "$DATA"/roms/gba/*.gba; do [ -f "$f" ] && { ROM=$f; break; }; done
fi
AB_PLAN="Plan (nothing to do: the handheld sits in the menu):
  $N launches of run-bananafront gpsp ${ROM:-<no GBA game found>} with BANANAFRONT_BIN=/bin/true, the CPU clock pinned
  (PIN_KHZ), each timed on the kit's clock; then one launch that records the arguments"
ab_begin e4 "$1" "$2" 2 "launch time"
[ -n "$ROM" ] && [ -f "$ROM" ] || ab_die "no GBA game: E4_ROM=<path to a .gba>"
L=$DATA/banana/logs
if [ "$AB_CHANGES" = 1 ]; then
    for f in bananafront.log bananafront.1.log; do ab_j_file "$L/$f"; done
fi
[ "${PIN:-1}" = 1 ] && ab_pin
TRUE=/bin/true; [ -x "$TRUE" ] || TRUE=$(command -v true)
launch() {    # launch <bananafront stand-in>: as banana-ui starts it with the game panel (a lease: no panel of its own)
    BANANAFRONT_BIN=$1 BANANA_SYSTEM=gba BANANA_ROM="$ROM" BANANA_DRM_LEASE_FD=9 "$LAUNCHERS/run-bananafront" gpsp "$ROM" \
        < /dev/null > /dev/null 2>&1
}
: > "$AB_DIR/launch-ms.txt"
[ "$AB_CHANGES" = 1 ] || ab_say "(DRY) would launch run-bananafront $N times"
ab_mark launch start
# (the launcher as banana-ui starts it: with SIGPIPE at its default, not ignored as the kit has it from ab_begin on;
# nothing is printed inside the loop)
if [ "$AB_CHANGES" = 1 ]; then
    trap - PIPE
    i=1
    while [ "$i" -le "$N" ]; do
        ab_now_ms; t0=$AB_NOW
        launch "$TRUE"
        ab_now_ms
        echo $((AB_NOW - t0)) >> "$AB_DIR/launch-ms.txt"
        i=$((i + 1))
    done
    trap '' PIPE
fi
ab_mark launch end
ab_say "launch times (ms): $(tr '\n' ' ' < "$AB_DIR/launch-ms.txt")"
# the arguments: the stand-in has to be executable, and the card's partition may not say so
if [ "$AB_CHANGES" = 1 ]; then
    ab_j_file "$RUN/ab-argv-dump"
    mkdir -p "$RUN" && cp "$AB_KIT/argv-dump" "$RUN/ab-argv-dump" && chmod +x "$RUN/ab-argv-dump"
    export AB_ARGV_OUT="$AB_DIR/argv.txt"
    trap - PIPE
    launch "$RUN/ab-argv-dump"
    trap '' PIPE
    unset AB_ARGV_OUT
    rm -f "$RUN/ab-argv-dump"
fi
ab_extra() {
    sort -n "$AB_DIR/launch-ms.txt" | awk '{ v[n++] = $1 } END { if (!n) exit
        printf "launch.n=%d\nlaunch.median_ms=%s\nlaunch.min_ms=%s\nlaunch.max_ms=%s\n", n,
            (n % 2 ? v[int(n / 2)] : (v[n / 2 - 1] + v[n / 2]) / 2), v[0], v[n - 1] }' >> "$AB_DIR/metrics.txt"
    if [ -s "$AB_DIR/argv.txt" ]; then
        # (the ROM's path is the same in both arms; the run's own folder isn't in the arguments)
        echo "launch.argv_md5=$(md5sum < "$AB_DIR/argv.txt" | cut -c1-12)" >> "$AB_DIR/metrics.txt"
    fi
    echo "launch.clock=$AB_CLOCK" >> "$AB_DIR/metrics.txt"
}
ab_finish
