#!/bin/sh
# E7, how much of BananaFront's CPU the picture's scaling takes: arm A its default (the CPU scales, nearest), arm B
# BANANAFRONT_PLANE_SCALE=1 (the display plane scales). The same build in both arms: run it on each handheld. 2 minutes
# of a GBA game, the shipped governor; BananaFront's own stats (BANANAFRONT_STATS: copy and commit ms a frame) and its
# CPU % times the mean clock. No acceptance: it says how much any rewrite of the frame path could save.
# For BananaFront to get these settings from the menu, the game's run line is pointed for this run at a wrapper in
# /data/banana/ab-kit/wrap (the card's banana/systems.conf gets a [gba] run line; the menu is restarted to read it, and
# again at the end with the card's file put back). The wrapper is on the card, not in /run: if the handheld loses power
# in the middle, the run line still starts GBA games after the reboot, until the next run or restore.sh replays the
# journal. Its name stays run-bananafront: the menu goes by the launcher's name for the panels.
#   sh e7.sh A|B <run>     GBA_ROM=<path> starts the game through the menu
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
GAME_S=${GAME_S:-120}
AB_PLAN="Plan (the same game and spot every run; the menu restarts twice, by itself):
  1. the card's systems.conf gets a [gba] run line for this run; the menu restarts
  2. a GBA game starts in BananaFront (GBA_ROM, or you start it); stand still; hands off, $GAME_S s
  3. the game quit, the card's systems.conf put back, the menu restarts"
ab_begin e7 "$1" "$2" 4 "BananaFront's picture scaling (A: CPU, B: display plane)"
STATS=$RUN/ab-bf-stats.txt
WRAPD=$DATA/banana/ab-kit/wrap
WRAP=$WRAPD/run-bananafront
SC=$DATA/banana/systems.conf
stats_back() { [ -f "$STATS" ] && mv -f "$STATS" "$AB_DIR/bf-stats.txt"; }
if [ "$AB_CHANGES" = 1 ]; then
    # (the journal: the folders, the wrapper, the stats file and systems.conf, then the menu restarted at the end)
    ab_j_mkdir "$WRAPD"
    ab_j_file "$WRAP"; ab_j_file "$STATS"; ab_j_file "$SC"
    ab_j_post menu
    ab_on_exit stats_back
    rm -f "$STATS"
    {
        echo '#!/bin/sh'
        echo '# tools/ab e7 (this run only): BananaFront with the run'"'"'s settings'
        echo "export BANANAFRONT_STATS=$STATS"
        [ "$AB_ARM" = B ] && echo 'export BANANAFRONT_PLANE_SCALE=1'
        echo "exec $LAUNCHERS/run-bananafront \"\$@\""
    } > "$WRAP"
    chmod +x "$WRAP"
    [ -x "$WRAP" ] || ab_die "the wrapper $WRAP isn't executable on this card: E7 can't run here"
    { [ -f "$SC" ] && cat "$SC"; printf '\n# tools/ab e7 (this run only; put back at its end)\n[gba]\nrun = %s gpsp %%ROM%%\n' "$WRAP"; } > "$SC.ab-tmp" \
        && mv -f "$SC.ab-tmp" "$SC"
    ab_menu_restart
fi
echo "plane_scale=$([ "$AB_ARM" = B ] && echo 1 || echo 0)" >> "$AB_DIR/meta.txt"
ab_launch "${GBA_ROM:-}" "bananafront retroarch" "Game Boy Advance"
[ "$DRY" = 1 ] || [ "$AB_GAME" = bananafront ] || ab_die "the game runs in $AB_GAME, not BananaFront"
ab_wait 15
ab_phase game "$GAME_S" "hands off: the game runs"
ab_quit_game
ab_extra() {
    [ -f "$STATS" ] && cp "$STATS" "$AB_DIR/bf-stats.txt"
    ab_bf_stats_metrics game "$AB_DIR/bf-stats.txt"
    # (the mean clock from time_in_state, else the sampler's once-a-second readings)
    awk -F= '$1 == "game.bananafront.cpu_pct" { c = $2 } $1 == "game.sys.cpu_mean_mhz" { m = $2 } $1 == "game.sys.cpu_cur_mean_mhz" { m2 = $2 }
        END { if (m == "") m = m2; if (c != "" && m != "") printf "game.bananafront.cpu_pct_x_mhz=%.0f\n", c * m }' "$AB_DIR/metrics.txt" > "$AB_DIR/m.tmp"
    cat "$AB_DIR/m.tmp" >> "$AB_DIR/metrics.txt"; rm -f "$AB_DIR/m.tmp"
}
ab_finish
