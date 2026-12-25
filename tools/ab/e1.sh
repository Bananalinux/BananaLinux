#!/bin/sh
# E1, the menu's silent sound stream: after a menu sound banana-ui keeps an ALSA stream of silence open for a while
# (ui/src/sound.cpp:164) so the RG DS Plus's amplifiers stay on between presses; B keeps it a shorter time. 2 minutes
# of moving through the menu, then 3 minutes left alone: banana-ui's wake-ups in the idle part are the number. Then
# one press, to hear that the first sound after the idle still plays whole (the amplifiers start).
# Accept (ab-compare.py): idle.banana-ui.wakes_per_s down; you answer yes to both questions in every B run.
#   sh e1.sh A|B <run>
AB_KIT=$(cd "$(dirname "$0")" && pwd)
. "$AB_KIT/ab-lib.sh"
NAV_S=${NAV_S:-120}
IDLE_S=${IDLE_S:-180}
AB_PLAN="Plan (sound on, the same volume every run):
  1. move through the menu, Right or Left about once a second, every press making its sound, $NAV_S s
  2. put the handheld down, touch nothing, $IDLE_S s (bananad dims the panels after 2 minutes: expected)
  3. one press of Right when told; listen
  4. two yes/no questions (at a terminal; else fill in checks.txt)"
ab_begin e1 "$1" "$2" 6 "the menu's silent sound stream"
ab_wait 5
ab_phase nav "$NAV_S" "move through the menu: Right or Left about once a second, each press making its sound"
ab_phase idle "$IDLE_S" "put the handheld down and touch nothing"
ab_cue "press Right once and listen (if the panels only lit up, press Right again)"
ab_wait 8
ab_ask sounds_ok "During the moving about, did every press make its whole sound (none missing, none cut short)?"
ab_ask amp_first_sound "Did the first sound after the quiet part play from its start (not cut, not silent)?"
ab_finish
