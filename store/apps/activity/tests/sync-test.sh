#!/bin/sh
# Activity's history on a made-up card (no panels: --smoke draws into files): the first run only seeds the snapshot,
# and a game played for the first time after it has its sessions recorded (it was seeded as another "first run", and
# its first plays never reached the history).
#   sh store/apps/activity/tests/sync-test.sh        (builds the program for this computer with ${CXX:-g++})
HERE=$(cd "$(dirname "$0")/.." && pwd)
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
${CXX:-g++} -O2 -std=c++17 -Wno-format-truncation -o "$T/activity" "$HERE/banana-activity.cpp" || { echo "FAIL activity: doesn't build"; exit 1; }
fail=0
bad() { echo "FAIL activity: $*"; fail=1; }
run() { "$T/activity" --root "$1" --smoke "$T/shot" >/dev/null 2>&1 || bad "exited $? on $1"; }
sessions() { _n=$(grep -c "$2" "$1/banana/activity/sessions.tsv" 2>/dev/null); echo "${_n:-0}"; }    # (0 with no file yet)
now=$(date +%s)

# a card with games played before Activity was ever opened
C=$T/card; mkdir -p "$C/banana"
printf 'nds/Old Game.nds\t5\t9000\t%s\n' $((now - 86400)) > "$C/banana/playstats.tsv"
run "$C"
[ "$(sessions "$C" 'Old Game')" = 0 ] || bad "the first run invented a history for a game played before it"
grep -q 'first run' "$C/banana/activity/activity.log" || bad "the first run isn't in the log"
# the old game played once more, and a new one for the first time (twice)
printf 'nds/Old Game.nds\t6\t10800\t%s\ngba/New Game.gba\t2\t3600\t%s\n' $((now - 3600)) $((now - 600)) > "$C/banana/playstats.tsv"
run "$C"
[ "$(sessions "$C" 'Old Game')" = 1 ] || bad "a game played once more: $(sessions "$C" 'Old Game') sessions, not 1"
[ "$(sessions "$C" 'New Game')" = 2 ] || bad "a game first played after the first run: $(sessions "$C" 'New Game') sessions, not its 2"
[ "$(grep -c 'first run' "$C/banana/activity/activity.log")" = 1 ] || bad "a later run was logged as a first run again"
# nothing new: nothing recorded again
run "$C"
[ "$(sessions "$C" 'New Game')" = 2 ] && [ "$(sessions "$C" 'Old Game')" = 1 ] || bad "a run with nothing new recorded sessions again"

# a card with nothing played yet when Activity is first opened: its first game's first play counts
E=$T/empty; mkdir -p "$E/banana"; : > "$E/banana/playstats.tsv"
run "$E"
printf 'gba/First Ever.gba\t1\t900\t%s\n' $((now - 300)) > "$E/banana/playstats.tsv"
run "$E"
[ "$(sessions "$E" 'First Ever')" = 1 ] || bad "the first game on an empty card: $(sessions "$E" 'First Ever') sessions, not 1"

# the Year view: the sessions of one calendar year, the last one with L. 2025: three days in a row over a month's end, a
# game played twice, one on New Year's Eve; a clock never set (2017) is no year of its own
Y=$T/year; mkdir -p "$Y/banana/activity"
at() { TZ=UTC0 date -d "$1" +%s; }
echo 'timezone = UTC0' > "$Y/banana/settings.conf"
printf 'gba/First.gba\t3\t9000\t%s\nnds/Second.nds\t2\t1500\t%s\n' "$(at '2025-12-31 23:30')" "$(at '2025-05-01 12:00')" > "$Y/banana/playstats.tsv"
run "$Y"    # (the snapshot)
s() { printf '%s\t%s\t%s\t%s\t%s\n' "$(($(at "$1") - $4))" "$(at "$1")" "$2" "$3" "$4"; }
{ s '2017-08-04 12:00' gba First.gba 500; s '2025-04-29 12:00' gba First.gba 3600; s '2025-04-30 12:00' nds Second.nds 600
  s '2025-05-01 12:00' nds Second.nds 900; s '2025-12-31 23:30' gba First.gba 1800; } > "$T/rows"
{ echo '# banana-activity sessions 1'; cat "$T/rows"; } > "$Y/banana/activity/sessions.tsv"
year() { "$T/activity" --root "$Y" --smoke "$T/year" --view year --input-debug "$@" 2>&1 >/dev/null | grep '; months'; }
this=$(date -u +%Y)
case $(year) in "activity: $this: 0 seconds, 0 sessions"*) ;; *) bad "the Year view opens on this year: $(year)" ;; esac
want="activity: 2025: 6900 seconds, 4 sessions, 4 days, 3 in a row, 2 games, first First; months 0 0 0 4200 900 0 0 0 0 0 0 1800"
[ "$(year --press l)" = "$want" ] || bad "2025 in the Year view: $(year --press l)"
[ "$(year --press l,l,l)" = "$want" ] || bad "the year before the first one: $(year --press l,l,l)"

# the Library's bubble on the 1024x768 panels (#251): an accented title drawn whole, a long one kept inside the bubble
python3 -I "$HERE/tools/test-bubble.py" "$T/activity" > "$T/bubble.log" 2>&1 || bad "the Library bubble: $(tail -n 3 "$T/bubble.log" | tr '\n' ' ')"

# the status row's battery percentage stays left of the battery box (#367), at a full and a one-digit charge
python3 -I "$HERE/tools/test-status.py" "$T/activity" > "$T/status.log" 2>&1 || bad "the status row: $(tail -n 3 "$T/status.log" | tr '\n' ' ')"
# CJK game names and the translated labels (#405)
python3 -I "$HERE/tools/test-cjk.py" "$T/activity" "$HERE/../../../ui/assets/rnds" > "$T/cjk.log" 2>&1 || bad "CJK names and labels: $(grep -v '^ok' "$T/cjk.log" | tail -n 3 | tr '\n' ' ')"

[ $fail = 0 ] && echo "activity sync-test: all passed"
exit $fail
