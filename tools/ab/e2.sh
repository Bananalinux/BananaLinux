#!/bin/sh
# E2, the game panel's loop: while a RetroArch or BananaFront game runs with the game panel on the bottom screen,
# banana-ui's loop wakes every 100 ms (10 ms while a companion answer is awaited) and looks for files in /run/banana
# (ui/src/main.cpp:3567, :3540); B wakes on events and inotify instead. 3 minutes of a GBA game with the game panel
# showing a companion page, then 2 minutes of the menu left alone: banana-ui's wake-ups per second in both.
# Accept: game.banana-ui.wakes_per_s and idle.banana-ui.wakes_per_s down; the companion's pages look the same (by eye,
# and the PC suite's gamecomp/complink tests).
# Until B is written this measures A (the baseline).
#   sh e2.sh A|B <run>     GBA_ROM=<path> starts the game; GC_TAB=<0-7> picks the companion page by itself
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
GAME_S=${GAME_S:-180}
IDLE_S=${IDLE_S:-120}
AB_PLAN="Plan (Settings: the game panel on, the Pokemon companion on):
  1. a GBA Pokemon game starts (GBA_ROM, or you start it), standing in the overworld; the bottom screen shows the
     companion page (GC_TAB=<n> picks it; else open the same page by hand every run), hands off, $GAME_S s
  2. the game is quit, the menu left alone, $IDLE_S s"
ab_begin e2 "$1" "$2" 6 "the game panel's loop"
ab_launch "${GBA_ROM:-}" "bananafront retroarch" "Game Boy Advance Pokemon"
ab_wait 15
if [ -n "${GC_TAB:-}" ] && [ "$DRY" != 1 ]; then
    echo "tab $GC_TAB" > "$RUN/panel-tap"
    ab_wait 3
else
    [ "$DRY" = 1 ] || { ab_cue "open the companion page you use for E2 on the bottom screen"; ab_wait 10; }
fi
ab_phase game "$GAME_S" "hands off: the game runs, the companion page stays"
ab_quit_game
ab_wait 10
ab_phase idle "$IDLE_S" "leave the menu alone: hands off"
ab_finish
