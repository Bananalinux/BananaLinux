#!/bin/sh
# The RG DDS kernel's base source, proven: v7.4-rc3 plus linux-patches/0000-linux-7.4.y-ohc-66fca582.patch has to be
# the git tree of OpenHandheldCollective's commit 66fca582, which can't be downloaded any more.
#   sh tools/check-rgdds-kernel.sh <v7.4-rc3.tar.gz> [work dir]
# The tarball is the one the build downloads (dl/linux/v7.4-rc3.tar.gz). Needs git, patch and 2.5 GB in the work dir.
set -eu
TARBALL=${1:?usage: check-rgdds-kernel.sh <v7.4-rc3.tar.gz> [work dir]}
TOP=$(cd "$(dirname "$0")/.." && pwd)
PATCH=$TOP/buildroot/board/rgdds/linux-patches/0000-linux-7.4.y-ohc-66fca582.patch
WANT=18dbc32f675c3de01e9da0c7d40c3d34508af98d
W=$(mktemp -d "${2:-${TMPDIR:-/tmp}}/rgdds-kernel.XXXXXX")
trap 'rm -rf "$W"' EXIT
mkdir "$W/src"
tar -xzf "$TARBALL" -C "$W/src" --strip-components=1
patch -s -p1 -N --no-backup-if-mismatch -d "$W/src" < "$PATCH"
git init -q --bare "$W/git"
got=$(cd "$W/src" && export GIT_DIR="$W/git" GIT_WORK_TREE="$W/src" GIT_INDEX_FILE="$W/index" &&
    git -c core.autocrlf=false add -A -f . && git write-tree)
[ "$got" = "$WANT" ] || { echo "FAIL: the patched source is tree $got, not $WANT" >&2; exit 1; }
echo "ok: v7.4-rc3 plus the patch is tree $WANT (OpenHandheldCollective 66fca582)"
