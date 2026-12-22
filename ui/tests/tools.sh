# The Tools page and Quick settings (settings_tools.cpp), sourced by run.sh once per panel size ($size, $OUT, $HERE and
# $fail are its), on a card of their own: a sum by touch and by the buttons, a note written, ticked, changed and deleted
# (two presses), a drawing kept over a restart, copied, cleared and brought back, saved as a picture, a drawing file of
# another kind put aside, Snake into the wall, the tiles; then Quick settings' rows, which are the pages' own.
TL=$OUT/tl-$size; tlog=$OUT/$size-tools.log; : > "$tlog"
"$HERE/tests/fixture.sh" "$TL" >/dev/null
run_tl() { "$HERE/banana-ui" --headless "$OUT/$size-" --size $size --assets "$HERE/assets/rnds" \
    --banana "$HERE/assets/banana" --systems "$HERE/../system/rootfs/etc/banana/systems.conf" --roms "$TL/roms" \
    --data "$TL/data" --script "$1" 2>> "$tlog" || { echo "FAIL $size: banana-ui (tools) exited $?"; fail=1; }; }
tcheck() { grep -qF -- "$1" "$tlog" || { echo "FAIL $size: tools: no '$1'"; fail=1; }; }
tis() { [ "$1" = "$2" ] || { echo "FAIL $size: tools: $3: '$1', not '$2'"; fail=1; }; }
tools="homeid tools; press a"
run_tl "$tools; shot tools-menu"
tcheck "press a: banana:tools open"
# 1 / 5 on the keys drawn (1: row 4, the divide sign: row 2's last, 5: row 3), then its answer times 5 with the d-pad
run_tl "$tools; press a; touch 1 80 310; touch 1 550 180; touch 1 240 245; shot tools-calc; press start; \
    press right; press right; press a; press down; press left; press left; press a; press up; press start"
tcheck "tools: calculator: 1/5 = 0.2"
tcheck "tools: calculator: 0.2*"
# the stopwatch and the timer have a frame of their own as time goes on
run_tl "$tools; press right; press a; press a; wait 1500; frame; shot tools-watch; press x; wait 2000; frame; shot tools-lap; press r; press right; shot tools-timer; press a; wait 90000; frame; shot tools-timing"
cmp -s "$OUT/$size-tools-timer-bot.png" "$OUT/$size-tools-timing-bot.png" && { echo "FAIL $size: tools: the timer doesn't run"; fail=1; }
# the notes: two written, the first ticked, the other changed, one X alone deletes nothing
N=$TL/data/tools/notes.txt
run_tl "$tools; press right; press right; press a; press a; type Buy bananas; press start; press y; press up; press a; type Peel them; press start; shot tools-notes; press x; press down; press b"
tis "$(cat "$N" 2>/dev/null | tr '\n' '|')" "Peel them|[x] Buy bananas|" "the notes"
run_tl "$tools; press right; press right; press a; press down; press a; press y; type all; press start; press down; press x; press x; press up; press a; type gone; press select; press b"
tis "$(cat "$N" 2>/dev/null | tr '\n' '|')" "Peel them all|" "a note changed and one deleted"
# (a file from a computer: its line ends, an empty line)
printf 'From a PC\r\n\r\n[x] Done\r\n' > "$N"
run_tl "$tools; press right; press right; press a; press down; press y; press b"
tis "$(cat "$N" | tr '\n' '|')" "[x] From a PC|[x] Done|" "notes from a computer"
# (more notes than the page makes, and lines a computer added while the menu ran: none lost)
for i in $(seq 300); do echo "note $i"; done > "$N"
run_tl "$tools; press right; press right; press a; press down; press y; press b"
tis "$(wc -l < "$N") $(head -n 1 "$N") $(tail -n 1 "$N")" "300 [x] note 1 note 300" "300 notes from a computer"
echo one > "$N"
( while ! grep -q "touch 9 9" "$tlog"; do sleep 0.05; done; echo two >> "$N"; : > "$TL/added" ) &
run_tl "$tools; press right; press right; press a; press b; touch 1 9 9; sleep 1500; press a; press down; press y; press b"
wait $!
tis "$(cat "$N" | tr '\n' '|')" "[x] one|two|" "a line added on a computer while the menu ran"
# the drawing: a stroke with two moves, kept over a restart; the next page a copy; Play; a picture; cleared and undone
D=$TL/data/tools/drawing.bin
draw="$tools; press down; press a"
run_tl "$draw; press right; touchdown 1 100 100; touchmove 1 300 200; touchmove 1 420 120; touchup 1 420 120; shot tools-draw; press b"
tcheck "tools: drawing kept"
ink() { tail -c +28 "$D" 2>/dev/null | head -c 13500 | tr -d '\000' | wc -c; }	# (the first page's cells with a colour)
n=$(ink); [ "$n" -gt 200 ] || { echo "FAIL $size: tools: the stroke isn't in the file ($n cells)"; fail=1; }
cp "$D" "$TL/first.bin"
run_tl "$draw; press r; press a; press x; wait 300; frame; shot tools-play; press x; press select; press l; press start; shot tools-clear; press y; press b"
tis "$(ink)" "$n" "the page cleared and brought back"
tis "$(tail -c +$((28 + 13500)) "$D" | head -c 13500 | cksum)" "$(tail -c +28 "$TL/first.bin" | head -c 13500 | cksum)" "the page copied"
[ -s "$TL/screenshots/Drawing 1.png" ] || { echo "FAIL $size: tools: no picture saved"; fail=1; }
cmp -s "$OUT/$size-tools-draw-bot.png" "$OUT/$size-tools-clear-bot.png" && { echo "FAIL $size: tools: START didn't clear the page"; fail=1; }
# (a card that can't be written: said, and written once it can be again. A folder in the way stands for the full card)
cp "$D" "$TL/kept.bin"; mkdir "$D.new"
( while ! grep -q "touch 8 8" "$tlog"; do sleep 0.05; done; rmdir "$D.new" ) &
run_tl "$draw; press r; press r; press right; touch 1 300 200; wait 1; frame; wait 5000; frame; shot tools-full; press b; press b; touch 1 8 8; sleep 1500; press a; press b"
wait $!
cmp -s "$D" "$TL/kept.bin" && { echo "FAIL $size: tools: a drawing the card wouldn't take was forgotten"; fail=1; }
echo "another program's file" > "$D"
run_tl "$draw; press b"
tis "$(cat "$TL/data/tools/drawing.unread.bin" 2>/dev/null)" "another program's file" "a file of another kind put aside"
# Snake: up from the start, nine rows to the wall
steps=; for i in 1 2 3 4 5 6 7 8 9 10 11 12; do steps="$steps wait 200; frame;"; done
run_tl "$tools; press right; press right; press right; press right; press a; press up; wait 200; frame; shot tools-snake; $steps shot tools-over; press a; press b"
tcheck "tools: snake: "
run_tl "$tools; press left; press a; shot tools-tiles; press left; press right; press up; press down; shot tools-tiles2; press x; press b; press b"
# Quick settings: X on the groups; the top screen a step down is the Screens page's own row; B back to the groups
run_tl "home 0; press start; levels; shot quick-groups; press x; shot quick; press down; press left; levels; press down; press down; press b; shot quick-back; press b"
# by touch: a row's name only picks it; the left arrow lowers, the right one raises
run_tl "home 0; press start; press x; levels; touch 1 100 175; levels; touch 1 484 175; levels; touch 1 484 175; levels; touch 1 596 175; levels; touch 1 100 175; levels"
tis "$(grep -o "levels: Top brightness [0-9]*" "$tlog" | tail -n 6 | grep -o "[0-9]*$" | tr "\n" " ")" "17 17 16 15 16 16 " "Quick settings by touch"
cmp -s "$OUT/$size-quick-groups-bot.png" "$OUT/$size-quick-back-bot.png" || { echo "FAIL $size: quick settings: B isn't back at the groups"; fail=1; }
tis "$(grep -o "levels: Top brightness [0-9]*" "$tlog" | head -n 2 | grep -o "[0-9]*$" | tr "\n" " ")" "18 17 " "the top screen's brightness a step down"
! cmp -s "$OUT/$size-quick-bot.png" "$OUT/$size-quick-groups-bot.png" || { echo "FAIL $size: quick settings: X didn't open them"; fail=1; }
