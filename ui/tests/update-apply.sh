#!/bin/bash
# The update script's apply and switch on a made-up card (OUT/update-apply/<case>: /boot with extlinux.conf and the two
# slots' kernels, the two root partitions as files): what a failed or cut-off write leaves the next boot. A dd put
# first on PATH fails at the second 16 MB piece when DD_FAIL is set (a write error or the power going, as far as the
# card is concerned). Run with bash; the update script itself runs as POSIX sh (bash --posix, or dash if there).
HERE=$(cd "$(dirname "$0")/.." && pwd)
UPD=$HERE/../system/rootfs/usr/libexec/banana/update
GUARD=$HERE/../system/rootfs/usr/libexec/banana/boot-guard
OUT=${OUT:-$HERE/tests/out}/update-apply
SH=${UPDATE_SH:-"bash --posix"}; [ -z "$UPDATE_SH" ] && command -v dash >/dev/null && SH=dash
fails=0
bad() { echo "FAIL update-apply: $*"; fails=$((fails + 1)); }
REALDD=$(command -v dd)
# a bash built around coreutils as builtins (some CI sandboxes) shadows the fake dd on PATH, as does one with
# exported coreutils functions; the image's busybox ash has neither, and a dash CI takes the PATH fake
dd() { if [ -n "$DD_FAIL" ]; then for a; do [ "$a" = seek=1 ] && return 1; done; fi; command dd "$@"; }
export -f dd

# card <case>: a card running slot a (DEFAULT a), both slots with a system on them
card() {
    F=$OUT/$1; rm -rf "${F:?}"; mkdir -p "$F"/{boot/extlinux,boot/a,boot/b,dev,run,data/banana/updates,sys/class/block/mmcblk0p2,sys/class/block/mmcblk0p3,bin}
    sed 's/@DTB@/rk3568-anbernic-rg-ds-plus/g' "$HERE/../buildroot/board/rgds/extlinux.conf.in" > "$F/boot/extlinux/extlinux.conf"
    grep -q '^DEFAULT a$' "$F/boot/extlinux/extlinux.conf" || sed -i 's/^DEFAULT .*/DEFAULT a/' "$F/boot/extlinux/extlinux.conf"
    for s in a b; do echo "kernel-$s-old" > "$F/boot/$s/Image"; echo "dtb-$s-old" > "$F/boot/$s/rk3568-anbernic-rg-ds-plus.dtb"; done
    printf '1\n' > "$F/boot/a/boot-confirm"    # the image's own slot can confirm its boot (b is an older slot)
    for p in 2 3; do head -c $((64 * 1048576)) /dev/zero | tr '\0' "$p" > "$F/dev/mmcblk0p$p"; echo $((64 * 2048)) > "$F/sys/class/block/mmcblk0p$p/size"; done
    echo "$F/dev/mmcblk0" > "$F/run/disk"; echo a > "$F/run/slot"
    printf '#!/bin/sh\nexit 0\n' > "$F/bin/mount"
    printf '#!/bin/sh\n# the second piece fails when DD_FAIL is set\nif [ -n "$DD_FAIL" ]; then for a in "$@"; do [ "$a" = seek=1 ] && exit 1; done; fi\nexec %s "$@"\n' "$REALDD" > "$F/bin/dd"
    chmod +x "$F/bin/mount" "$F/bin/dd"
    sed -e "s#/boot/#$F/boot/#g; s#/proc/sys/vm/drop_caches#/dev/null#; s#/sys/class/block/#$F/sys/class/block/#; s#\[ -b \"\$PART\" \]#[ -f \"\$PART\" ]#" \
        "$UPD" > "$F/update"
}
# pkg <case> <version> <fill byte>: a 40 MB package for the Plus in <case>/data/banana/updates
pkg() {
    d=$OUT/$1/pkgsrc; rm -rf "${d:?}"; U=banana-rgds-plus-$2.update; mkdir -p "$d/$U"
    echo "kernel-$2" > "$d/$U/Image"; echo "dtb-$2" > "$d/$U/rk3568-anbernic-rg-ds-plus.dtb"
    head -c $((40 * 1048576)) /dev/zero | tr '\0' "$3" > "$d/$U/rootfs.squashfs"
    printf '1\n' > "$d/$U/boot-confirm"
    echo "$2" > "$d/$U/VERSION"; echo rgds-plus > "$d/$U/board"
    (cd "$d/$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
    tar -cf "$OUT/$1/data/banana/updates/$U.tar" -C "$d" "$U"; rm -rf "${d:?}"
    echo "$OUT/$1/data/banana/updates/$U.tar"
}
pkg_legacy() {   # pkg_legacy <case> <version> <byte>: a package from before boot confirmation (no boot-confirm)
    P=$(pkg "$1" "$2" "$3"); d=$OUT/$1/legacy; rm -rf "$d"; mkdir -p "$d"
    tar -xf "$P" -C "$d"; rm -f "$d"/*/boot-confirm
    sed -i '/ boot-confirm$/d' "$d"/*/sha256sums
    tar -cf "$P" -C "$d" "$(ls "$d")"; rm -rf "$d"
    echo "$P"
}
run() {
    F=$OUT/$1; shift
    env PATH="$F/bin:$PATH" BANANA_RUN=$F/run BANANA_DATA=$F/data/banana BANANA_BOOT=$F/boot \
        BANANA_BOARD=rgds-plus BANANA_VERSION=0.5.2.2 $SH "$F/update" "$@" >/dev/null 2>&1
}
dflt() { sed -n 's/^DEFAULT *//p' "$OUT/$1/boot/extlinux/extlinux.conf" | head -n 1; }
trial() { cat "$OUT/$1/boot/trial" 2>/dev/null; }

# 1. an apply that works: slot b gets it and is the default
card ok; P=$(pkg ok 0.5.3 x)
run ok apply "$P" || bad "a good apply failed"
[ "$(dflt ok)" = b ] || bad "after a good apply the default is $(dflt ok), not b"
[ "$(cat "$OUT/ok/boot/b/Image")" = kernel-0.5.3 ] || bad "after a good apply slot b's kernel isn't the package's"
[ "$(cat "$OUT/ok/boot/b/boot-confirm")" = 1 ] || bad "a good apply didn't put the package's boot-confirm in slot b"
# the root goes to its own partition, never beside the kernel: the boot partition is 64 MB (genimage.cfg.in) and a
# real root is bigger than that, so a copy there filled the partition and the update stopped half done
[ -e "$OUT/ok/boot/b/rootfs.squashfs" ] && bad "a good apply copied the root into the boot partition"
# ...and nothing else: the kernel, the device tree and the boot confirmation, which is all the slot is for
for f in Image boot-confirm rk3568-anbernic-rg-ds-plus.dtb; do
    [ -f "$OUT/ok/boot/b/$f" ] || bad "a good apply left no $f in the boot slot"
done
[ "$(ls "$OUT/ok/boot/b" | wc -l)" = 3 ] || bad "a good apply left the boot slot holding: $(ls "$OUT/ok/boot/b" | tr '\n' ' ')"
[ "$(trial ok)" = "b a 0" ] || bad "after a good apply the trial is '$(trial ok)', not 'b a 0'"

# 2. a second apply before the restart (Updates opened again lists the package again), cut off while writing slot b,
# which is the default already: the next boot must not be the half-written slot (the running one, a, instead)
card again; P=$(pkg again 0.5.3 x); run again apply "$P" || bad "again: the first apply failed"
P2=$(pkg again 0.5.4 y)
DD_FAIL=1 run again apply "$P2" && bad "again: the cut-off apply reported success"
[ "$(dflt again)" = a ] || bad "a cut-off apply left the default on the half-written slot $(dflt again) (should be a, the running one)"
[ -z "$(trial again)" ] || bad "a cut-off apply left a trial behind: $(trial again)"

# 3. an apply cut off while writing slot b (default a), then Previous version (update switch): refused, slot b's root
# is half written
card switch; P=$(pkg switch 0.5.3 x)
DD_FAIL=1 run switch apply "$P" && bad "switch: the cut-off apply reported success"
[ "$(dflt switch)" = a ] || bad "switch: a cut-off apply moved the default to $(dflt switch)"
run switch switch && bad "Previous version after a cut-off apply switched to the half-written slot"
[ "$(dflt switch)" = a ] || bad "after a refused switch the default is $(dflt switch), not a"

# 4. the same card applied again (nothing cut off this time): slot b whole and the default
run switch apply "$P" || bad "switch: the apply after the cut-off one failed"
[ "$(dflt switch)" = b ] || bad "switch: after a good apply the default is $(dflt switch), not b"
[ "$(cat "$OUT/switch/boot/b/Image")" = kernel-0.5.3 ] || bad "switch: slot b's kernel isn't the package's after the good apply"
[ -e "$OUT/switch/boot/b/rootfs.squashfs" ] && bad "switch: the good apply copied the root into the boot partition"
[ "$(trial switch)" = "b a 0" ] || bad "switch: after a good apply the trial is '$(trial switch)', not 'b a 0'"
echo b > "$OUT/switch/run/slot"    # the restart after the apply: slot b is the running one now
run switch switch a || bad "switch: back to slot a refused (it holds a system)"
[ "$(dflt switch)" = a ] || bad "switch: back to a didn't happen"
[ "$(trial switch)" = "a b 0" ] || bad "switch: back to a left the trial '$(trial switch)', not 'a b 0'"

# 4b. cut off after the root, as the device tree is written: the slot has no kernel yet, so Previous version is refused
card dtbcut; P=$(pkg dtbcut 0.5.3 x)
printf '#!/bin/sh\nfor a; do case "$a" in */b/*.dtb) exit 1;; esac; done\nexec /bin/mv "$@"\n' > "$OUT/dtbcut/bin/mv"
chmod +x "$OUT/dtbcut/bin/mv"
mv() { for a; do case "$a" in */b/*.dtb) return 1;; esac; done; command mv "$@"; }
export -f mv
if run dtbcut apply "$P"; then bad "dtbcut: an apply without its device tree reported success"; fi
unset -f mv
[ -e "$OUT/dtbcut/boot/b/Image" ] && bad "dtbcut: slot b has a kernel before its device tree"
run dtbcut switch && bad "dtbcut: Previous version switched to a slot without its device tree"
[ "$(dflt dtbcut)" = a ] || bad "dtbcut: the default is $(dflt dtbcut), not a"
# 4c. a kernel the card doesn't keep whole: it never gets its name, so Previous version is refused
card badkernel; P=$(pkg badkernel 0.5.3 x)
printf '#!/bin/sh\n/bin/cp "$@" || exit 1\nfor a; do :; done\ncase "$a" in */b/Image*.new) echo rot >> "$a";; esac\n' > "$OUT/badkernel/bin/cp"
chmod +x "$OUT/badkernel/bin/cp"
cp() { command cp "$@" || return 1; case "${!#}" in */b/Image*.new) echo rot >> "${!#}";; esac; }
export -f cp
if run badkernel apply "$P"; then bad "badkernel: an apply whose kernel reads back wrong reported success"; fi
unset -f cp
[ -e "$OUT/badkernel/boot/b/Image" ] && bad "badkernel: slot b has a kernel that reads back wrong"
run badkernel switch && bad "badkernel: Previous version switched to a slot whose kernel reads back wrong"
[ "$(dflt badkernel)" = a ] || bad "badkernel: the default is $(dflt badkernel), not a"

# A UUID card can't install a system that would misidentify slot b as a.
card uuid
A=11111111-1111-4111-8111-111111111111 B=22222222-2222-4222-8222-222222222222
echo "PARTUUID=$A" > "$F/sys/class/block/mmcblk0p2/uevent"
echo "PARTUUID=$B" > "$F/sys/class/block/mmcblk0p3/uevent"
E=$F/boot/extlinux/extlinux.conf
sed -i "s/PARTLABEL=banana-root-a/PARTUUID=$A/;s/PARTLABEL=banana-root-b/PARTUUID=$B/" "$E"
P=$(pkg uuid 0.5.3 x)
D=$F/pkgsrc/banana-rgds-plus-0.5.3.update
mkdir -p "$F/pkgsrc"
tar -xf "$P" -C "$F/pkgsrc"
before=$(sha256sum < "$F/dev/mmcblk0p3")
run uuid apply "$D" && bad "uuid: accepted a label-only package"
echo 1 > "$D/root-partuuid"
run uuid apply "$D" && bad "uuid: accepted an unhashed marker"
(cd "$D" && sha256sum root-partuuid >> sha256sums)
sed -i "s/$B/$A/" "$E"
run uuid apply "$D" && bad "uuid: accepted slot a's UUID for b"
sed -i "/^LABEL b/,\$ s/$A/$B root=PARTLABEL=banana-root-b/" "$E"
run uuid apply "$D" && bad "uuid: accepted two roots"
[ "$(sha256sum < "$F/dev/mmcblk0p3")" = "$before" ] && [ "$(dflt uuid)" = a ] || bad "uuid: refused apply wrote the slot"
sed -i 's/ root=PARTLABEL=banana-root-b//' "$E"
run uuid apply "$D" && [ "$(dflt uuid)" = b ] || bad "uuid: apply to b"
echo b > "$F/run/slot"
run uuid switch a && [ "$(dflt uuid)" = a ] || bad "uuid: switch back to a"

# 5. a package whose sha256sums lists no kernel (a sums file cut short): refused before anything on the card changes,
# so Previous version (slot b's kernel) and slot b's root are as they were; and one without the root's line the same
for miss in Image rootfs.squashfs; do
    c=sums-$miss; card "$c"; P=$(pkg "$c" 0.5.3 x)
    d=$OUT/$c/re; mkdir -p "$d"; tar -xf "$P" -C "$d"; sed -i "/ $miss\$/d" "$d"/*/sha256sums; tar -cf "$P" -C "$d" "$(ls "$d")"; rm -rf "${d:?}"
    before=$(sha256sum < "$OUT/$c/dev/mmcblk0p3")
    run "$c" apply "$P" && bad "$c: a package whose sha256sums doesn't list $miss was installed"
    grep -q "^failed: .*sha256sums doesn't list $miss" "$OUT/$c/run/update-status" || bad "$c: the status doesn't say why: $(cat "$OUT/$c/run/update-status" 2>/dev/null)"
    [ "$(dflt "$c")" = a ] || bad "$c: the default moved to $(dflt "$c")"
    [ -z "$(trial "$c")" ] || bad "$c: a refused package left a trial behind: $(trial "$c")"
    [ "$(cat "$OUT/$c/boot/b/Image" 2>/dev/null)" = kernel-b-old ] || bad "$c: slot b's kernel (Previous version) is gone though nothing was installed"
    [ "$(sha256sum < "$OUT/$c/dev/mmcblk0p3")" = "$before" ] || bad "$c: slot b's root was written though the package was refused"
    [ -e "$OUT/$c/data/banana/updates/.unpack" ] && bad "$c: the unpacked package was left on the card"
done

# 5a. a sums file whose last line has no newline: that file is checked too, before anything on the card is written
card eof; P=$(pkg eof 0.5.3 x)
D=$F/pkgsrc; mkdir -p "$D"; tar -xf "$P" -C "$D"
U=banana-rgds-plus-0.5.3.update
(cd "$D/$U" && sha256sum boot-confirm ./*.dtb rootfs.squashfs Image | sed 's# \./# #' > sha256sums &&
    truncate -s -1 sha256sums) || exit 1
echo damaged > "$D/$U/Image"
tar -cf "$P" -C "$D" "$U"
before=$(sha256sum < "$F/dev/mmcblk0p3")
run eof apply "$P" && bad "eof: installed a kernel that doesn't match the last line of sha256sums"
grep -q '^failed: Image is damaged' "$F/run/update-status" || bad "eof: status is $(cat "$F/run/update-status")"
[ "$(dflt eof)" = a ] && [ ! -e "$F/boot/trial" ] && [ "$(cat "$F/boot/b/Image")" = kernel-b-old ] &&
    [ "$(sha256sum < "$F/dev/mmcblk0p3")" = "$before" ] || bad "eof: the card was changed before the check"
echo kernel-0.5.3 > "$D/$U/Image"
run eof apply "$D/$U" && [ "$(dflt eof)" = b ] || bad "eof: refused a good package whose sums end without a newline"

# 5b. a package with no device tree at all: refused before anything on the card is written
card nodtb; P=$(pkg nodtb 0.5.3 x)
d=$OUT/nodtb/redtb; mkdir -p "$d"; tar -xf "$P" -C "$d"
rm -f "$d"/*/*.dtb; sed -i '/\.dtb$/d' "$d"/*/sha256sums
tar -cf "$P" -C "$d" "$(ls "$d")"; rm -rf "$d"
run nodtb apply "$P" && bad "nodtb: a package with no device tree was installed"
[ "$(dflt nodtb)" = a ] || bad "nodtb: the default moved to a slot with no device tree"
[ -z "$(trial nodtb)" ] || bad "nodtb: a refused package left a trial behind: $(trial nodtb)"
[ "$(cat "$OUT/nodtb/boot/b/Image")" = kernel-b-old ] || bad "nodtb: slot b was written though the package was refused"
grep -q "the package has no device tree" "$OUT/nodtb/run/update-status" ||
    bad "nodtb: the status doesn't say why: $(cat "$OUT/nodtb/run/update-status" 2>/dev/null)"

# 5c. a device tree under another name: the slot's extlinux names the one it hasn't got, and without it U-Boot stops
# before the guard can go back. Refused before anything is written: the running slot stays the default, and slot b
# (Previous version) keeps its kernel, device tree and root (refused only at the switch, they were all overwritten)
card wrongdtb; P=$(pkg wrongdtb 0.5.3 x)
d=$OUT/wrongdtb/redtb; mkdir -p "$d"; tar -xf "$P" -C "$d"
for f in "$d"/*/rk3568-anbernic-rg-ds-plus.dtb; do mv "$f" "${f%/*}/other.dtb"; done
sed -i 's#rk3568-anbernic-rg-ds-plus\.dtb#other.dtb#' "$d"/*/sha256sums
tar -cf "$P" -C "$d" "$(ls "$d")"; rm -rf "$d"
before=$(sha256sum < "$OUT/wrongdtb/dev/mmcblk0p3")
run wrongdtb apply "$P" && bad "wrongdtb: a package with another device tree was installed"
[ "$(dflt wrongdtb)" = a ] || bad "wrongdtb: the default moved to a slot without its device tree"
[ -z "$(trial wrongdtb)" ] || bad "wrongdtb: a refused package left a trial behind: $(trial wrongdtb)"
grep -q "the package has no rk3568-anbernic-rg-ds-plus.dtb, the device tree slot b starts with" "$OUT/wrongdtb/run/update-status" ||
    bad "wrongdtb: the status doesn't say why: $(cat "$OUT/wrongdtb/run/update-status" 2>/dev/null)"
[ "$(cat "$OUT/wrongdtb/boot/b/Image" 2>/dev/null)" = kernel-b-old ] || bad "wrongdtb: slot b's kernel (Previous version) was overwritten by a refused package"
[ "$(cat "$OUT/wrongdtb/boot/b/rk3568-anbernic-rg-ds-plus.dtb" 2>/dev/null)" = dtb-b-old ] || bad "wrongdtb: slot b's device tree was removed by a refused package"
[ -e "$OUT/wrongdtb/boot/b/other.dtb" ] && bad "wrongdtb: the refused package's device tree was copied to slot b"
[ "$(sha256sum < "$OUT/wrongdtb/dev/mmcblk0p3")" = "$before" ] || bad "wrongdtb: slot b's root was written though the package was refused"

# 5d. slot b's label loads slot a's device tree (a hand-edited file): b's kernel would start with a's device tree, so
# the package is refused before anything is written
card crossdtb; P=$(pkg crossdtb 0.5.3 x)
sed -i '/^LABEL b$/,$ s#FDT /b/#FDT /a/#' "$OUT/crossdtb/boot/extlinux/extlinux.conf"
run crossdtb apply "$P" && bad "crossdtb: installed to a slot whose label loads the other slot's device tree"
[ "$(cat "$OUT/crossdtb/boot/b/Image" 2>/dev/null)" = kernel-b-old ] || bad "crossdtb: slot b was written though the package was refused"
grep -q "slot b's entry in extlinux.conf doesn't name its own" "$OUT/crossdtb/run/update-status" ||
    bad "crossdtb: the status doesn't say why: $(cat "$OUT/crossdtb/run/update-status" 2>/dev/null)"

# 5e. the partition slot b's root goes to isn't named banana-root-b (the kernel's root=PARTLABEL would boot another
# one): refused before it is written
card partname; P=$(pkg partname 0.5.3 x)
echo PARTNAME=banana-data > "$OUT/partname/sys/class/block/mmcblk0p3/uevent"
before=$(sha256sum < "$OUT/partname/dev/mmcblk0p3")
run partname apply "$P" && bad "partname: wrote a partition named otherwise than banana-root-b"
[ "$(sha256sum < "$OUT/partname/dev/mmcblk0p3")" = "$before" ] || bad "partname: the partition was written though it isn't slot b's"
grep -q "is named banana-data, not banana-root-b" "$OUT/partname/run/update-status" ||
    bad "partname: the status doesn't say why: $(cat "$OUT/partname/run/update-status" 2>/dev/null)"
# ...and named right, it is written as usual
card partok; P=$(pkg partok 0.5.3 x)
echo PARTNAME=banana-root-b > "$OUT/partok/sys/class/block/mmcblk0p3/uevent"
run partok apply "$P" || bad "partok: an apply to a partition named banana-root-b failed"
[ "$(dflt partok)" = b ] || bad "partok: after a good apply the default is $(dflt partok), not b"

# 6. an apply (and a switch) while another is installing: refused, and the running one's progress line left alone
card busy; P=$(pkg busy 0.5.3 x)
echo "writing 42%" > "$OUT/busy/run/update-status"; mkdir -p "$OUT/busy/data/banana/updates/.unpack"; echo part > "$OUT/busy/data/banana/updates/.unpack/keep"
( flock 7; sleep 4 ) 7> "$OUT/busy/run/update-apply.lock" &
HOLD=$!; sleep 0.5
run busy apply "$P" && bad "busy: a second apply ran beside the first"
run busy apply /nonexistent && bad "busy: a second apply (no such package) reported success"
run busy switch b && bad "busy: a switch ran beside an apply"
[ "$(cat "$OUT/busy/run/update-status")" = "writing 42%" ] || bad "busy: the running apply's status was overwritten: $(cat "$OUT/busy/run/update-status")"
[ -f "$OUT/busy/data/banana/updates/.unpack/keep" ] || bad "busy: the running apply's unpacked package was deleted under it"
[ "$(dflt busy)" = a ] || bad "busy: the default moved to $(dflt busy)"
wait $HOLD
run busy apply "$P" || bad "busy: the apply after the first one ended failed"
[ "$(dflt busy)" = b ] || bad "busy: after a good apply the default is $(dflt busy), not b"

# 7. Previous version to a slot from before boot confirmation (no boot-confirm): it starts as it did, not on trial
card unmarked; run unmarked switch b || bad "unmarked: Previous version to an older slot was refused"
[ "$(dflt unmarked)" = b ] || bad "unmarked: the default is $(dflt unmarked), not b"
[ -z "$(trial unmarked)" ] || bad "unmarked: an older slot was put on trial: $(trial unmarked)"

# 7b. the target slot's extlinux label names another slot's root (a hand-edited or corrupted file): switching to it
# would boot the wrong root, so it is refused and the running slot stays the default
card badroot
sed -i '/^LABEL b$/,/^LABEL a$/ s/banana-root-b/banana-root-a/' "$OUT/badroot/boot/extlinux/extlinux.conf"
run badroot switch b && bad "badroot: switched to a label whose root is another slot"
[ "$(dflt badroot)" = a ] || bad "badroot: the default moved to $(dflt badroot) though the label is corrupt"
[ -z "$(trial badroot)" ] || bad "badroot: a corrupt switch left a trial behind"

# 8. a package from before boot confirmation: its slot can't make boot-ok, so it isn't put on trial, and a stale mark
# the slot had (another package's) goes with it
card legacy; printf '1\n' > "$OUT/legacy/boot/b/boot-confirm"
P=$(pkg_legacy legacy 0.5.3 z)
run legacy apply "$P" || bad "legacy: applying a package from before boot confirmation failed"
[ "$(dflt legacy)" = b ] || bad "legacy: the default is $(dflt legacy), not b"
[ -e "$OUT/legacy/boot/b/boot-confirm" ] && bad "legacy: the package without boot-confirm left an old one in slot b"
[ -z "$(trial legacy)" ] || bad "legacy: a package that can't confirm its boot was put on trial: $(trial legacy)"

# 9. the trial mark cut off while it is written: the update fails, the running slot stays the default, and no trial is
# left. A directory named trial makes mv move trial.new inside it (a write that seemed to work and didn't); the check
# after the rename must catch that as well
card trialfail; P=$(pkg trialfail 0.5.3 x); mkdir -p "$OUT/trialfail/boot/trial"
run trialfail apply "$P" && bad "trialfail: an apply whose trial mark couldn't be written reported success"
[ "$(dflt trialfail)" = a ] || bad "trialfail: the default moved to $(dflt trialfail) though the trial failed"
[ -f "$OUT/trialfail/boot/trial" ] && bad "trialfail: a trial file was left behind"
grep -q "can't mark slot b" "$OUT/trialfail/run/update-status" || bad "trialfail: the status doesn't say why: $(cat "$OUT/trialfail/run/update-status" 2>/dev/null)"
[ -e "$OUT/trialfail/boot/trial.new" ] && bad "trialfail: trial.new was left behind"

# 10. extlinux.conf cut off after the trial was written: the update fails with the default still a, and slot a's next
# boot (its menu) sees a trial for another slot and clears it, so the update is offered again instead of a fallback
card exfail; P=$(pkg exfail 0.5.3 x)
printf '#!/bin/sh\nfor a; do case "$a" in */extlinux.conf) exit 1;; esac; done\nexec /bin/mv "$@"\n' > "$OUT/exfail/bin/mv"
chmod +x "$OUT/exfail/bin/mv"
mv() { for a; do case "$a" in */extlinux.conf) return 1;; esac; done; command mv "$@"; }
export -f mv
if run exfail apply "$P"; then bad "exfail: an apply whose switch couldn't be written reported success"; fi
unset -f mv
[ "$(dflt exfail)" = a ] || bad "exfail: the default moved to $(dflt exfail) though extlinux couldn't be written"
[ "$(trial exfail)" = "b a 0" ] || bad "exfail: the trial is '$(trial exfail)', not 'b a 0'"
grep -q "can't write the boot menu's default" "$OUT/exfail/run/update-status" || bad "exfail: the status doesn't say why: $(cat "$OUT/exfail/run/update-status" 2>/dev/null)"
mkdir -p "$OUT/exfail/run/banana"; cp "$OUT/exfail/run/slot" "$OUT/exfail/run/banana/slot"
env BOOTGUARD_ROOT="$OUT/exfail" BOOTGUARD_WAIT=1 sh "$GUARD" early >/dev/null 2>&1 ||
    bad "exfail: the guard failed on the leftover trial"
[ -e "$OUT/exfail/boot/trial" ] && bad "exfail: the guard left another slot's trial on the card"

# 11. a second Banana card in the handheld (the RG DS Plus's second slot, mmcblk2): the kernel's root=PARTLABEL can
# have taken its root, so the card the update writes may not be the one U-Boot starts. Apply and switch are refused,
# nothing on either card written; this card's own partitions with their names (mmcblk0p2/3) don't count as another
card twocards; P=$(pkg twocards 0.5.3 x)
for p in 2 3; do mkdir -p "$OUT/twocards/sys/class/block/mmcblk0p$p"; done
echo PARTNAME=banana-root-a > "$OUT/twocards/sys/class/block/mmcblk0p2/uevent"
echo PARTNAME=banana-root-b > "$OUT/twocards/sys/class/block/mmcblk0p3/uevent"
run twocards apply "$P" || bad "twocards: an apply with only this card's own named partitions was refused"
[ "$(dflt twocards)" = b ] || bad "twocards: the apply with one card didn't switch to b"
echo b > "$OUT/twocards/run/slot"
for p in 2 3; do mkdir -p "$OUT/twocards/sys/class/block/mmcblk2p$p"; done
echo PARTNAME=banana-root-a > "$OUT/twocards/sys/class/block/mmcblk2p2/uevent"
echo PARTNAME=banana-root-b > "$OUT/twocards/sys/class/block/mmcblk2p3/uevent"
before=$(sha256sum < "$OUT/twocards/dev/mmcblk0p2")
P2=$(pkg twocards 0.5.4 y)
run twocards apply "$P2" && bad "twocards: an apply with a second Banana card in the handheld went ahead"
grep -q "another BananaOS card is in the handheld (/dev/mmcblk2)" "$OUT/twocards/run/update-status" ||
    bad "twocards: the status doesn't say why: $(cat "$OUT/twocards/run/update-status" 2>/dev/null)"
[ "$(sha256sum < "$OUT/twocards/dev/mmcblk0p2")" = "$before" ] || bad "twocards: slot a's root was written with two cards in"
[ "$(cat "$OUT/twocards/boot/a/Image")" = kernel-a-old ] || bad "twocards: slot a's kernel was written with two cards in"
[ "$(dflt twocards)" = b ] || bad "twocards: the default moved to $(dflt twocards) with two cards in"
run twocards switch && bad "twocards: Previous version switched slots with a second Banana card in the handheld"
[ "$(dflt twocards)" = b ] || bad "twocards: the refused switch moved the default to $(dflt twocards)"

# 12. the RG DDS card: OpenABL's Boot Loader Specification entries (loader/loader.conf's default names
# loader/entries/banana-<slot>.conf, which names a gzipped EFI-stub kernel) instead of extlinux.conf. An apply
# compresses the kernel, writes the slot's entry and switches the default; Previous version goes back
blscard() {
    F=$OUT/$1; rm -rf "${F:?}"; mkdir -p "$F"/{boot/loader/entries,boot/a,dev,run,data/banana/updates,sys/class/block/mmcblk0p2,sys/class/block/mmcblk0p3,bin}
    printf 'default banana-a.conf\ntimeout 0\n' > "$F/boot/loader/loader.conf"
    cat > "$F/dds.dts" <<'EOF'
/dts-v1/;
/ {
    soc@0 {
        ufshc@1d84000 { status = "disabled"; };
        phy@1d80000 { status = "disabled"; };
        crypto@1d88000 { status = "disabled"; };
    };
};
EOF
    dtc -q -I dts -O dtb -o "$F/boot/a/sm7675-anbernic-rg-dds.dtb" "$F/dds.dts"
    rm "$F/dds.dts"
    echo "kernel-a-old" | gzip -9 -n > "$F/boot/a/Image.gz"
    printf '1\n' > "$F/boot/a/boot-confirm"
    cat > "$F/boot/loader/entries/banana-a.conf" <<EOF
title BananaOS (slot a)
sort-key banana-a
linux /a/Image.gz
devicetree /a/sm7675-anbernic-rg-dds.dtb
options root=PARTLABEL=banana-root-a rootfstype=squashfs ro rootwait quiet
EOF
    for p in 2 3; do head -c $((64 * 1048576)) /dev/zero | tr '\0' "$p" > "$F/dev/mmcblk0p$p"; echo $((64 * 2048)) > "$F/sys/class/block/mmcblk0p$p/size"; done
    echo "$F/dev/mmcblk0" > "$F/run/disk"; echo a > "$F/run/slot"
    printf '#!/bin/sh\nexit 0\n' > "$F/bin/mount"
    printf '#!/bin/sh\n# the second piece fails when DD_FAIL is set\nif [ -n "$DD_FAIL" ]; then for a in "$@"; do [ "$a" = seek=1 ] && exit 1; done; fi\nexec %s "$@"\n' "$REALDD" > "$F/bin/dd"
    chmod +x "$F/bin/mount" "$F/bin/dd"
    sed -e "s#/boot/#$F/boot/#g; s#/proc/sys/vm/drop_caches#/dev/null#; s#/sys/class/block/#$F/sys/class/block/#; s#\[ -b \"\$PART\" \]#[ -f \"\$PART\" ]#" \
        "$UPD" > "$F/update"
}
pkgbls() {   # pkgbls <case> <version> <fill byte>: the DDS's package (SM7675 device tree, board rgdds)
    d=$OUT/$1/pkgsrc; rm -rf "${d:?}"; U=banana-rgdds-$2.update; mkdir -p "$d/$U"
    printf 'kernel-%s\n' "$2" | gzip -9 -n > "$d/$U/Image"
    cat > "$d/$U/dds.dts" <<'EOF'
/dts-v1/;
/ {
    soc@0 {
        ufshc@1d84000 { status = "disabled"; };
        phy@1d80000 { status = "disabled"; };
        crypto@1d88000 { status = "disabled"; };
    };
};
EOF
    dtc -q -I dts -O dtb -o "$d/$U/sm7675-anbernic-rg-dds.dtb" "$d/$U/dds.dts"
    rm "$d/$U/dds.dts"
    head -c $((40 * 1048576)) /dev/zero | tr '\0' "$3" > "$d/$U/rootfs.squashfs"
    printf '1\n' > "$d/$U/boot-confirm"
    echo "$2" > "$d/$U/VERSION"; echo rgdds > "$d/$U/board"
    (cd "$d/$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
    tar -cf "$OUT/$1/data/banana/updates/$U.tar" -C "$d" "$U"; rm -rf "${d:?}"
    echo "$OUT/$1/data/banana/updates/$U.tar"
}
runbls() {
    F=$OUT/$1; shift
    env PATH="$F/bin:$PATH" BANANA_RUN=$F/run BANANA_DATA=$F/data/banana BANANA_BOOT=$F/boot \
        BANANA_BOARD=rgdds BANANA_VERSION=0.5.2.2 $SH "$F/update" "$@" >/dev/null 2>&1
}
# dfltbls <case>: the entry OpenABL v1.3 starts: default is a glob against the file names, .conf included, and with no
# match the first entry by sort-key starts
dfltbls() {
    pat=$(sed -n 's/^default[[:space:]]*//p' "$OUT/$1/boot/loader/loader.conf" | tail -n 1)
    for e in "$OUT/$1"/boot/loader/entries/*.conf; do
        # shellcheck disable=SC2254
        case ${e##*/} in $pat) basename "$e" .conf; return ;; esac
    done
    for e in "$OUT/$1"/boot/loader/entries/*.conf; do
        echo "$(sed -n 's/^sort-key //p' "$e") $(basename "$e" .conf)"
    done | LC_ALL=C sort | head -n 1 | cut -d' ' -f2
}
blscard bls; P=$(pkgbls bls 0.5.3 x)
runbls bls apply "$P" || bad "bls: a good apply failed: $(cat "$OUT/bls/run/update-status" 2>/dev/null)"
[ "$(dfltbls bls)" = banana-b ] || bad "bls: after a good apply the default is $(dfltbls bls), not banana-b"
[ "$(gzip -dc "$OUT/bls/boot/b/Image.gz" 2>/dev/null)" = kernel-0.5.3 ] || bad "bls: slot b's kernel isn't the package's, gzipped"
[ -e "$OUT/bls/boot/b/Image" ] && bad "bls: the uncompressed kernel was left in slot b"
[ "$(fdtget "$OUT/bls/boot/b/sm7675-anbernic-rg-dds.dtb" /soc@0/ufshc@1d84000 status)" = disabled ] || bad "bls: slot b's device tree isn't the package's"
[ -f "$OUT/bls/boot/loader/entries/banana-b.conf" ] || bad "bls: slot b has no boot entry"
grep -q '^linux /b/Image.gz$' "$OUT/bls/boot/loader/entries/banana-b.conf" || bad "bls: slot b's entry doesn't name its kernel: $(cat "$OUT/bls/boot/loader/entries/banana-b.conf")"
grep -q '^devicetree /b/sm7675-anbernic-rg-dds.dtb$' "$OUT/bls/boot/loader/entries/banana-b.conf" || bad "bls: slot b's entry doesn't name its device tree"
grep -q 'root=PARTLABEL=banana-root-b' "$OUT/bls/boot/loader/entries/banana-b.conf" || bad "bls: slot b's entry doesn't name its root"
[ "$(trial bls)" = "b a 0" ] || bad "bls: after a good apply the trial is '$(trial bls)', not 'b a 0'"
# cut off as the device tree is written: no kernel yet, so Previous version is refused
blscard blscut; P=$(pkgbls blscut 0.5.3 x)
cp "$OUT/dtbcut/bin/mv" "$OUT/blscut/bin/mv"
mv() { for a; do case "$a" in */b/*.dtb) return 1;; esac; done; command mv "$@"; }
export -f mv
if runbls blscut apply "$P"; then bad "blscut: an apply without its device tree reported success"; fi
unset -f mv
[ -e "$OUT/blscut/boot/b/Image.gz" ] && bad "blscut: slot b has a kernel before its device tree"
runbls blscut switch && bad "blscut: Previous version switched to a slot without its device tree"
[ "$(dfltbls blscut)" = banana-a ] || bad "blscut: the default is $(dfltbls blscut), not banana-a"
# a kernel the card doesn't keep whole never gets its name
blscard blsbad; P=$(pkgbls blsbad 0.5.3 x)
cp "$OUT/badkernel/bin/cp" "$OUT/blsbad/bin/cp"
cp() { command cp "$@" || return 1; case "${!#}" in */b/Image*.new) echo rot >> "${!#}";; esac; }
export -f cp
if runbls blsbad apply "$P"; then bad "blsbad: an apply whose kernel reads back wrong reported success"; fi
unset -f cp
[ -e "$OUT/blsbad/boot/b/Image.gz" ] && bad "blsbad: slot b has a kernel that reads back wrong"
[ "$(dfltbls blsbad)" = banana-a ] || bad "blsbad: the default is $(dfltbls blsbad), not banana-a"
echo b > "$OUT/bls/run/slot"    # the restart after the apply
runbls bls switch a || bad "bls: Previous version back to a refused"
[ "$(dfltbls bls)" = banana-a ] || bad "bls: back to a didn't happen: $(dfltbls bls)"
[ "$(trial bls)" = "a b 0" ] || bad "bls: back to a left the trial '$(trial bls)', not 'a b 0'"
# a package whose device tree isn't the one slot b's entry names: the slot's entry is rewritten from the package,
# so the old tree's entry never points at a missing file
runbls bls apply "$(pkgbls bls 0.5.4 y)" || bad "bls: the second apply failed"
grep -q "^devicetree /a/sm7675-anbernic-rg-dds.dtb$" "$OUT/bls/boot/loader/entries/banana-a.conf" || bad "bls: slot a's entry lost its device tree"
echo b > "$OUT/bls/run/slot"; runbls bls switch a || bad "bls: couldn't select slot a before rejection checks"
echo a > "$OUT/bls/run/slot"
# Invalid DDS payloads are rejected before slot b is touched; BLS cannot use the universal or RG DS package.
rejectbls() {
    name=$1; package=$2
    cp "$OUT/bls/dev/mmcblk0p3" "$OUT/$name.root-before"
    runbls bls apply "$package" && bad "bls: accepted invalid $name package"
    cmp -s "$OUT/$name.root-before" "$OUT/bls/dev/mmcblk0p3" || bad "bls: $name package changed the inactive root"
    [ "$(dfltbls bls)" = banana-a ] || bad "bls: $name package changed the default"
}
P=$(pkgbls bls 0.5.5 z)
TMP=$OUT/bls/bad-gzip; mkdir -p "$TMP"; tar -xf "$P" -C "$TMP"
U=$(echo "$TMP"/*); printf 'not gzip\n' > "$U/Image"; (cd "$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
tar -cf "$OUT/bls/bad-gzip.tar" -C "$TMP" "$(basename "$U")"
rejectbls "bad-gzip" "$OUT/bls/bad-gzip.tar"
TMP=$OUT/bls/bad-dtb; mkdir -p "$TMP"; tar -xf "$P" -C "$TMP"
U=$(echo "$TMP"/*)
cat > "$TMP/bad.dts" <<'EOF'
/dts-v1/;
/ {
    soc@0 {
        ufshc@1d84000 { status = "okay"; };
        phy@1d80000 { status = "disabled"; };
        crypto@1d88000 { status = "disabled"; };
    };
};
EOF
dtc -q -I dts -O dtb -o "$U/sm7675-anbernic-rg-dds.dtb" "$TMP/bad.dts"
(cd "$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
tar -cf "$OUT/bls/bad-dtb.tar" -C "$TMP" "$(basename "$U")"
rejectbls "bad-dtb" "$OUT/bls/bad-dtb.tar"
TMP=$OUT/bls/foreign; mkdir -p "$TMP"; tar -xf "$P" -C "$TMP"
U=$(echo "$TMP"/*); echo universal > "$U/board"; (cd "$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
tar -cf "$OUT/bls/foreign.tar" -C "$TMP" "$(basename "$U")"
rejectbls "foreign" "$OUT/bls/foreign.tar"
TMP=$OUT/bls/extra-dtb; mkdir -p "$TMP"; tar -xf "$P" -C "$TMP"
U=$(echo "$TMP"/*); cp "$U/sm7675-anbernic-rg-dds.dtb" "$U/unexpected.dtb"; (cd "$U" && sha256sum Image ./*.dtb rootfs.squashfs boot-confirm | sed 's# \./# #' > sha256sums)
tar -cf "$OUT/bls/extra-dtb.tar" -C "$TMP" "$(basename "$U")"
rejectbls "extra-dtb" "$OUT/bls/extra-dtb.tar"
# A BLS operation must have the card/slot identity rcS recorded; it must not guess a target.
blscard norun; P=$(pkgbls norun 0.5.6 q); rm "$OUT/norun/run/disk"
runbls norun apply "$P" && bad "bls: applied without the running disk identity"
[ "$(head -c 1 "$OUT/norun/dev/mmcblk0p3")" = 3 ] || bad "bls: missing disk identity wrote the inactive root"
blscard noslot; P=$(pkgbls noslot 0.5.7 r); echo invalid > "$OUT/noslot/run/slot"
runbls noslot apply "$P" && bad "bls: applied without a valid running slot"
[ "$(head -c 1 "$OUT/noslot/dev/mmcblk0p3")" = 3 ] || bad "bls: invalid slot identity wrote the inactive root"
# no boot menu (/boot not mounted): the packages are still listed, and nothing is written
blscard noboot; P=$(pkgbls noboot 0.5.8 s); rm -r "$OUT/noboot/boot/loader"
runbls noboot list || bad "bls: the packages can't be listed without a boot menu"
runbls noboot apply "$P" && bad "bls: applied without a boot menu"
[ "$(head -c 1 "$OUT/noboot/dev/mmcblk0p3")" = 3 ] || bad "bls: a missing boot menu wrote the inactive root"
listed=$(env PATH="$OUT/bls/bin:$PATH" BANANA_RUN="$OUT/bls/run" BANANA_DATA="$OUT/bls/data/banana" \
    BANANA_BOOT="$OUT/bls/boot" BANANA_BOARD=rgdds bash --posix "$OUT/bls/update" list)
echo "$listed" | grep -q 'banana-rgdds-0.5.5.update.tar.*rgdds$' || bad "bls: local package list doesn't identify rgdds names"
# a card from up to 0.7.0: its default matches no entry, so b runs by its sort-key. Written over, a must not start
# before it is whole, and Previous version must reach a slot whatever the sort-keys are
blscard legacy
printf 'default banana-a\ntimeout 0\n' > "$OUT/legacy/boot/loader/loader.conf"
cp -r "$OUT/legacy/boot/a" "$OUT/legacy/boot/b"
sed -e 's#/a/#/b/#g' -e 's/banana-root-a/banana-root-b/' -e 's/^sort-key .*/sort-key a-first/' \
    "$OUT/legacy/boot/loader/entries/banana-a.conf" > "$OUT/legacy/boot/loader/entries/banana-b.conf"
echo b > "$OUT/legacy/run/slot"
[ "$(dfltbls legacy)" = banana-b ] || bad "legacy: the sort-key doesn't pick b: $(dfltbls legacy)"
runbls legacy switch a || bad "legacy: switch to a refused"
[ "$(dfltbls legacy)" = banana-a ] || bad "legacy: b still starts, by its sort-key, after the switch to a"
printf 'default banana-a\ntimeout 0\n' > "$OUT/legacy/boot/loader/loader.conf"
sed -i 's/^sort-key .*/sort-key a-first/' "$OUT/legacy/boot/loader/entries/banana-a.conf"
sed -i 's/^sort-key .*/sort-key z-last/' "$OUT/legacy/boot/loader/entries/banana-b.conf"
P=$(pkgbls legacy 0.5.9 l)
DD_FAIL=1 runbls legacy apply "$P" && bad "legacy: the cut-off apply reported success"
[ "$(dfltbls legacy)" = banana-b ] || bad "legacy: the half-written slot a would start"
runbls legacy apply "$P" || bad "legacy: the apply failed: $(cat "$OUT/legacy/run/update-status" 2>/dev/null)"
[ "$(dfltbls legacy)" = banana-a ] || bad "legacy: after the apply $(dfltbls legacy) starts, not banana-a"
blscard badentry
mkdir -p "$OUT/badentry/boot/b"
cp "$OUT/badentry/boot/a/Image.gz" "$OUT/badentry/boot/b/Image.gz"
cp "$OUT/badentry/boot/a/sm7675-anbernic-rg-dds.dtb" "$OUT/badentry/boot/b/sm7675-anbernic-rg-dds.dtb"
sed -e 's#/a/#/b/#g' -e 's/banana-root-a/banana-root-b/' \
    "$OUT/badentry/boot/loader/entries/banana-a.conf" > "$OUT/badentry/boot/loader/entries/banana-b.conf"
sed -i 's/options root=PARTLABEL=banana-root-b/options root=PARTLABEL=banana-root-b root=PARTLABEL=banana-root-a/' \
    "$OUT/badentry/boot/loader/entries/banana-b.conf"
runbls badentry switch b && bad "bls: switched to an entry with duplicate roots"
[ "$(dfltbls badentry)" = banana-a ] || bad "bls: duplicate-root entry changed the default"
blscard incomplete
mkdir -p "$OUT/incomplete/boot/b"
cp "$OUT/incomplete/boot/a/Image.gz" "$OUT/incomplete/boot/b/Image.gz"
cp "$OUT/incomplete/boot/a/sm7675-anbernic-rg-dds.dtb" "$OUT/incomplete/boot/b/sm7675-anbernic-rg-dds.dtb"
sed -e 's#/a/#/b/#g' -e 's/banana-root-a/banana-root-b/' \
    "$OUT/incomplete/boot/loader/entries/banana-a.conf" > "$OUT/incomplete/boot/loader/entries/banana-b.conf"
rm "$OUT/incomplete/boot/b/sm7675-anbernic-rg-dds.dtb"
runbls incomplete switch b && bad "bls: switched to an entry with a missing device tree"
[ "$(dfltbls incomplete)" = banana-a ] || bad "bls: incomplete target entry changed the default"
blscard missingloader
rm "$OUT/missingloader/boot/loader/loader.conf"
mkdir -p "$OUT/missingloader/boot/extlinux"
printf 'DEFAULT a\n' > "$OUT/missingloader/boot/extlinux/extlinux.conf"
P=$(pkgbls missingloader 0.5.8 m)
runbls missingloader apply "$P" && bad "bls: applied with no OpenABL loader.conf"
[ ! -e "$OUT/missingloader/boot/extlinux/extlinux.conf.new" ] || bad "bls: DDS wrote an extlinux fallback"
[ "$(head -c 1 "$OUT/missingloader/dev/mmcblk0p3")" = 3 ] || bad "bls: missing loader.conf changed the inactive root"


[ $fails = 0 ] && echo "update-apply: all passed ($SH)"
exit $((fails > 0))
