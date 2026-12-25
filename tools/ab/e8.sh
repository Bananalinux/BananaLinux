#!/bin/sh
# E8, BananaDS's slot save off the emulator's thread: a savestate (~18 MB for a DS game) was written and fsynced on the
# emulator's thread, so the game stood still while the card wrote it; B (SuperDrastic branch exp/bananads-save-thread)
# hands the write to a thread of its own. HeartGold for 60 s with a save to slot SLOT every 15 s, made by BananaDS's
# own scripted input (kms.input "save3" at frames 900, 1800, 2700, 3600: the same frames in every run, no hands), its
# frame counts every 30 frames shown (kms.stats) and the seconds since boot on its log lines (log.time).
# Accept: saves.repeats and saves.dropped 0 in B (the refreshes without a new frame in the half-second windows around
# each save); every save made (saves.not_saved 0), no .tmp left, the slot file the same size in every run. The files'
# bytes are compared on the PC (bananads-tests' writer test); on the handheld a game's state differs from run to run
# (the DS's clock), so only their size is compared here.
# The game's slot SLOT (default 3) and its picture are journaled first and put back at the end (after a power cut, by
# the next run or restore.sh), and so is bananads.env, whose kms.input line would otherwise have every later BananaDS
# game save to that slot by itself. The game has to be named (NDS_ROM, the .nds itself): started by hand it could be any
# game, and its slot would be overwritten with nothing copied aside.
#   sh e8.sh A|B <run>     NDS_ROM=<path to the .nds> (Settings > Nintendo DS > Emulator: BananaDS)
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
SLOT=${SLOT:-3}
AB_PLAN="Plan (Pokemon HeartGold, BananaDS; nothing to press):
  1. the game starts (NDS_ROM) and plays on its own for about 60 s; BananaDS saves to slot $SLOT at
     15, 30, 45 and 60 s by itself (no F + R needed); hands off
  2. the game is quit; slot $SLOT is put back as it was"
case ${NDS_ROM:-} in
*.nds|*.NDS) ;;
'') ab_die "NDS_ROM=<the game's .nds on the card> is needed: E8 saves to its slot $SLOT, which is copied aside first" ;;
*) ab_die "NDS_ROM=$NDS_ROM isn't a .nds: the slot file of a zipped game may have another name and wouldn't be put back" ;;
esac
case $SLOT in [0-9]) ;; *) ab_die "SLOT=$SLOT: a slot is 0-9" ;; esac
[ "$DRY" = 1 ] || [ -f "$NDS_ROM" ] || ab_die "no file $NDS_ROM"
ab_begin e8 "$1" "$2" 2 "BananaDS's slot save"
emu=$(sed -n 's/^ *nds_emulator *= *//p' "$DATA/banana/settings.conf" 2>/dev/null | tail -n 1)
[ "$emu" = bananads ] || ab_say "WARN: Settings > Nintendo DS > Emulator is '${emu:-default}': E8 needs BananaDS (it stops if another starts)"
ST=$DATA/states/nds
base=${NDS_ROM##*/}; base=${base%.*}
if [ "$AB_CHANGES" = 1 ]; then
    ab_j_file "$ST/$base.$SLOT.mst"; ab_j_file "$ST/$base.$SLOT.mst.pic"
fi
fr=$(awk 'BEGIN { for (s = 15; s <= 60; s += 15) printf "%s%d:save'"$SLOT"':1", (s > 15 ? "," : ""), s * 60 }')
ab_bananads_env "BANANADS_LOG_TIME=on
BANANADS_KMS_STATS=30
BANANADS_KMS_INPUT=$fr"
LOG=$DATA/banana/logs/bananads/bananads.log
ab_launch "$NDS_ROM" "bananads drastic" "Pokemon HeartGold"
[ "$DRY" = 1 ] || [ "$AB_GAME" = bananads ] || ab_die "the game runs in $AB_GAME: E8 needs BananaDS"
ab_cue "hands off: BananaDS saves to slot $SLOT four times by itself"
ab_mark game start
# until BananaDS says its script is done (the last save's frame), at most 150 s
n=0
while [ "$n" -lt 75 ] && [ "$DRY" != 1 ]; do
    grep -q 'kms.input: done at frame' "$LOG" 2>/dev/null && break
    sleep 2; n=$((n + 1))
done
ab_wait 3
ab_mark game end
ab_quit_game
cp "$LOG" "$AB_DIR/bananads.log" 2>/dev/null
{
    f="$ST/$base.$SLOT.mst"
    if [ -f "$f" ]; then
        echo "state_bytes=$(wc -c < "$f" | tr -d ' ')"; echo "state_md5=$(md5sum < "$f" | cut -c1-12)"
        [ -f "$f.pic" ] && echo "pic_bytes=$(wc -c < "$f.pic" | tr -d ' ')"
    fi
    echo "tmp_left=$(ls "$ST" 2>/dev/null | grep -c '\.tmp')"
} > "$AB_DIR/slot.txt"
ab_extra() {
    sed 's/^/saves./' "$AB_DIR/slot.txt" >> "$AB_DIR/metrics.txt"
    [ -f "$AB_DIR/bananads.log" ] || return 0
    # "<boot s> [kms] N frames shown in S s (R/s), E emulated/s: X refreshes without a new frame, D dropped": a window
    # [t-S, t]; it counts as a save's when it overlaps the second after a "kms.input: frame F state saved to slot" line
    awk '
        $1 !~ /^[0-9.]+$/ { next }
        /kms\.input: frame [0-9]+ state saved to slot/ { sv[ns++] = $1; next }
        /kms\.input: frame [0-9]+ state NOT saved/ { bad++; next }
        /\[kms\] [0-9]+ frames shown in/ {
            for (i = 1; i <= NF; i++) { if ($i == "in") s = $(i + 1); if ($i == "refreshes") r = $(i - 1); if ($i == "dropped") d = $(i - 1); if ($i == "emulated/s:") e = $(i - 1) }
            wt[nw] = $1; ws[nw] = s; wr[nw] = r; wd[nw] = d; we[nw] = e; nw++
        }
        END {
            for (w = 0; w < nw; w++) {
                a = wt[w] - ws[w]; b = wt[w]; hit = 0
                for (k = 0; k < ns; k++) if (a <= sv[k] + 1.0 && b >= sv[k]) hit = 1
                if (hit) { R += wr[w]; D += wd[w]; if (emin == "" || we[w] < emin) emin = we[w]; hw++ }
                else if (ns > 0 && wt[w] > sv[0] - 15) { BR += wr[w]; BD += wd[w]; bw++ }
            }
            printf "saves.count=%d\nsaves.not_saved=%d\nsaves.windows=%d\nsaves.repeats=%d\nsaves.dropped=%d\n", ns, bad, hw, R, D
            if (emin != "") printf "saves.min_emulated_per_s=%s\n", emin
            if (bw) printf "base.repeats_per_window=%.3f\nbase.dropped=%d\n", BR / bw, BD
        }' "$AB_DIR/bananads.log" >> "$AB_DIR/metrics.txt"
}
ab_finish
