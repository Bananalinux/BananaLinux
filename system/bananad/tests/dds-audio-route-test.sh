#!/bin/sh
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/bin"
cat > "$tmp/bin/alsaucm" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$DDS_AUDIO_TEST_TMP/ucm.log"
MOCK
chmod +x "$tmp/bin/alsaucm"
${CC:-cc} -std=gnu11 -ffunction-sections -fdata-sections -Wno-unused-function \
    -Wl,--gc-sections "$here/dds-audio-route-test.c" -o "$tmp/dds-audio-route-test"
DDS_AUDIO_TEST_TMP="$tmp" PATH="$tmp/bin:$PATH" "$tmp/dds-audio-route-test"
[ "$(sed 's/.*_enadev //' "$tmp/ucm.log" | paste -sd ' ' -)" = "Speaker Headphones Speaker" ]

mkdir -p "$tmp/input"
${CC:-cc} -std=gnu11 -ffunction-sections -fdata-sections -Wno-unused-function \
    -Wl,--gc-sections "$here/dds-headphones-late-test.c" -o "$tmp/dds-headphones-late-test"
DDS_AUDIO_TEST_TMP="$tmp" PATH="$tmp/bin:$PATH" "$tmp/dds-headphones-late-test"

mkdir -p "$tmp/asound/card0"
printf 'AnbernicRGDDS\n' > "$tmp/asound/card0/id"
cat > "$tmp/bin/amixer" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$AMIXLOG"
case "$*" in
    *sget*HPHL*) printf '  Mono: 20 [100%%] [1.40dB] Playback [on]\n' ;;
    *sget*) printf '  Mono: Playback 300 [59%%] [-10.00dB]\n' ;;
esac
MOCK
chmod +x "$tmp/bin/amixer"
sed -e "s|/run/banana/mixer|$tmp/mixer|g" -e "s|/proc/asound|$tmp/asound|g" \
    "$here/../../rootfs/usr/libexec/banana/volume" > "$tmp/volume"
printf '0 Left PCM|Right PCM\n' > "$tmp/mixer"
AMIXLOG="$tmp/amix.log" PATH="$tmp/bin:$PATH" sh "$tmp/volume" set 40 >/dev/null
[ "$(grep -c 'sset Left PCM playback 40%' "$tmp/amix.log")" -eq 1 ]
[ "$(grep -c 'sset Right PCM playback 40%' "$tmp/amix.log")" -eq 1 ]
: > "$tmp/amix.log"
printf '0 HPHL|HPHR\n' > "$tmp/mixer"
[ "$(AMIXLOG="$tmp/amix.log" PATH="$tmp/bin:$PATH" sh "$tmp/volume" get)" = 100 ]
AMIXLOG="$tmp/amix.log" PATH="$tmp/bin:$PATH" sh "$tmp/volume" set 70 >/dev/null
[ "$(grep -c 'sset HPHL playback 70%' "$tmp/amix.log")" -eq 1 ]
[ "$(grep -c 'sset HPHR playback 70%' "$tmp/amix.log")" -eq 1 ]
echo "DDS volume helper route pairing: ok"
