# Sourced by launchers-test.sh after the BananaBrowser no-swap fixtures.
# Uses that test's check, NS, UD, SA, NSB, and L variables.
printf 'Filename\tType\tSize\tUsed\tPriority\n' > "$NS/swaps"
for mode in empty zram; do
    [ "$mode" = empty ] || printf '/dev/zram0 partition 512000 0 100\n' >> "$NS/swaps"
    printf 'stale' > "$UD/.banana_swapfile"
    BANANA_SYS_MODULE="$SA/mod" BANANA_DATA="$NS/data" BANANA_PROC_SWAPS="$NS/swaps" BANANA_NOSWAP_BIN="$NSB" \
        sh "$L/run-store-app" "$NS/app/BananaBrowser.sh" >/dev/null 2>&1
    check "$?:$([ -e "$UD/.banana_swapfile" ] && echo present || echo gone)" "0:gone" "$mode: guard still blocks SD writes"
done
# A regression must not invoke real host swap tools, especially swapoff -a.
mkdir -p "$NS/withswap" "$NS/mock-swap"
for tool in mkswap swapon swapoff; do
    printf '#!/bin/sh\nprintf "%%s\\n" "$0" >> "%s"\nexit 0\n' "$NS/swap-calls" > "$NS/mock-swap/$tool"
    chmod +x "$NS/mock-swap/$tool"
done
: > "$NS/swap-calls"
cat > "$NS/withswap/BananaBrowser.sh" << EOF
#!/bin/sh
mkswap "$UD/.banana_swapfile" && exit 22
swapon "$UD/.banana_swapfile" && exit 20
swapoff -a && exit 21
exit 0
EOF
PATH="$NS/mock-swap:$PATH" BANANA_SYS_MODULE="$SA/mod" BANANA_DATA="$NS/data" BANANA_PROC_SWAPS="$NS/swaps" BANANA_NOSWAP_BIN="$NSB" \
    sh "$L/run-store-app" "$NS/withswap/BananaBrowser.sh" >/dev/null 2>&1
check "$?:$(cat "$NS/swap-calls")" "0:" "ZRAM: BananaBrowser cannot call mkswap, swapon or swapoff"
printf 'active' > "$UD/.banana_swapfile"
printf '%s file 512000 0 10\n' "/other/path/.banana_swapfile" >> "$NS/swaps"
BANANA_SYS_MODULE="$SA/mod" BANANA_DATA="$NS/data" BANANA_PROC_SWAPS="$NS/swaps" BANANA_NOSWAP_BIN="$NSB" \
    sh "$L/run-store-app" "$NS/noop/BananaBrowser.sh" >/dev/null 2>&1
check "$(cat "$UD/.banana_swapfile")" "active" "active SD swapfile is not deleted"
rm -f "$UD/.banana_swapfile"
