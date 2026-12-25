#!/bin/sh
# Host only: inspect the built image, then grow a private regular file. No loop devices or mounts.
set -eu
cd "$(dirname "$0")/../.."
repo=$PWD
out=${1:-$repo/output/rgdds}
out=$(cd "$out" && pwd)
PATH=$out/host/bin:$PATH
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$out/images"
image=banana-rgdds.img
dtb=sm7675-anbernic-rg-dds.dtb
[ -f "$image" ]
sfdisk --verify "$image"
[ "$(partx -gr -o NR,START,SECTORS,NAME "$image")" = '1 32768 131072 boot
2 163840 524288 banana-root-a
3 688128 524288 banana-root-b' ]
[ "$(sfdisk --part-type "$image" 1)" = C12A7328-F81F-11D2-BA4B-00A0C93EC93B ]
mkdir "$work/esp"
mcopy -i "$image@@16777216" -s ::/loader ::/a "$work/esp/"
[ "$(cat "$work/esp/loader/loader.conf")" = 'default banana-a.conf
timeout 0' ]
entry=$work/esp/loader/entries/banana-a.conf
awk -v dtb="/a/$dtb" '$1=="linux" && $2=="/a/Image.gz" {k++} $1=="devicetree" && $2==dtb {d++} $1=="options" {for(i=2;i<=NF;i++) opt[$i]++} END {exit !(k==1 && d==1 && opt["root=PARTLABEL=banana-root-a"]==1 && opt["rootfstype=squashfs"] && opt["ro"] && opt["rootwait"])}' "$entry"
[ "$(cat "$work/esp/a/boot-confirm")" = 1 ]
gzip -dc "$work/esp/a/Image.gz" | cmp - Image
[ "$(head -c2 Image)" = MZ ]
pe=$(od -An -tu4 -j60 -N4 Image | tr -d ' ')
[ "$(od -An -tx1 -j "$pe" -N6 Image | tr -d ' \n')" = 5045000064aa ]
cmp "$work/esp/a/$dtb" "$dtb"
for node in ufshc@1d84000 phy@1d80000 crypto@1d88000; do
    [ "$(fdtget "$dtb" "/soc@0/$node" status)" = disabled ]
    cp "$dtb" "$work/$dtb"
    fdtput -t s "$work/$dtb" "/soc@0/$node" status okay
    if BINARIES_DIR=$work sh "$repo/buildroot/board/rgdds/post-image.sh" "$work" rgdds 2> "$work/reject"; then exit 1; fi
    grep -Fq "Refusing SD image: $node" "$work/reject"
done
cmp -n "$(stat -c %s rootfs.squashfs)" -i 83886080:0 "$image" rootfs.squashfs
[ "$(unsquashfs -cat rootfs.squashfs etc/banana/board)" = rgdds ]
unsquashfs -cat rootfs.squashfs etc/inittab | grep -q '^::respawn:/usr/bin/banana-ui-session$'
unsquashfs -ls rootfs.squashfs > "$work/files"
unsquashfs -cat rootfs.squashfs etc/banana/systems.conf |
    awk '/^\[/ {nds = $0 == "[nds]"}
        nds && /^(run|perf) = / {n++; ok += $0 == "run = /usr/libexec/banana/run-bananads %ROM%" || $0 == "perf = steady"}
        END {exit !(n == 2 && ok == 2)}'
for bin in banana-ui bananafront bananad bananads run-bananads bash fdtget alsaucm ucm.conf AnbernicRGDDS.conf \
    adsp2.mbn wpss.mbn msbtfw12.mbn aw883xx_acf.bin gambatte_libretro.so mgba_libretro.so; do
    grep -Fq "/$bin" "$work/files" || { echo "Missing $bin in rootfs" >&2; exit 1; }
done
for s in zfast-lcd zfast-crt sharp-bilinear; do
    unsquashfs -cat rootfs.squashfs "usr/lib/superdrastic/shaders/$s.frag" | grep -q gl_FragColor ||
        { echo "Missing the shader $s in rootfs" >&2; exit 1; }
done
if grep -Ei '/(ghost|rocknix|ufshcd[^/]*)$' "$work/files"; then exit 1; fi
u=banana-rgdds-$(cat "$repo/VERSION").update
tar -xf "$u.tar" -C "$work"
(cd "$work/$u" && sha256sum -c sha256sums && [ "$(cat board)" = rgdds ])
cmp "$work/$u/Image" "$work/esp/a/Image.gz"
for payload in "$dtb" boot-confirm rootfs.squashfs; do cmp "$work/$u/$payload" "$payload"; done

# Run firstboot with real GPT operations. Substitute only kernel partition notifications,
# sysfs, and the formatter (record which partition it would format, then simulate power loss).
card=$work/mmcblk1
cp --reflink=auto --sparse=always "$image" "$card"
truncate -s 1G "$card"
mkdir -p "$work/sys/mmcblk1" "$work/sys/mmcblk1p4" "$work/bin"
echo 2097152 > "$work/sys/mmcblk1/size"
cat > "$work/bin/mkfs.exfat" <<'EOF'
#!/bin/sh
echo "$*" >> "$work/formats"
[ -n "${resume:-}" ]
EOF
chmod +x "$work/bin/mkfs.exfat"
export work PATH="$work/bin:$PATH"
sed -e 's|/sys/class/block/|$work/sys/|g;s|/dev/kmsg|$work/log|g' \
    -e '/^    partx --add /c\    partx -gr --nr 4 -o START "$DISK" > "$work/sys/mmcblk1p4/start"; partx -gr --nr 4 -o SECTORS "$DISK" > "$work/sys/mmcblk1p4/size"' \
    -e '/^    for i in 1 2 3 /d' "$repo/system/rootfs/usr/libexec/banana/firstboot" > "$work/firstboot"
if sh "$work/firstboot" "$card"; then exit 1; fi
[ "$(cat "$work/formats")" = "-L BANANA ${card}p4" ]
[ "$(partx -gr --nr 4 -o NAME "$card")" = banana-new ]
resume=1 sh "$work/firstboot" --format "$card"
[ "$(partx -gr --nr 4 -o NAME "$card")" = banana-data ]
sfdisk --verify "$card"
# A failed or unrelated p4 must never reach a writable mount, even if exFAT would accept it.
eval "$(sed -n '/^check_data() {/,/^}/p; /^mount_data() {/,/^}/p' "$repo/system/rootfs/etc/init.d/rcS")"
BOARD=rgdds DISK=$card
data() { echo mounted >> "$work/mounts"; }
mount_data
[ "$(cat "$work/mounts")" = mounted ]
for label in banana-data foreign; do
    sfdisk --part-label "$card" 4 "$label" >/dev/null
    if sh "$work/firstboot" --format "$card"; then exit 1; fi
done
if mount_data; then exit 1; fi
[ "$(cat "$work/mounts")" = mounted ]
[ "$(wc -l < "$work/formats")" -eq 2 ]
cmp -i 16777216:16777216 -n $(((1212416 - 32768) * 512)) "$card" "$image"
echo 'DDS image: ESP, A/B roots, SD-only DTB, update payload and firstboot recovery passed'
