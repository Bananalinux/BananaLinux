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
