#!/bin/sh
# Boot policy against a made-up proc and sys tree; never call the host's swap tools.
cd "$(dirname "$0")/../.." || exit 1
ZRAM=$PWD/system/rootfs/usr/libexec/banana/zram
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
export BANANA_ZRAM_PROC=$T/proc BANANA_ZRAM_SYS=$T/sys BANANA_ZRAM_DEV=/dev/zram0
export LOG=$T/calls PATH=$T/bin:$PATH
mkdir -p "$T/bin" "$T/proc/sys/vm" "$T/sys"
for tool in mkswap swapon; do
    cat > "$T/bin/$tool" <<'MOCK'
#!/bin/sh
printf '%s %s\n' "${0##*/}" "$*" >> "$LOG"
[ "${FAIL_TOOL:-}" != "${0##*/}" ]
MOCK
    chmod +x "$T/bin/$tool"
done
fixture() {
    : > "$LOG"; : > "$T/proc/cmdline"; : > "$T/sys/reset"
    printf 'Filename Type Size Used Priority\n' > "$T/proc/swaps"
    echo "MemTotal: $1 kB" > "$T/proc/meminfo"
    echo 0 > "$T/sys/disksize"; echo 0 > "$T/proc/sys/vm/swappiness"
    echo 3 > "$T/proc/sys/vm/page-cluster"
}
check() { [ "$1" = "$2" ] || { echo "FAIL: $3 ($1 != $2)"; exit 1; }; echo "ok: $3"; }
for kb in 786432 1048576; do
    fixture "$kb"
    sh "$ZRAM" || exit 1
    check "$(cat "$T/sys/disksize")" "$((kb * 512))" "half of $kb KiB"
    check "$(cat "$T/sys/comp_algorithm")" lz4 "LZ4 selected"
    check "$(cat "$LOG")" "$(printf 'mkswap /dev/zram0\nswapon -p 100 /dev/zram0')" "only ZRAM activated"
    check "$(cat "$T/proc/sys/vm/swappiness") $(cat "$T/proc/sys/vm/page-cluster")" '100 0' "VM policy"
done
fixture 1048576
echo 'quiet banana.zram=0 root=foo' > "$T/proc/cmdline"
sh "$ZRAM" || exit 1
check "$(cat "$LOG") $(cat "$T/sys/disksize")" ' 0' "opt-out does no swap setup"
fixture 1048576
printf '/dev/zram0 partition 512000 16 100\n' >> "$T/proc/swaps"
sh "$ZRAM" || exit 1
check "$(cat "$LOG")" '' "already active ZRAM is not reset"
fixture 1048576
printf '/dev/mmcblk0p5 partition 512000 0 10\n' >> "$T/proc/swaps"
if sh "$ZRAM" 2>/dev/null; then exit 1; fi
check "$(cat "$LOG")" '' "does not add swap to an existing disk-swap setup"
fixture 1048576
for tool in mkswap swapon; do
    fixture 1048576
    if FAIL_TOOL=$tool sh "$ZRAM" 2>/dev/null; then exit 1; fi
    check "$(cat "$T/sys/reset") $(cat "$T/proc/sys/vm/swappiness")" '1 0' "$tool failure resets device and leaves swappiness alone"
done
fixture 1048576
rm "$T/proc/swaps"
if sh "$ZRAM" 2>/dev/null; then exit 1; fi
check "$(cat "$LOG")" '' "no swap support fails without activation"
