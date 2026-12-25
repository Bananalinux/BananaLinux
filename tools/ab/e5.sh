#!/bin/sh
# E5, the DS companion overlay's doorbell: banana-ui's overlay loop looks at the shared overlay file every 8 ms while
# it's closed and every 4 ms while it's open (ui/src/nds/overlay.cpp:519), because bovl/bcomp have no wake-up; B rings
# a doorbell (eventfd/futex) from BananaDS instead. 3 minutes of a DS Pokemon game with the companion on: the overlay
# closed, then open and tapped. banana-ui's and BananaDS's wake-ups, the age of a touch when banana-ui read it, and
# the touches BananaDS saw.
# Accept: closed.banana-ui.wakes_per_s down by 90% or more; closed.bananads.wakes_per_s not up by more than banana-ui's
# drop; open.touch.age_ms_p95 not worse; open.touch.bds_downs about the taps you made.
# Until B is written this measures A (the baseline).
#   sh e5.sh A|B <run>     NDS_ROM=<path> starts the game through the menu
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
CLOSED_S=${CLOSED_S:-90}
OPEN_S=${OPEN_S:-90}
AB_PLAN="Plan (the DS companion on; the same game, save and spot every run):
  1. a DS Pokemon game starts (NDS_ROM, or you start it); load your save and stand still in the overworld
  2. the overlay closed, hands off, $CLOSED_S s
  3. when told, tap the companion icon to open the overlay
  4. the overlay open: tap it about once every 3 seconds (20-30 taps), the same way every run, $OPEN_S s"
ab_begin e5 "$1" "$2" 4 "the DS companion overlay's doorbell"
# banana-ui's overlay log (a line per loop turn that did work: touches and their age, pictures), named by
# /run/banana/nds-perflog when the game starts; kept on /run, not the card, while it is written
PERF=$RUN/ab-nds-perf.log
# (journaled: left behind by kill -9, banana-ui would go on writing that log into /run's RAM)
if [ "$AB_CHANGES" = 1 ]; then
    ab_j_file "$RUN/nds-perflog"; ab_j_file "$PERF"
    rm -f "$PERF"; echo "$PERF" > "$RUN/nds-perflog"
    perf_back() { rm -f "$RUN/nds-perflog"; [ -f "$PERF" ] && mv -f "$PERF" "$AB_DIR/nds-perf.log"; }
    ab_on_exit perf_back
fi
# BananaDS's log with the seconds since boot on each line, and its frame counts every 60 frames
ab_bananads_env "BANANADS_LOG_TIME=on
BANANADS_KMS_STATS=60"
ab_launch "${NDS_ROM:-}" "bananads drastic" "DS Pokemon"
ab_cue "load your save and stand still in the overworld; the overlay stays closed"
ab_wait 30
ab_phase closed "$CLOSED_S" "hands off: the overlay closed"
ab_cue "tap the companion icon to open the overlay"
ab_wait 6
ab_phase open "$OPEN_S" "tap the open overlay about once every 3 seconds"
ab_quit_game
cp "$DATA/banana/logs/bananads/bananads.log" "$AB_DIR/bananads.log" 2>/dev/null
ab_extra() {
    # (the log is still in /run here: perf_back moves it at the very end, after these metrics)
    [ -f "$PERF" ] && cp "$PERF" "$AB_DIR/nds-perf.log"
    for p in closed open; do
        # "<mono ms> idle U touch N AGE tick ... gap G": AGE the newest touch's age in ms when read (-1: none)
        if [ -f "$AB_DIR/nds-perf.log" ] && [ "$AB_CLOCK" = timer_list ]; then
            set -- $(ab_win "$p" 3)
            awk -v P="$p" -v s="$1" -v e="$2" '
                $2 != "idle" || $1 < s || $1 > e { next }
                { if ($5 > 0) { taps += $5; a[n++] = $6 }; if ($NF > 0) pics++ }
                END { printf "%s.touch.events=%d\n%s.ui.pictures=%d\n", P, taps, P, pics
                      if (n) { for (i = 0; i < n; i++) for (j = i + 1; j < n; j++) if (a[j] < a[i]) { t = a[i]; a[i] = a[j]; a[j] = t }
                               printf "%s.touch.age_ms_median=%s\n%s.touch.age_ms_p95=%s\n", P, a[int(n / 2)], P, a[int(n * 0.95)] } }' \
                "$AB_DIR/nds-perf.log" >> "$AB_DIR/metrics.txt"
        fi
        # BananaDS (log.time: CLOCK_BOOTTIME seconds, /proc/uptime's): touches on the overlay, refreshes repeated
        if [ -f "$AB_DIR/bananads.log" ]; then
            set -- $(ab_win "$p" 4)
            awk -v P="$p" -v s="$1" -v e="$2" '
                $1 !~ /^[0-9.]+$/ || $1 < s || $1 > e { next }
                /\[touch\] down at .* companion overlay/ { downs++ }
                /\[kms\] [0-9]+ frames shown in/ { for (i = 1; i <= NF; i++) { if ($i == "refreshes") rep += $(i - 1); if ($i == "dropped") dr += $(i - 1) } }
                END { printf "%s.touch.bds_downs=%d\n%s.bds.repeats=%d\n%s.bds.dropped=%d\n", P, downs, P, rep, P, dr }' \
                "$AB_DIR/bananads.log" >> "$AB_DIR/metrics.txt"
        fi
    done
}
ab_finish
