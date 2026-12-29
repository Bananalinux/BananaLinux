#!/bin/sh
# Run ON THE HANDHELD over SSH while playing a repeatable workload. Only reads kernel counters.
# Usage: sh zram-benchmark.sh LABEL [SECONDS] > LABEL.txt
label=${1:-}
duration=${2:-180}
case "$label" in '') echo 'usage: zram-benchmark.sh LABEL [SECONDS]' >&2; exit 2 ;; esac
case "$duration" in ''|*[!0-9]*) exit 2 ;; esac
[ "$duration" -ge 5 ] && [ "$duration" -le 3600 ] && [ $((duration % 5)) -eq 0 ] || exit 2
printf 'label=%s\n' "$label"
uname -a
if [ -r /proc/device-tree/model ]; then tr '\000' '\n' < /proc/device-tree/model; fi
cat /proc/cmdline
printf 'swappiness='; cat /proc/sys/vm/swappiness
printf 'page-cluster='; cat /proc/sys/vm/page-cluster
cat /proc/swaps
for f in disksize comp_algorithm; do
    if [ -r /sys/block/zram0/$f ]; then printf '%s=' "$f"; cat "/sys/block/zram0/$f"; fi
done
# Keep raw cumulative counters so CPU, stall, SD I/O and compression ratios can be computed from deltas.
i=0
while [ "$i" -le "$duration" ]; do
    printf '\n--- sample %s ---\n' "$i"
    cat /proc/uptime
    grep '^cpu ' /proc/stat
    grep -E '^(MemTotal|MemAvailable|SwapTotal|SwapFree|AnonPages|Cached):' /proc/meminfo
    grep -E '^(pswpin|pswpout|pgmajfault|pgscan_direct|pgsteal_direct|oom_kill) ' /proc/vmstat
    for f in /proc/pressure/memory /proc/pressure/cpu /proc/pressure/io /sys/block/zram0/mm_stat /sys/block/zram0/io_stat; do
        if [ -r "$f" ]; then printf '%s: ' "$f"; cat "$f"; fi
    done
    awk '$3 ~ /^mmcblk[0-9]+$/ { print "sd:", $0 }' /proc/diskstats
    for f in /sys/class/thermal/thermal_zone*/temp /sys/devices/system/cpu/cpufreq/policy*/scaling_cur_freq; do
        if [ -r "$f" ]; then printf '%s=' "$f"; cat "$f"; fi
    done
    [ "$i" -lt "$duration" ] || break
    sleep 5
    i=$((i + 5))
done
printf '\n--- final swaps ---\n'; cat /proc/swaps
printf '\n--- kernel memory warnings ---\n'
dmesg | grep -Ei 'out of memory|oom-kill|zram|swap.*error' || :
