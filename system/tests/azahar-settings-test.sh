#!/bin/sh
# run-azahar's 3DS settings: 3ds.conf and a game's own values, the driver, and what it leaves alone, on a made-up card.
#   sh system/tests/azahar-settings-test.sh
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
ini=$T/data/saves/azahar/config/azahar-emu/qt-config.ini
mkdir -p "$T/usr/bin" "$T/usr/libexec/banana" "$T/usr/lib/turnip-a22" "$T/data/banana" "$T/data/roms/3ds" "${ini%/*}"
: > "$T/usr/lib/turnip-a22/libvulkan_freedreno.so"
printf '#!/bin/sh\nenv > "%s/env"\n' "$T" > "$T/usr/bin/azahar"
printf '#!/bin/sh\necho "$1" >> "%s/perf"\n' "$T" > "$T/usr/libexec/banana/banana-perf"
chmod +x "$T/usr/bin/azahar" "$T/usr/libexec/banana/banana-perf"
game="$T/data/roms/3ds/Peel & Quest's (En,Fr) = 2.cci"
other="$T/data/roms/3ds/Other.cci"
: > "$game"; : > "$other"
start() {
    rm -f "$T/env" "$T/perf"
    env -u LD_LIBRARY_PATH -u QT_QPA_EGLFS_KMS_NO_EVENT_READER_THREAD BANANA_TEST_ROOT="$T" \
        sh buildroot/package/azahar-rf/run-azahar "$1" || echo "FAIL: run-azahar $1"
}
value() { awk -v k="$1" '$1 == k { v = $3 } END { print v }' "$T/run/banana/azahar.conf"; }
env_of() { sed -n "s/^$1=//p" "$T/env"; }
a22=$T/usr/lib/turnip-a22

start "$game"
check "$(cat "$T/run/banana/azahar.conf")" "driver = a22" "nothing set: Azahar's own configuration decides, on Turnip A22"
check "$(env_of LD_LIBRARY_PATH)" "$a22" "A22 is found first"
check "$(env_of QT_QPA_EGLFS_KMS_NO_EVENT_READER_THREAD)" 1 "Vulkan reads the page flips itself"
check "$(cat "$T/perf" 2>/dev/null)" "" "the profile stays the shelf's"

printf 'graphics_api\\default=false\ngraphics_api=@Variant(\\0\\0\\0\\x7f\\0\\0\\0\\x1)\n' > "$ini"
sum=$(cksum < "$ini")
start "$game"
check "$(env_of LD_LIBRARY_PATH)$(env_of QT_QPA_EGLFS_KMS_NO_EVENT_READER_THREAD)" "" "OpenGL from Azahar's own configuration: no Vulkan driver"

printf 'renderer = vulkan\nresolution = 2\nperformance = balanced' > "$T/data/banana/3ds.conf"
echo "3ds/${game##*/} = 4" > "$T/data/banana/3ds-per-game-resolution.conf"
printf '%s\n' "3ds/Other.cci = opengl" > "$T/data/banana/3ds-per-game-renderer.conf"
echo "3ds/${game##*/} = powersave" > "$T/data/banana/3ds-per-game-performance.conf"
echo "3ds/${game##*/} = system" > "$T/data/banana/3ds-per-game-driver.conf"
start "$game"
check "$(value renderer) $(value resolution) $(value driver)" "vulkan 4 system" "a game's own values win"
check "$(env_of LD_LIBRARY_PATH)" "" "the system driver without A22's path"
check "$(cat "$T/perf")" powersave "its own profile"
check "$(env_of BANANA_3DS_GAME)" "3ds/${game##*/}" "the in-game menu's key is the menu's"
start "$other"
check "$(value renderer) $(value resolution)" "opengl 2" "another game keeps to 3ds.conf and its own"
check "$(env_of QT_QPA_EGLFS_KMS_NO_EVENT_READER_THREAD)" "" "OpenGL leaves the page flips to Qt"
check "$(cat "$T/perf")" balanced "with 3ds.conf's profile"
rm -r "$a22" "$T/data/banana/3ds-per-game-driver.conf"
start "$game"
check "$(value driver)$(env_of LD_LIBRARY_PATH)" system "no A22 on the image: the system's driver"
check "$(cksum < "$ini")" "$sum" "Azahar's own configuration isn't touched"

for set in "off:" "50:50" "junk:"; do
    printf '# ghosting: off, or 10 to 120\nghosting = %s\n' "${set%%:*}" > "$T/data/banana/settings.conf"
    start "$game"
    check "$(value ghosting)" "${set#*:}" "Less ghosting ${set%%:*}"
done
check "$(env_of BANANA_SETTINGS_CONF)" "$T/data/banana/settings.conf" "the in-game menu keeps it in settings.conf"

save=$T/data/saves/azahar/data/azahar-emu/sdmc/save
mkdir -p "${save%/*}" "$T/data/saves/azahar/data/azahar-emu/shaders/vulkan"
: > "$save"; : > "$T/data/saves/azahar/cache/mesa/x"
BANANA_TEST_ROOT="$T" sh buildroot/package/azahar-rf/run-azahar --clear-shaders
check "$(find "$T/data/saves/azahar" -name shaders -o -name mesa)" "" "--clear-shaders empties both caches"
check "$([ -f "$save" ] && [ -f "$ini" ] && echo kept)" kept "and keeps saves and configuration"

echo "azahar-settings-test: $passed passed, $failed failed"
[ $failed = 0 ]
