#!/bin/sh
# The level card's reader and shared rendering, from the patch shipped with Azahar.
set -eu
HERE=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH='' cd -- "$HERE/../.." && pwd)
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
awk '
    $0 == "+++ b/src/citra_qt/dds_osd.h" { copy = 1; next }
    copy && /^diff --git / { exit }
    copy && /^\+/ { print substr($0, 2) }
' "$ROOT/buildroot/package/azahar-rf/0014-DDS-volume-and-brightness-overlay.patch" > "$T/dds_osd.h"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 -I"$T" \
    "$HERE/azahar-osd-test.cpp" -o "$T/osd-test"
"$T/osd-test" "$T"
make -s -C "$ROOT/bananafront" OUT="$T/build" "$T/build/libbanana-level.so"
"${CC:-cc}" -std=gnu11 -O2 -Wno-format-truncation -ffunction-sections -fdata-sections -I"$ROOT/bananafront/src" \
    "$HERE/azahar-level-test.c" "$ROOT/bananafront/src/lang.c" \
    -L"$T/build" -Wl,-rpath,"$T/build" -Wl,--gc-sections -lbanana-level -lm -lpthread -o "$T/level-test"
export BANANAFRONT_MENU_FONT="$ROOT/ui/assets/rnds/fonts/PixelifySans-Medium.ttf"
export BANANAFRONT_MENU_FONT_REG="$ROOT/ui/assets/rnds/fonts/PixelifySans-Regular.ttf"
export BANANA_SETTINGS="$T/settings.conf"
printf 'accent = blue\n' > "$BANANA_SETTINGS"
"$T/level-test" b7e1ff
printf '{"accents":{"blue":"#0a84ff"}}\n' > "$T/ocean.json"
printf 'theme = file:%s/ocean.json\naccent = blue\n' "$T" > "$BANANA_SETTINGS"
"$T/level-test" 9dceff
