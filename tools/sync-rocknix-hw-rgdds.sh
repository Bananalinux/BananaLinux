#!/bin/sh
# Copies the RG DDS (SM7675, palawan/lamma) hardware support from ROCKNIX into Banana's Buildroot tree, at a pinned
# commit: the SM7675 kernel patch series, the board device tree and the ROCKNIX kernel config (the base Banana trims
# with a fragment). The parser/displays/joypad/firmware drivers are in the patch series; the toolchain, rootfs and
# image layout stay Banana's.
#
#   tools/sync-rocknix-hw-rgdds.sh [ROCKNIX commit]        (default: the one in buildroot/board/rgdds/ROCKNIX)
#
# Needs git and network access to github.com. The upstream backports (linux-patches/9001-*.patch .. 9007-*) are not
# from ROCKNIX and are left untouched.
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
B=$HERE/buildroot/board/rgdds
PIN=$B/ROCKNIX
COMMIT=${1:-$(sed -n 's/^commit=//p' "$PIN" 2>/dev/null)}
LINUX_COMMIT=$(sed -n 's/^linux=//p' "$PIN" 2>/dev/null)
REPO=$(sed -n 's/^repo=//p' "$PIN" 2>/dev/null)
[ -n "$COMMIT" ] && [ -n "$REPO" ] && [ -n "$LINUX_COMMIT" ] ||
    { echo "usage: sync-rocknix-hw-rgdds.sh <ROCKNIX commit>" >&2; exit 1; }
D=projects/ROCKNIX/devices/SM7675

W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
git -C "$W" init -q r
git -C "$W/r" remote add origin "$REPO"
git -C "$W/r" fetch -q --depth 1 --filter=blob:none origin "$COMMIT"
git -C "$W/r" sparse-checkout set --no-cone "/$D/"
git -C "$W/r" checkout -q FETCH_HEAD
R=$W/r

mkdir -p "$B/linux-patches" "$B/dts/qcom"
# remove only the numbered ROCKNIX patches (not Banana's 9xxx backports)
rm -f "$B"/linux-patches/[0-9][0-9][0-9][0-9]-*.patch
cp "$R/$D/patches/linux/"*.patch "$B/linux-patches/"
cp "$R/$D/linux/dts/qcom/sm7675-anbernic-rg-dds.dts" "$B/dts/qcom/"
cp "$R/$D/linux/linux.aarch64.conf" "$B/linux-rocknix.config"

cat > "$PIN" <<EOF
# The ROCKNIX source of Banana's RG DDS hardware support (tools/sync-rocknix-hw-rgdds.sh)
# The fork's sm7675-rg-dds branch carries ROCKNIX's SM7675 support before it is merged.
repo=$REPO
branch=$(sed -n 's/^branch=//p' "$PIN" 2>/dev/null)
commit=$COMMIT
linux=$LINUX_COMMIT
firmware=$(sed -n 's/^firmware=//p' "$PIN" 2>/dev/null)
EOF

echo "synced ROCKNIX $COMMIT: $(ls "$B/linux-patches" | wc -l) patches, Linux $LINUX_COMMIT"
