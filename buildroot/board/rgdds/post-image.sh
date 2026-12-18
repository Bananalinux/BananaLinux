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
# OpenABL inflates gzip-compressed EFI kernels (CONFIG_EFI_STUB); the plain Image stays in images/ for debugging
gzip -9 -c -n Image > Image.gz
printf '1\n' > boot-confirm
VERSION=$(cat "$HERE/../../../VERSION")
sed "s/@VERSION@/$VERSION/g" "$HERE/loader.conf.in" > banana.conf
# keep the BLS entry's kernel and devicetree at the same paths the a/ slot uses for updates
sed -i -e 's|^linux      /Image.gz|linux      /a/Image.gz|' \
    -e 's|^devicetree /dtbs/qcom/sm7675-anbernic-rg-dds.dtb|devicetree /a/sm7675-anbernic-rg-dds.dtb|' banana.conf
rm -rf "$BUILD_DIR/genimage.tmp"
genimage --rootpath "$TARGET_DIR" --tmppath "$BUILD_DIR/genimage.tmp" --inputpath "$BINARIES_DIR" \
    --outputpath "$BINARIES_DIR" --config genimage.cfg
gzip -kf9 banana-$BOARD.img
echo "SD card image: $BINARIES_DIR/banana-$BOARD.img(.gz)"
