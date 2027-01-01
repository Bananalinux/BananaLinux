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
old=$T/data/saves/azahar
data=$old/data/azahar-emu
ini=$T/data/azahar/config/qt-config.ini
mkdir -p "$T/usr/bin" "$T/usr/libexec/banana" "$T/usr/lib/turnip-a22" "$T/data/banana" "$T/data/roms/3ds" \
    "$old/config/azahar-emu" "$data/sdmc" "$data/states" "$data/nand" "$data/sysdata" "$data/shaders" \
    "$data/log" "$data/cheats" "$old/log" "$old/cache/mesa" "$old/cache/azahar-emu" "$old/config/other" \
    "$T/data/saves/3ds"
printf 'original config\n' > "$old/config/azahar-emu/qt-config.ini"
for f in "$data/sdmc/save" "$data/states/state" "$data/nand/system-save" "$data/sysdata/boot9.bin" \
    "$data/shaders/shader" "$data/log/azahar_log.txt" "$data/cheats/.hidden" "$old/log/azahar.log" \
    "$old/cache/mesa/shader" "$old/cache/azahar-emu/cached" "$old/config/other/setting"; do
    printf 'old data\n' > "$f"
done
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
check "$(cat "$ini")" "original config" "Azahar's configuration moves"
for path in azahar/sdmc/save states/3ds/state azahar/nand/system-save azahar/sysdata/boot9.bin \
    azahar/cache/shaders/shader azahar/cache/mesa/shader azahar/cache/xdg/cached \
    banana/logs/azahar/azahar_log.txt azahar/cheats/.hidden azahar/legacy-xdg/config/other/setting; do
    check "$(cat "$T/data/$path" 2>/dev/null)" "old data" "$path moves intact"
done
check "$([ ! -e "$old/log/azahar.log" ] && [ -f "$T/data/banana/logs/azahar/azahar.log" ] && echo moved)" moved \
    "launcher log moves and the new session writes there"
check "$(env_of BANANA_AZAHAR_DATA)" "$T/data" "Azahar receives the card's data root"
check "$(env_of XDG_DATA_HOME)" "$T/data/azahar" "other XDG data stays under Azahar"
check "$(env_of MESA_SHADER_CACHE_DIR)" "$T/data/azahar/cache/mesa" "Mesa uses the new cache"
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

save=$T/data/azahar/sdmc/save
mkdir -p "$data/shaders/vulkan" "$old/cache/mesa" "$T/data/azahar/cache/shaders/vulkan"
: > "$old/cache/mesa/x"; : > "$T/data/azahar/cache/mesa/x"
BANANA_TEST_ROOT="$T" sh buildroot/package/azahar-rf/run-azahar --clear-shaders
check "$([ ! -e "$data/shaders" ] && [ ! -e "$old/cache/mesa" ] && [ ! -e "$T/data/azahar/cache/shaders" ] &&
    [ ! -e "$T/data/azahar/cache/mesa" ] && echo cleared)" cleared "--clear-shaders empties old and new caches"
check "$([ -f "$save" ] && [ -f "$ini" ] && echo kept)" kept "and keeps saves and configuration"

mkdir -p "$data/sdmc"
printf 'old save\n' > "$data/sdmc/save"
rm -f "$T/env"
if BANANA_TEST_ROOT="$T" sh buildroot/package/azahar-rf/run-azahar "$game" 2>"$T/conflict"; then
    result=started
else
    result=stopped
fi
check "$result" stopped "a conflicting destination stops the launch"
check "$(cat "$data/sdmc/save"):$(cat "$save")" "old save:old data" "both versions of the save are kept"
check "$([ ! -e "$T/env" ] && grep -q 'already exists' "$T/conflict" && echo reported)" reported \
    "the emulator is not started and the conflict is reported"
rm -f "$save"
start "$game"
check "$(cat "$save")" "old save" "migration resumes after the conflict is resolved"

if python3 system/tests/azahar-paths-test.py; then
    passed=$((passed + 1))
else
    failed=$((failed + 1)); echo "FAIL: Azahar save-state paths"
fi

echo "azahar-settings-test: $passed passed, $failed failed"
[ $failed = 0 ]
