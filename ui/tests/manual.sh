# The manual reader (settings_manual.cpp), sourced by run.sh once per panel size ($size, $OUT, $HERE and $fail are its): a
# game's PDF from its page, its pages turned, one shown larger, opened again where it was left; a damaged PDF; and a
# folder of pictures, page 2 before page 10. The PDF is written here by hand: three pages, a colour each.
MN=$OUT/mn-$size; mlog=$OUT/$size-manual.log; : > "$mlog"
"$HERE/tests/fixture.sh" "$MN" >/dev/null
mkdir -p "$MN/roms/gba/manuals/Orchard Tactics" "$MN/run"; : > "$MN/roms/gba/Orchard Tactics.gba"
python3 -I - "$MN/roms/nds/Banana Kart DS.pdf" <<'PY'
import sys
pages = [(1, 0, 0), (0, 1, 0), (0, 0, 1)]
objs = ["<< /Type /Catalog /Pages 2 0 R >>", "<< /Type /Pages /Count 3 /Kids [3 0 R 4 0 R 5 0 R] >>"]
objs += ["<< /Type /Page /Parent 2 0 R /MediaBox [0 0 420 595] /Contents %d 0 R >>" % (6 + i) for i in range(3)]
for i, c in enumerate(pages):
    s = "%g %g %g rg 0 0 420 595 re f 1 1 1 rg 40 %d 340 60 re f" % (c + (500 - i * 150,))
    objs.append("<< /Length %d >>\nstream\n%s\nendstream" % (len(s), s))
out, at = "%PDF-1.4\n", []
for i, o in enumerate(objs):
    at.append(len(out)); out += "%d 0 obj\n%s\nendobj\n" % (i + 1, o)
x = len(out)
out += "xref\n0 %d\n0000000000 65535 f \n" % (len(objs) + 1) + "".join("%010d 00000 n \n" % a for a in at)
out += "trailer << /Size %d /Root 1 0 R >>\nstartxref\n%d\n%%%%EOF\n" % (len(objs) + 1, x)
open(sys.argv[1], "w").write(out)
PY
for i in 1 2 10; do convert -size 60x80 xc:"$(case $i in 1) echo red ;; 2) echo lime ;; *) echo blue ;; esac)" "$MN/roms/gba/manuals/Orchard Tactics/page $i.png"; done
run_mn() { BANANA_RUN="$MN/run" "$HERE/banana-ui" --headless "$OUT/$size-" --size $size --assets "$HERE/assets/rnds" \
    --banana "$HERE/assets/banana" --systems "$HERE/../system/rootfs/etc/banana/systems.conf" --roms "$MN/roms" \
    --data "$MN/data" --script "$1" 2>> "$mlog" || { echo "FAIL $size: banana-ui (manual) exited $?"; fail=1; }; }
mcheck() { grep -qF -- "$1" "$mlog" || { echo "FAIL $size: manual: no '$1'"; fail=1; }; }
# the colour near a panel's top left corner, as red, green or blue
mis() {
    c=$(convert "$OUT/$size-$1.png" -crop 1x1+12+12 -format '%[fx:r>0.9&&g<0.1?1:g>0.9&&r<0.1?2:b>0.9&&r<0.1?3:0]' info: 2>/dev/null)
    [ "$c" = "$2" ] || { echo "FAIL $size: manual: $1 shows page ${c:-none}, not $2"; fail=1; }
}
ndspage="lib 0 0; press x"; gbapage="lib gba 0; press x"
if command -v pdftoppm >/dev/null; then
    run_mn "$ndspage; shot manual-row; press a; shot manual-1; press r; shot manual-2; press a; shot manual-large; press down; press right; press a; press b; press a; shot manual-again; press r; press r; shot manual-3; press up; press up; press b"
    mcheck "manual: page 1 of 3, $(echo $size | cut -dx -f1)x"
    mcheck "manual: page 2 of 3, $(($(echo $size | cut -dx -f1) * 2))x"
    mis manual-1-top 1; mis manual-1-bot 1; mis manual-2-top 2; mis manual-again-top 2; mis manual-3-top 3
    [ -z "$(ls "$MN/run"/manual-page* 2>/dev/null)" ] || { echo "FAIL $size: manual: a page left in memory"; fail=1; }
    echo "not a pdf" > "$MN/roms/nds/Banana Kart DS.pdf"
    run_mn "$ndspage; press a; shot manual-broken; press b"
    mcheck "manual: page 1 failed"
else
    echo "manual reader's PDF checks skipped: no pdftoppm (poppler-utils)"
fi
run_mn "$gbapage; press a; shot manual-pics-1; press r; shot manual-pics-2; press r; shot manual-pics-3; press r; press b"
mcheck "Orchard Tactics: 3 pictures"
mis manual-pics-1-top 1; mis manual-pics-2-top 2; mis manual-pics-3-top 3
true
