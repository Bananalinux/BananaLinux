#!/bin/sh
# E0, the noise floor: the same build run twice (A/A). 2 minutes of the menu left alone, then 2 minutes of a Game Boy
# Advance game left alone. Every metric's run-to-run spread from these runs is what ab-compare.py falls back on for an
# experiment that has only one run of an arm.
#   sh e0.sh A 1; sh e0.sh A 2      (or label the second run B: E0 compares nothing, every run is the same build)
# GBA_ROM=/data/roms/gba/<game>.gba starts the game through the menu by itself; without it you start it when told.
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
MENU_S=${MENU_S:-120}
GAME_S=${GAME_S:-120}
AB_PLAN="Plan (same build every run):
  1. the menu, hands off, $MENU_S s
  2. a Game Boy Advance game (GBA_ROM, or you start it when told), standing still where it starts, hands off, $GAME_S s
  3. the game quit, back to the menu"
ab_begin e0 "$1" "$2" 5 "noise floor (A/A)"
ab_wait 5
ab_phase menu "$MENU_S" "leave the menu alone: hands off"
ab_launch "${GBA_ROM:-}" "bananafront retroarch" "Game Boy Advance"
ab_wait 15
ab_phase game "$GAME_S" "leave the game alone: hands off"
ab_quit_game
ab_finish
