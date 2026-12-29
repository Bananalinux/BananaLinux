# RAM-only swap: RG DS and RG DS Plus

Banana starts a single `/dev/zram0` at boot. Its logical size is half of kernel-visible `MemTotal`, rounded down to
MiB, and LZ4 is the compressor. It allocates compressed storage as pages arrive, not its whole logical size at boot.
ZSWAP and ZRAM writeback are off; no swap partition or swapfile is created. Swappiness is 100 and page-cluster is 0
only after ZRAM is activated. Before activation swappiness stays at 0. If setup fails, boot continues.

BananaBrowser's PATH guard applies even when `/proc/swaps` exists. It blocks the known `.banana_swapfile` allocation
commands and the app's swap-management commands. This is a compatibility safeguard, not a sandbox for root programs:
absolute command paths, direct system calls and other privileged apps can bypass it. Stale regular files are removed
only in the expected userdata directory, without following symlinked parents or deleting a registered swapfile.

## Comparing the two handhelds

Use the same build for both A/B modes; the original no-swap kernel is a useful third baseline to measure the cost of
compiling swap support in. Build the universal image (`make universal`) or the matching device image (`make rgds`,
`make rgds-plus`). Use spare cards, not the only copy of saves. Verify the final kernel configuration has SWAP, ZRAM,
ZSMALLOC and LZ4 built in and no ZSWAP or ZRAM_WRITEBACK. Verify mkswap, swapon and swapoff are on the image.

- A: append `banana.zram=0` to the boot entry's kernel command line (the APPEND line in extlinux.conf). On a test card,
  back up the boot configuration and edit the entry for the slot actually booting. Reboot. `/proc/swaps` should have
  only a header and `vm.swappiness` should be 0.
- B: remove that argument and reboot the same image. `/proc/swaps` should list only `/dev/zram0`; `cat
  /sys/block/zram0/comp_algorithm` should show `[lz4]` and `cat /sys/block/zram0/disksize` the expected size.
- Do not use `swapoff` on a loaded system to switch modes; it can exhaust RAM as swapped pages are read back.

For each device and mode, run each workload three times, starting after a reboot with comparable battery charge,
ambient temperature, governor/profile, ROM, save state, SD card, brightness and Wi-Fi configuration. Alternate A/B
order. Use the same workloads on both devices where supported. Keep emulator settings fixed within each device.

Copy `tools/zram-benchmark.sh` to `/data/zram-benchmark.sh`, or run it via SSH stdin. Stream logs to the PC to avoid
adding writes to the SD card (the sampler itself only reads counters):

```sh
ssh root@DEVICE 'sh /data/zram-benchmark.sh plus-B-game-1 180' > plus-B-game-1.txt
```

Replace DEVICE with its IP address and adjust the SSH account to the configured login. Begin each run from a known
state. Use 180 seconds for gameplay and idle; for suspend/resume use a separate run. Durations are multiples of 5 s.

| Workload | Record |
| --- | --- |
| Menu idle | available RAM, CPU time, boot-to-menu time from boot.txt |
| Same DS game / same scene | FPS, frame-time percentiles if supported, audio stutter, CPU, temperature |
| Demanding supported emulator / scene | same metrics, crashes, memory stalls |
| BananaBrowser: same local page sequence or heavy RPG Maker port | launch success/time, peak memory pressure, swapped bytes, stutter |
| Sleep/wake and game exit with used ZRAM | resume time, functionality, swap device remains present, no swapfile |

For memory pressure, select a real workload that actually produces `pswpout` and nonzero ZRAM `mm_stat` data in B;
otherwise the run only tests overhead without swapping. Stop if the device becomes unresponsive. Do not deliberately
exhaust memory on a card containing unsaved work. A and B must use the same workload, not the same final RAM usage.

Inspect start/end deltas of CPU ticks, pswpin/pswpout, major faults, PSI total stall time (if available), OOM kills and
SD sectors written. `mm_stat` begins with original bytes, compressed bytes, and total allocated bytes; compare
original/allocated bytes for effective compression. Swap pages are not necessarily 4 KiB; use the target page size
when converting counters to bytes. SD writes may still occur from ordinary saves, logs or app activity. The swap
invariant is that no SD-backed swap is configured. Record external wall time / FPS separately; the sampler does not
measure frame times or battery power.

Proposed review criteria (not yet measured): no new OOMs or crashes in workloads that already worked; no more than
3% median FPS regression, no persistent extra audio stutter, no meaningful resume/boot regression, and evidence of
improved completion or memory headroom in a workload that swaps. If these fail, test lower swappiness (60) or size
(25%) and compare before changing the default. LZ4/50%/100 are initial choices, not measured optima.

Host checks: `sh system/tests/zram-test.sh` and `sudo sh system/tests/launchers-test.sh`. These mock kernel files and
commands; they do not exercise compression, hardware, suspend or the real swap syscall.
