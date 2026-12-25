#!/bin/sh
# E6, CompLink's binary replies: with the Pokemon companion on, BananaFront answers banana-ui's memory reads as text
# that banana-ui parses; B sends them as binary. 3 minutes of a GBA Pokemon game in BananaFront with the companion on
# the bottom screen, the CPU clock pinned (utime+stime only compare at one clock): banana-ui's CPU time.
# AUTO_TABS=1 (the default) steps through the companion's pages 0-6 by banana-ui's testing file (/run/banana/panel-tap,
# "tab N"), the same pages for the same time in every run; AUTO_TABS=0 leaves the page you open.
# Accept: game.banana-ui.cpu_s down with game.pinned_ok=1; the pages look the same (the PC suite's gamecomp/complink
# tests, and by eye).
# Until B is written this measures A (the baseline).
#   sh e6.sh A|B <run>     GBA_ROM=<path> starts the game through the menu
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
GAME_S=${GAME_S:-175}
AB_PLAN="Plan (Settings: the game panel on, the Pokemon companion on, the GBA frontend BananaFront or Auto):
  1. a GBA Pokemon game starts in BananaFront (GBA_ROM, or you start it); load the same save, stand still
  2. the CPU clock pinned at PIN_KHZ (default 1416 MHz), hands off, $GAME_S s, the companion's pages stepped through
  3. the clock put back, the game quit"
ab_begin e6 "$1" "$2" 4 "CompLink's replies"
ab_launch "${GBA_ROM:-}" "bananafront retroarch" "Game Boy Advance Pokemon (in BananaFront)"
[ "$DRY" = 1 ] || [ "$AB_GAME" = bananafront ] || ab_die "the game runs in $AB_GAME: E6 needs BananaFront (Settings > Other systems > Frontend)"
ab_cue "load your save and stand still in the overworld; hands off from here"
ab_wait 15
ab_pin
ab_wait 3
ab_cue "hands off: the companion's pages change by themselves (AUTO_TABS=${AUTO_TABS:-1})"
ab_mark game start
if [ "${AUTO_TABS:-1}" = 1 ]; then
    t=0
    while [ "$t" -le 6 ]; do
        [ "$DRY" = 1 ] || echo "tab $t" > "$RUN/panel-tap"
        ab_wait $((GAME_S / 7))
        t=$((t + 1))
    done
else
    ab_wait "$GAME_S"
fi
ab_mark game end
ab_unpin
ab_quit_game
ab_finish
