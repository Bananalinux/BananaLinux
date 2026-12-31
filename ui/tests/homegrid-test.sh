#!/bin/sh
# The RG DDS's home menu (homegrid.cpp): the owner's shortcuts and folders, each step a new run of the menu, so what a
# step finds was kept on the card.
# - a game put on the home menu, into a folder, taken out: its place is kept
# - a removed shortcut or folder: the games' files stay as they were, a folder's contents go back to the home menu
# - a shortcut whose game isn't there (its card out) keeps its place
# - a dropped tile swaps with the one there; buttons and touch
HERE=$(cd "$(dirname "$0")/.." && pwd)
if [ -z "${OUT:-}" ]; then
    OUT=$(mktemp -d); trap 'rm -rf "$OUT"' EXIT
fi
HG=$OUT/homegrid; rm -rf "$HG"
"$HERE/tests/fixture.sh" "$HG" >/dev/null 2>&1
CONF=$HG/data/home-grid.conf; G="nds/Banana Kart DS.nds"; W="wait 200"
echo "theme = grid" >> "$HG/data/settings.conf"
sums() { find "$HG/roms" -type f -exec md5sum {} + | sort; }
sums > "$HG/before"
fail=0
bad() { echo "FAIL home menu: $1"; fail=1; }
# places <n>: 5x3 tiles, the systems on the first five, so what a step does to slots is known
places() { printf '1 size\n0 nds\n1 gba\n2 snes\n3 gb\n4 recently-played\n13 favorites\n14 storeapps\n' > "$CONF"; [ -z "${1:-}" ] || printf "$1" >> "$CONF"; }
run() {
    "$HERE/banana-ui" --headless "$HG/shot-" --size 960x720 --top-width 1200 --assets "$HERE/assets/rnds" --banana "$HERE/assets/banana" \
        --systems "$HERE/../system/rootfs/etc/banana/systems.conf" --roms "$HG/roms" --data "$HG/data" --script "$1" 2> "$HG/log" || bad "banana-ui exited $?"
}
has() { grep -qxF "$2" "$CONF" || bad "$1: no '$2' in $(tr '\n' '|' < "$CONF")"; }
hasnt() { ! grep -qF "$2" "$CONF" || bad "$1: '$2' is still there"; }
F='9 dir:1\n0 name:dir:1 Mine\n0 in:dir:1 nds/Banana Kart DS.nds\n1 in:dir:1 nds/Gone.nds\n2 in:dir:1 nds/Peel Quest.nds\n'

places; run "homeid nds; press a; wait 400; press y; $W; press a; $W"
has "Y in a system, A" "5 game:$G"
run "homeid nds; press down; $W; press a; wait 900; wait 900; wait 900"
grep -q "launch [0-9]*: .*Banana Kart DS" "$HG/log" || bad "A on a shortcut doesn't start its game"
run "homeid nds; press down; $W; press y; $W; press up; $W; press a; $W"
has "a drop on a tile swaps" "0 game:$G"; has "a drop on a tile swaps" "5 nds"
places; run "homeid nds; press a; wait 400; press y; $W; press up; $W; press a; $W"
has "a new shortcut on a tile" "0 game:$G"; has "a new shortcut on a tile: the tile to the nearest gap" "5 nds"

places "5 game:$G\n"; run "homeid nds; press down; $W; press right; $W; press a; wait 300; type Mine; press start; wait 300"
has "a new folder" "6 dir:1"; has "a new folder" "0 name:dir:1 Mine"
run "homeid nds; press down; $W; press y; $W; press right; $W; press a; wait 300"
has "a drop on a folder" "0 in:dir:1 $G"; hasnt "a drop on a folder" "game:$G"
run "homeid nds; press down; $W; press right; $W; press a; wait 400; press y; $W; press x; wait 400; press a; wait 300"
hasnt "X while held in a folder" "in:dir:1"; grep -q "game:$G" "$CONF" || bad "a game taken out of a folder isn't on the home menu"

places "$F"; run "homeid gb; touchdown 1 563 232; touchup 1 563 232; $W; press x; $W; press down; $W; press a; wait 300"
hasnt "a removed folder" "dir:1"
for g in "Banana Kart DS" "Gone" "Peel Quest"; do
    grep -qx "[0-9]* game:nds/$g.nds" "$CONF" || bad "a removed folder: $g isn't back on the home menu"
done
[ -z "$(sed 's/ .*//' "$CONF" | grep -vx 1 | sort | uniq -d)" ] || bad "a removed folder: two tiles in one place"
places "5 game:$G\n"; run "homeid nds; press down; $W; press x; $W; press down; $W; press down; $W; press a; $W"
hasnt "a removed shortcut" "$G"

places "8 game:gb/Later.gb\n"; run "homeid nds; press y; $W; press down; $W; press a; $W"
has "a moved tile" "5 nds"; has "a shortcut without its game" "8 game:gb/Later.gb"

places; run "homeid nds; press a; wait 400; touchdown 1 77 117; wait 500; touchmove 1 100 150; touchmove 1 320 232; wait 50; touchup 1 320 232; wait 300"
has "a game dragged out of its system" "7 game:$G"
places "$F"; run "homeid gb; touchdown 1 563 232; touchup 1 563 232; $W; press a; wait 400; touchdown 1 77 117; wait 500; touchmove 1 100 80; touchmove 1 100 30; wait 300; wait 300; touchmove 1 77 346; touchup 1 77 346; wait 300"
has "a game dragged out of a folder" "10 game:$G"; has "a game dragged out of a folder: the others" "2 in:dir:1 nds/Peel Quest.nds"
places "$F"; run "homeid gb; touchdown 1 563 232; touchup 1 563 232; $W; press a; wait 400; touchdown 1 77 117; wait 500; touchmove 1 100 80; touchmove 1 300 30; touchup 1 300 30; wait 300"
has "a game let go on Take out" "8 game:$G"; hasnt "a game let go on Take out" "in:dir:1 $G"

# a folder's opening and closing: a frame drawn mid-way is followed by one of the end, then none
places; run "homeid nds; press a; wait 170; frame; wait 20; due; frame; wait 20; due; wait 500; press b; wait 170; frame; wait 20; due; frame; wait 20; due"
due=$(sed -n 's/.*due \([01]\)$/\1/p' "$HG/log" | tr -d '\n')
[ "$due" = 1010 ] || bad "the folder's last frame: due '$due', not 1010"

# near the end of the movement the picture is already what it ends as: the contents there while opening, the panel's
# corners round, the folder's icon not covered by the panel while closing
places; run "homeid nds; press a; wait 170; shot opening; wait 500; shot opened; press b; wait 170; shot closing; wait 500; shot closed"
python3 -I - "$HG" <<'PY' || bad "the folder mid-movement (above)"
import struct, sys, zlib
def crop(name, x0, y0, w, h):
    d = open('%s/shot-%s-bot.png' % (sys.argv[1], name), 'rb').read()
    i, idat, width = 8, b'', 0
    while i < len(d):
        n, kind = struct.unpack('>I4s', d[i:i + 8])
        if kind == b'IHDR': width = struct.unpack('>I', d[i + 8:i + 12])[0]
        if kind == b'IDAT': idat += d[i + 8:i + 8 + n]
        i += n + 12
    raw, stride = zlib.decompress(idat), width * 3
    prev, rows = bytearray(stride), []
    for y in range(y0 + h):
        f, row = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a, b, c = row[x - 3] if x >= 3 else 0, prev[x], prev[x - 3] if x >= 3 else 0
            p = a + b - c
            paeth = a if abs(p - a) <= abs(p - b) and abs(p - a) <= abs(p - c) else b if abs(p - b) <= abs(p - c) else c
            row[x] = (row[x] + (0, a, b, (a + b) // 2, paeth)[f]) & 255
        prev = row
        rows.append(bytes(row[x0 * 3:(x0 + w) * 3]))
    return rows[y0:]
TILE, CORNER = (60, 140, 80, 80), (12, 586, 28, 28)
bad = [what for what, a, b, at in (("contents while opening", 'opening', 'opened', TILE),
    ("round corners while opening", 'opening', 'opened', CORNER),
    ("the icon while closing", 'closing', 'closed', TILE)) if crop(a, *at) != crop(b, *at)]
if bad: print("FAIL home menu: not as at the end: " + ", ".join(bad)); sys.exit(1)
PY

# Settings: A opens a setting's choices, A there takes one; the music has rows on the RG DDS only
set_is() { grep -qxF "$2" "$HG/data/settings.conf" || bad "$1: no '$2' in the settings"; }
places; export BANANA_BOARD=rgdds
sed -i '/^menu_music/d' "$HG/data/settings.conf"
run "press start; wait 400; row Sound menu_music; press a; $W; press up; $W; press a; $W; press down; press a; $W; press up; press a; $W"
set_is "one up from the first tune, Under the Leaves" "menu_music = slow-peel"
set_is "one down from the first volume, Quiet" "menu_music_volume = lowest"
run "press start; wait 400; row Sound menu_music; press a; $W; press down; $W; press a; $W; press down; press a; $W; press down; press down; press down; press a; $W"
set_is "a tune chosen from the list" "menu_music = under-the-leaves"
set_is "the music's volume" "menu_music_volume = loud"
run "press start; wait 400; row Sound menu_music; press a; $W; press down; $W; press b; $W"
set_is "B in the choices" "menu_music = under-the-leaves"
run "press start; wait 400; row Sound menu_vibration; press a; $W; press down; press a; $W"
set_is "vibration off" "menu_vibration = off"
run "press start; wait 400; row Sound menu_vibration; press a; $W; press up; press a; $W"
set_is "vibration on again" "menu_vibration = on"
export BANANA_BOARD=rgds
run "press start; wait 400; row Sound menu_music; press right; $W"
set_is "no music rows on another handheld" "menu_music = under-the-leaves"
unset BANANA_BOARD

# the 3DS page is the first row of the first category here, and first in Other systems in the other themes
export BANANA_RUN_AZAHAR=/bin/true
run "press start; wait 400; press a; $W; press a; $W; press right; $W"
[ -s "$HG/data/3ds.conf" ] || bad "the 3DS page isn't in DS & 3DS"
rm -f "$HG/data/3ds.conf"; sed -i 's/^theme = grid/theme = dark/' "$HG/data/settings.conf"
run "press start; wait 400; press a; $W; press a; $W; press right; $W"
[ ! -e "$HG/data/3ds.conf" ] || bad "the dark theme has the 3DS page in Nintendo DS"
run "press start; wait 400; press right; press a; $W; press a; $W; press right; $W"
[ -s "$HG/data/3ds.conf" ] || bad "the dark theme's 3DS page isn't in Other systems"
unset BANANA_RUN_AZAHAR

sums | cmp -s - "$HG/before" || bad "a game's file changed"
[ "$fail" = 0 ] && echo "home menu: shortcuts and folders ok"
exit $fail
