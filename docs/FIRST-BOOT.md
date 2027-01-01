# The first boot on an RG DS or RG DS Plus

This page is what to flash, what should happen, what to try, and which files tell what went wrong.

## Flash

| Handheld | Image (from the [latest release](https://github.com/Bananalinux/BananaLinux/releases/latest), or `make rgds` / `make rgds-plus`) |
|---|---|
| RG DS | `banana-rgds.img.gz` |
| RG DS Plus | `banana-rgds-plus.img.gz` |

Write it to a microSD card with [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (Choose OS > Use
custom image; it takes the `.gz` as it is), put the card in the slot, power on. Avoid balenaEtcher: it has been
found to write the card incorrectly, and the handheld then fails to boot.

## What should happen

1. A second or two after power-on, the boot animation on both panels: the bananas drop onto the top screen, the
   cartridge goes into the console on the bottom one. The very first boot spends a few more seconds before it,
   making the data partition from the rest of the card.
2. The first-time setup, on both panels: the language, Wi-Fi (the networks around, the password on the keyboard), the
   time zone, the DS's name, a RetroAchievements account and box art. START skips a step, B goes back one. Settings >
   System > First-time setup runs it again.
3. The menu, on the Nintendo DS with no games: "Copy .nds files to roms/nds".
4. Power off (Start, then Y: Power > Shut down, or hold power 2 s), put the card in a computer: a `BANANA` drive with
   `roms/`, `bios/`, `banana/` and so on. Games go in `roms/nds`, `roms/gba`... (`banana/README.txt`).

## Things to try

- **Buttons**: A, B, X, Y, the d-pad, L, R, Start in the menu; A should be the right-hand button (the DS's).
- **Touch**: tap a cartridge on the bottom screen; the keyboard in Settings > Network.
- **Sound**: the menu's clicks; the volume keys; headphones (on the RG DS Plus the speakers should go quiet).
- **Sleep**: close the lid in a game, wait, open it. The game should carry on where it was within a moment.
  Close it in the menu; leave it closed overnight and see what the battery says in the morning.
- **Wi-Fi**: Settings > Network, choose your network, type the password.
- **Tailscale** (optional, off at first). In Settings > Network > Tailscale press A, then scan the QR code on the
  lower screen with your phone and approve the handheld. Use the Tailscale IP addresses of your servers. The card
  keeps its usual DNS settings. A disconnects and stops automatic connection at boot. X twice signs out while
  connected. The card holds the device keys in `banana/tailscale`, so sign out before giving it away.
- **A DS game**, and a game for another system (GBA, SNES...).

## Updating later

A build's `banana-<handheld>-<version>.update.tar` goes in `banana/updates/` on the card (from a computer, or over
Wi-Fi with Settings > Network > File sharing on); Settings > System > Updates > Update lists it, A twice writes it to
the card's other system slot, checks it and restarts automatically. The version before stays on the card: if the new
one doesn't reach the menu in two minutes, Banana restarts into the version before by itself, and Settings > System >
Updates > Previous version switches back by hand. Nothing on the data partition (games, saves, settings) is touched by
either. [BOOT-GUARD.md](BOOT-GUARD.md) has what the guard can and cannot save.

## When something is wrong

Everything Banana knows about a boot is in `banana/logs/` on the card (put it in a computer):

| File | What |
|---|---|
| `boot.txt` | the milestones, in seconds since the kernel started: init, rcS, the data partition, the panels, the menu |
| `boot-progress.txt` | the same milestones, copied to the card every 2 s for up to 3 minutes, or until the menu is up; `.1.txt` is the boot before, so a boot that hangs says where |
| `dmesg.txt` | the kernel's log (`dmesg.1.txt`: the boot before) |
| `banana-ui.log` | the menu's log (`.1`: the run before) |
| `sleep.log` | one line per sleep: how long it took to fall asleep, how long it slept, why it woke, how long the way back took |
| `sleep-devices.log` | with `sleep_debug = yes` in `banana/bananad.conf`: every device's suspend and resume time, slowest first |
| `superdrastic/` | SuperDrastic's logs |

`banana/panel-tune.txt` says what the panel tuner did to the refresh rate on the first boot. `BANANA-BOOT/rolled-back`
or `rollback-failed` on the boot partition says why Banana did or didn't go back to the version before by itself
([BOOT-GUARD.md](BOOT-GUARD.md)).

Send those files back and say what you saw. Some cases:

- **Black screens, and no `BANANA` drive on the computer afterwards**: the kernel or init never got far enough to
  make the data partition. Only a serial console tells more (the RG DS's UART at 1500000 baud, `ttyS2`).
  Before that, try another microSD card, written again: in several reports (#267, #311) the same image
  started from one card and not from another on the same handheld (the card that came with the handheld among the
  ones that didn't), or only after the card was taken out and put back. Why isn't known yet.
- **Black screens, but the `BANANA` drive is there**: `banana/logs/banana-ui.log` and `dmesg.txt` say why the menu
  couldn't open the panels.
- **The menu, but "Can't read the card's games"**: the `BANANA` partition couldn't be mounted (formatted as
  something other than exFAT?).
- **Slow wake from sleep**: set `sleep_debug = yes` in `banana/bananad.conf`, sleep and wake a few times, and send
  `sleep.log` and `sleep-devices.log`: they show which part of the handheld takes the time.

A serial cable on the RG DS's UART (`ttyS2`, 1500000 baud) shows everything as it happens; with `banana.console=1`
added to `extlinux/extlinux.conf`'s `APPEND` on the boot partition, rcS's milestones and the menu's log go there
too, as they do in QEMU (`tools/qemu-boot.sh`).

With Wi-Fi working, SSH saves taking the card out: put your public key in `banana/ssh/authorized_keys`, switch on
Settings > Network > File sharing > SSH, then `ssh root@<address>` (the address is under Settings > Network). `dmesg`,
`cat /run/banana/boot-times` and `tail -f /data/banana/logs/banana-ui.log` all work there.
