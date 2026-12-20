#!/bin/sh
# Exercise controller module selection without touching host system paths or requiring Bluetooth hardware.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
BT=${BT:-"$HERE/../rootfs/usr/libexec/banana/bluetooth"}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/bin" "$T/run/banana" "$T/data/banana" "$T/run/dbus" "$T/tmp/dbus" "$T/sys/bluetooth/hci0"
cat > "$T/bin/modprobe" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$BT_MODULES"
case "$*" in *hci_uart*) mkdir -p "$BT_HCI";; esac
EOF
for command in bluetoothctl bluealsa bluealsa-cli dbus-uuidgen dbus-daemon killall pidof; do
    printf '#!/bin/sh\nexit 0\n' > "$T/bin/$command"
done
cat > "$T/bin/bluetoothd" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod +x "$T/bin/"*
export PATH="$T/bin:$PATH" BT_MODULES="$T/modules" BT_HCI="$T/sys/bluetooth/hci0"
# Redirect every absolute filesystem/executable path used by this helper into the fixture.
sed -e "s|/run/banana|$T/run/banana|g" \
    -e "s|/data/banana|$T/data/banana|g" \
    -e "s|/run/dbus-daemon.pid|$T/run/dbus-daemon.pid|g" \
    -e "s|/run/dbus|$T/run/dbus|g" \
    -e "s|/tmp/dbus|$T/tmp/dbus|g" \
    -e "s|/sys/class/bluetooth/hci0|$T/sys/bluetooth/hci0|g" \
    -e "s|/usr/libexec/bluetooth/bluetoothd|$T/bin/bluetoothd|g" \
    -e "s|/usr/libexec/banana/board|$T/bin/board|g" \
    -e "s|/usr/libexec/banana/bluetooth|$T/bluetooth|g" \
    -e "s|/usr/libexec/banana/bt-pair-bredr|$T/bin/bt-pair-bredr|g" -e 's|^BOARD=.*|BOARD=rgdds|' "$BT" > "$T/bluetooth"
chmod +x "$T/bluetooth"
for board in rgdds rgds; do
    sed "s|^BOARD=.*|BOARD=$board|" "$T/bluetooth" > "$T/bluetooth.new"
    mv "$T/bluetooth.new" "$T/bluetooth"
    : > "$T/modules"
    sh "$T/bluetooth" up
    case $board in
        rgdds) grep -qx -- '-a hci_uart btqca hidp' "$T/modules" || { cat "$T/modules" >&2; exit 1; }; ! grep -q btrtl "$T/modules" ;;
        rgds) grep -qx -- '-a hci_uart btrtl hidp' "$T/modules"; ! grep -q btqca "$T/modules" ;;
    esac
    sh "$T/bluetooth" down
    grep -qx -- '-r hci_uart' "$T/modules"
    case $board in
        rgdds) grep -qx -- '-r btqca' "$T/modules" ;;
        rgds) grep -qx -- '-r btrtl' "$T/modules" ;;
    esac
done
echo 'bluetooth-board: RG DDS and RG DS module selection passed'
