#!/bin/sh
# The RG DDS image's shelf and theme: board/rgdds/post-build.sh rewrites the shared systems.conf for what this image
# carries, and names the home menu in settings.conf.
#   sh system/tests/rgdds-shelf-test.sh
cd "$(dirname "$0")/../.." || exit 1
T=$(mktemp -d) || exit 1
trap 'rm -rf "$T"' EXIT
passed=0 failed=0
check() {
    if [ "$1" = "$2" ]; then
        passed=$((passed + 1)); echo "ok: $3"
    else
        failed=$((failed + 1)); echo "FAIL: $3: got '$1', want '$2'"
    fi
}
# value <section> <key>
value() {
    awk -v s="[$1]" -v k="$2" '
        /^\[/ { on = ($0 == s) }
        on && $1 == k && $2 == "=" { sub(/^[^=]*= */, ""); print }
    ' "$T/etc/banana/systems.conf"
}
mkdir -p "$T/etc/banana" "$T/usr/libexec/banana" "$T/usr/bin"
for f in usr/libexec/banana/run-ps1-swan usr/libexec/banana/run-azahar usr/libexec/banana/run-bananads usr/bin/bananads; do
    : > "$T/$f"; chmod +x "$T/$f"
done
mkdir -p "$T/usr/lib/libretro"
for c in mupen64plus_next dosbox_pure ppsspp flycast scummvm; do : > "$T/usr/lib/libretro/${c}_libretro.so"; done
mkdir -p "$T/usr/lib/superdrastic/shaders"
for s in zfast-lcd zfast-crt sharp-bilinear; do echo x > "$T/usr/lib/superdrastic/shaders/$s.frag"; done
cp system/rootfs/etc/banana/systems.conf system/rootfs/etc/banana/settings.conf "$T/etc/banana/"

sh buildroot/board/rgdds/post-build.sh "$T" rgdds
check $? 0 "post-build.sh takes the shared systems.conf"
check "$(value 3ds run)" "/usr/libexec/banana/run-azahar %ROM%" "3DS games start Azahar RF"
check "$(value 3ds pick)" "" "the shared Peel 3DS picker cannot override Azahar"
check "$(value 3ds perf)" superdrastic "with the profile that holds full speed"
check "$(value nds perf)" steady "DS games keep theirs"
check "$(value dreamcast run)" "/usr/libexec/banana/run-retroarch flycast %ROM%" "Dreamcast games start in RetroArch"
check "$(value psp run)" "/usr/libexec/banana/run-retroarch ppsspp %ROM%" "and PSP games"
for s in n64 psp dreamcast dos; do check "$(value $s perf)" superdrastic "$s doesn't hold the GPU at its highest"; done
check "$(sed -n 's/^theme = //p' "$T/etc/banana/settings.conf")" grid "a new card starts in the home menu"
check "$(diff system/rootfs/etc/banana/settings.conf "$T/etc/banana/settings.conf" | grep -c '^>')" 2 "and only the theme and its comment change"
check "$(sed -n 's/^theme = //p' system/rootfs/etc/banana/settings.conf)" dark "the other boards' theme stays"
# Buildroot runs the script again on a target it has already changed
sh buildroot/board/rgdds/post-build.sh "$T" rgdds
check $? 0 "post-build.sh runs again on its own result"
check "$(value 3ds pick)" "" "the Peel picker stays absent after another build"

# an image without one of BananaFront's shaders isn't built (0.7.0 and 0.8.0's had none, and nothing said so)
for s in zfast-lcd zfast-crt sharp-bilinear; do
    mv "$T/usr/lib/superdrastic/shaders/$s.frag" "$T/kept"
    sh buildroot/board/rgdds/post-build.sh "$T" rgdds 2>/dev/null
    check $? 1 "no image without $s"
    mv "$T/kept" "$T/usr/lib/superdrastic/shaders/$s.frag"
done

echo "rgdds-shelf-test: $passed passed, $failed failed"
[ $failed = 0 ]
