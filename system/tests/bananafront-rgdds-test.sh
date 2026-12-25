#!/bin/sh
# BananaFront as the RG DDS's image has it: bananafront/ with that board's patches, as buildroot/package/bananafront
# applies them, its tests and the handheld's sources built for this machine.   (needs what `make -C bananafront test` does)
set -eu
cd "$(dirname "$0")/../.."
T=$(mktemp -d "${TMPDIR:-/tmp}/bf-rgdds.XXXXXX")
trap 'rm -rf "$T"' EXIT
tar -C bananafront --exclude=./build -cf - . | tar -C "$T" -xf -
for p in buildroot/board/rgdds/patches/bananafront/*.patch; do
    echo "applying ${p##*/}"
    patch -d "$T" -F0 -p1 -E --no-backup-if-mismatch < "$p"
done
make -C "$T" test BANANA_RNDS_FONTS="$PWD/ui/assets/rnds/fonts" VERSION=rgdds-test
make -C "$T" device BOARD=ci A55_CFLAGS=-O2 A55_DRM_CFLAGS="$(pkg-config --cflags libdrm)" VERSION=rgdds-test
