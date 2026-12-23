#!/bin/sh
# Buildroot post-image for the RG DDS (SM7675): a microSD card whose FAT partition holds an OpenABL Boot Loader
# Specification entry (no U-Boot, no extlinux.conf), the gzip-compressed EFI-stub kernel and its device tree, plus
# the two squashfs root slots. OpenABL is already in the handheld's abl_a; nothing here writes or touches it.
#   post-image.sh <images dir> <board: rgdds>
set -e
BOARD=${2:-rgdds}
[ "$BOARD" = rgdds ] || { echo "unknown board $BOARD"; exit 1; }
HERE=$(dirname "$0")
cd "$BINARIES_DIR"
# Fail closed on the actual SD tree, not just the presence of a source patch.
dtb=sm7675-anbernic-rg-dds.dtb
for node in ufshc@1d84000 phy@1d80000 crypto@1d88000; do
    [ "$(fdtget "$dtb" "/soc@0/$node" status)" = disabled ] || {
        echo "Refusing SD image: $node is missing or not disabled" >&2
        exit 1
    }
done
# OpenABL inflates gzip-compressed EFI kernels (CONFIG_EFI_STUB); the plain Image stays in images/ for debugging
gzip -9 -c -n Image > Image.gz
printf '1\n' > boot-confirm
VERSION=$(cat "$HERE/../../../VERSION")
sed "s/@VERSION@/$VERSION/g" "$HERE/loader.conf.in" > banana-a.conf
# the menu's default: entry banana-a.conf (OpenABL matches the whole file name), and no menu delay (timeout 0). An
# update rewrites this line; a trial boot names banana-b.conf and boot-guard goes back to a if the menu doesn't come up
printf 'default banana-a.conf\ntimeout 0\n' > loader.conf
# the partition layout, from the board's template (no placeholders today, but keep one source of truth)
sed "s/@VERSION@/$VERSION/g" "$HERE/genimage.cfg.in" > genimage.cfg
rm -rf "$BUILD_DIR/genimage.tmp"
genimage --rootpath "$TARGET_DIR" --tmppath "$BUILD_DIR/genimage.tmp" --inputpath "$BINARIES_DIR" \
    --outputpath "$BINARIES_DIR" --config genimage.cfg
gzip -kf9 banana-$BOARD.img
# Updates carry the boot-ready kernel under the common archive name Image.
U=banana-$BOARD-$VERSION.update
rm -rf "$U"; mkdir "$U"
cp Image.gz "$U/Image"
cp "$dtb" rootfs.squashfs boot-confirm "$U/"
echo "$VERSION" > "$U/VERSION"; echo "$BOARD" > "$U/board"
(cd "$U" && sha256sum Image *.dtb rootfs.squashfs boot-confirm > sha256sums)
tar -cf "$U.tar" "$U"
rm -rf "$U"
echo "SD card image: $BINARIES_DIR/banana-$BOARD.img(.gz); update package: $BINARIES_DIR/$U.tar"
