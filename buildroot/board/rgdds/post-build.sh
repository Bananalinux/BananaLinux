#!/bin/sh
# Buildroot post-build for the RG DDS image: what this image's shelf needs and a package cannot do.
#   post-build.sh <target dir> <board: rgdds>
# Buildroot runs this after the root filesystem overlay. The overlay copies the shared etc/banana/systems.conf
# over the target, so a package's post-install hook (which runs earlier) cannot change it: its edit is lost again.
set -e
T=$1
[ "${2:-}" = rgdds ] || { echo "board/rgdds/post-build.sh is for the rgdds board, not '${2:-}'" >&2; exit 1; }

# PlayStation: this image has RetroArch and the SwanStation core, and no PCSX-ReArmed, which the shared run-ps1
# needs before it starts. The launcher comes from the rgdds-ps1-swanstation package; the shelf entry is pointed at
# it here, in this image only (the shared systems.conf and run-ps1 stay as the RG DS and RG DS Plus images have them).
LAUNCHER=$T/usr/libexec/banana/run-ps1-swan
[ -x "$LAUNCHER" ] || { echo "Missing the PlayStation launcher: $LAUNCHER (is BR2_PACKAGE_RGDDS_PS1_SWANSTATION set?)" >&2; exit 1; }
CONF=$T/etc/banana/systems.conf
[ -f "$CONF" ] || { echo "Missing $CONF" >&2; exit 1; }
sed -i 's|^run = /usr/libexec/banana/run-ps1 %ROM%$|run = /usr/libexec/banana/run-ps1-swan %ROM%|' "$CONF"
grep -q '^run = /usr/libexec/banana/run-ps1-swan %ROM%$' "$CONF" || {
    echo "The PlayStation entry was not rewritten in $CONF (did the shared systems.conf change its run line?)" >&2
    exit 1
}

# Nintendo 3DS: this image carries Azahar RF and no Pocket Native program, which the shared run-3ds needs; its shelf
# entry lists the kit's .sh launchers. Here the entry takes Azahar's own launcher and the game's own extensions, and
# only inside the [3ds] section (other systems have an "ext = sh" of their own). Clocks: the processor at its highest
# and the GPU on demand. steady and balanced left a third of the frames over 16.7 ms in Super Mario 3D Land, and
# performance held the GPU at 950 MHz for nothing.
AZ=$T/usr/libexec/banana/run-azahar
[ -x "$AZ" ] || { echo "Missing the 3DS launcher: $AZ (is BR2_PACKAGE_AZAHAR_RF set?)" >&2; exit 1; }
awk '
    /^[[:space:]]*\[/ { in3ds = ($0 ~ /^[[:space:]]*\[3ds\][[:space:]]*$/) }
    in3ds && /^[[:space:]]*ext[[:space:]]*=/ { print "ext = cci 3ds 3dsx cia"; next }
    in3ds && /^[[:space:]]*run[[:space:]]*=/ { print "run = /usr/libexec/banana/run-azahar %ROM%"; next }
    in3ds && /^[[:space:]]*perf[[:space:]]*=/ { print "perf = superdrastic"; next }
    { print }
' "$CONF" > "$CONF.new" && mv -f "$CONF.new" "$CONF"
awk '/^[[:space:]]*\[3ds\][[:space:]]*$/,0' "$CONF" | grep -q '^run = /usr/libexec/banana/run-azahar %ROM%$' || {
    echo "The Nintendo 3DS entry was not rewritten in $CONF (did the shared systems.conf change its run line?)" >&2
    exit 1
}

# The home menu is the RG DDS's own theme. A new card copies this file on its first boot, and Settings' reset goes back
# to it; a card that has a settings.conf keeps the theme it names.
SET=$T/etc/banana/settings.conf
[ -f "$SET" ] || { echo "Missing $SET" >&2; exit 1; }
sed -i -e 's/^theme = dark$/theme = grid/' \
    -e "s/^# theme: dark or light.*/# theme: grid (the home menu), dark or light (ROCKNIXDS Pixel's two palettes)/" "$SET"
grep -q '^theme = grid$' "$SET" || {
    echo "The theme was not set in $SET (did the shared settings.conf change its theme line?)" >&2
    exit 1
}

# Nintendo DS: this image has BananaDS only; the shared run-nds starts SuperDrastic unless the settings name another.
# Its own clock governor drives one CPU cluster, and the superdrastic profile would leave the SM7675's three at their
# highest clocks for the whole game: steady showed the same 60 frames/s with none dropped, for 5-8 % less current.
[ -x "$T/usr/bin/bananads" ] || { echo "Missing the DS emulator: $T/usr/bin/bananads (is BR2_PACKAGE_BANANADS set?)" >&2; exit 1; }
[ -x "$T/usr/libexec/banana/run-bananads" ] || { echo "Missing the DS launcher: $T/usr/libexec/banana/run-bananads" >&2; exit 1; }
awk '
    /^[[:space:]]*\[/ { innds = ($0 ~ /^[[:space:]]*\[nds\][[:space:]]*$/) }
    innds && /^[[:space:]]*run[[:space:]]*=/ { print "run = /usr/libexec/banana/run-bananads %ROM%"; next }
    innds && /^[[:space:]]*perf[[:space:]]*=/ { print "perf = steady"; next }
    { print }
' "$CONF" > "$CONF.new" && mv -f "$CONF.new" "$CONF"
grep -q '^run = /usr/libexec/banana/run-bananads %ROM%$' "$CONF" || {
    echo "The Nintendo DS entry was not rewritten in $CONF (did the shared systems.conf change its run line?)" >&2
    exit 1
}
