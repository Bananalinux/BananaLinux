<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS

Lightweight Linux for the Anbernic RG DS and RG DS Plus.

A pixel-art menu, two DS emulators and a system built around your handheld's two screens and lid. Add your games, choose an emulator and start playing.

<p align="center">
  <a href="https://bananaos-cfw.dev">Website</a> ·
  <a href="https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.0">Download</a> ·
  <a href="#get-it">Install</a> ·
  <a href="#new-in-0-8-0">What's new</a> ·
  <a href="#seen-on-youtube">Videos</a> ·
  <a href="#status">Known issues</a> ·
  <a href="https://bananalinux.github.io/BananaLinux/save-mover/">Move your saves</a> ·
  <a href="https://discord.gg/3wf73cK2Qq">Discord</a>
</p>

<p align="center">
  <a href="https://github.com/Bananalinux/BananaLinux/releases"><img src="https://img.shields.io/github/v/release/Bananalinux/BananaLinux?include_prereleases&style=for-the-badge&label=release&color=F0B429&labelColor=17161C" alt="Latest release"></a>
  <a href="https://github.com/Bananalinux/BananaLinux/releases"><img src="https://img.shields.io/github/downloads/Bananalinux/BananaLinux/total?style=for-the-badge&label=downloads&color=234346&labelColor=17161C" alt="Downloads"></a>
  <a href="https://bananaos-cfw.dev"><img src="https://img.shields.io/badge/website-bananaos--cfw.dev-F1EDE2?style=for-the-badge&labelColor=17161C" alt="Website: bananaos-cfw.dev"></a>
  <img src="https://img.shields.io/badge/handhelds-RG%20DS%20%C2%B7%20RG%20DS%20Plus-F1EDE2?style=for-the-badge&labelColor=17161C" alt="For the RG DS and RG DS Plus">
  <a href="https://discord.gg/3wf73cK2Qq"><img src="https://img.shields.io/badge/discord-join-F0B429?style=for-the-badge&logo=discord&logoColor=F1EDE2&labelColor=17161C" alt="Discord"></a>
</p>

> [!NOTE]
> **BananaOS 0.8.0 is released.** Card images and update packages for both handhelds are on the [0.8.0 release](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.0). This release was tested on a physical RG DS Plus; the original RG DS passed automated checks only. Read [Status and known issues](#status) before installing. If something goes wrong, [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) explains which logs to include in a report.

<a id="what-it-is"></a>
<img src="docs/img/readme/h-what.png" width="100%" alt="">

## What it is

BananaOS is a complete Linux system built for the Anbernic RG DS and RG DS Plus. It uses Buildroot, a Linux kernel with [ROCKNIX](https://rocknix.org) hardware support, BusyBox init and a dedicated interface for both screens. The system image is read-only; games, saves and settings live on a separate exFAT partition.

It starts directly in the menu, releases display, input and audio resources when launching a game, and pauses play when you close the lid. Updates install to a second system slot, so the previous version remains one restart away; the new slot starts on trial and rolls back automatically if it does not reach the menu. The menu speaks English, Simplified Chinese (简体中文, translated by Majirefy), Traditional Chinese (繁體中文, translated by Majirefy and Zhimiao), Russian (Русский, translated by Vladislav (LVD) and Ruslan (Nestrahoff)), Italian (Italiano, translated by Olympicus), Finnish (Suomi, translated by HANHITSI), Spanish (Español, translated by Pixelado Dev), Brazilian Portuguese (Português (Brasil), translated by marlupatrocinio) and German (Deutsch, translated by POTTomy).

### Supported devices

| | RG DS | RG DS Plus |
|---|---|---|
| Screens | 2 × 640×480 | 2 × 1024×768 |
| Analog sticks | Two | One |
| Storage | One microSD card slot | MicroSD card slot plus a second card slot for games |
| PSP | PPSSPP built in | EasyPSP, downloaded on the first game (also in the Store) |
| Dreamcast | Not available | EasyCast, downloaded on the first game (also in the Store) |
| Nintendo 3DS | Pocket Native built in; Peel 3DS in the Store (experimental) | Pocket Native built in; Peel 3DS in the Store (pre-release) |
| Device-exclusive Store apps | BananaBrowser | eReaderDS, Qmunana, Manganana, BananaFileManager |
| Speaker EQ | Sliders and custom profiles | Tuned profile, sliders and custom profiles |

Each handheld has its own card image and update package. A single image for both handhelds is not part of the 0.8.0 release.

<a id="seen-on-youtube"></a>
<img src="docs/img/readme/h-videos.png" width="100%" alt="">

## See BananaOS in action

<table>
  <tr>
    <td align="center" width="33%">
      <a href="https://www.youtube.com/watch?v=yW6LavgyhL4&t=948s"><img src="docs/img/readme/video-yW6LavgyhL4.png" alt="Retro Game Corps: Custom Firmware on the Anbernic RG DS Plus. Watch on YouTube"></a><br>
      <sub><a href="https://www.youtube.com/@RetroGameCorps">Retro Game Corps</a>: Custom Firmware on the Anbernic RG DS Plus. BananaOS from 15:48.</sub>
    </td>
    <td align="center" width="33%">
      <a href="https://www.youtube.com/watch?v=KPENdDlkI5M"><img src="docs/img/readme/video-KPENdDlkI5M.png" alt="forthenext: ANBERNIC RG DS Plus, BananaOS and your games tested. Watch on YouTube"></a><br>
      <sub><a href="https://www.youtube.com/@forthenext">forthenext</a>: ANBERNIC RG DS Plus, BananaOS and your games tested.</sub>
    </td>
    <td align="center" width="33%">
      <a href="https://www.youtube.com/watch?v=8eFy3ZvNbbg"><img src="docs/img/readme/video-8eFy3ZvNbbg.png" alt="Trenton Faykus: I tested 4 firmwares on RG DS Plus. here's why BananaOS wins. Watch on YouTube"></a><br>
      <sub><a href="https://www.youtube.com/@trentonfaykus">Trenton Faykus</a>: I tested 4 firmwares on RG DS Plus. here's why BananaOS wins.</sub>
    </td>
  </tr>
</table>
<p align="center"><sub>Thank you all! Made a video about BananaOS? Tell us on <a href="https://discord.gg/3wf73cK2Qq">Discord</a>.</sub></p>

<a id="new-in-0-8-0"></a>
<img src="docs/img/readme/h-new.png" width="100%" alt="">

## New in 0.8.0

The full list is in the [0.8.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.0). This release follows the 0.7.0 beta, whose [release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.7.0) cover the changes since 0.6.0.1.

**Systems and emulators**

- **31 new systems on the shelf**, each with its own folder under `roms/`, file types, box art and emulator choice. They include Master System, Game Gear, SG-1000, Mega CD, 32X, Famicom Disk System, Neo Geo Pocket and Color, WonderSwan and Color, Lynx, Virtual Boy, Pokémon mini, PC Engine and CD, Atari 2600 and 7800, ColecoVision, Intellivision, Vectrex, Odyssey 2, Amstrad CPC, Atari 800/XL/XE, Atari 5200, DOS, TIC-80, Arduboy, PSP, Dreamcast, PokeDaisy and RetroArch's own menu.
- **More RetroArch cores** to choose from in Settings, including Beetle PSX, Beetle PCE, Beetle NeoPop, Beetle Lynx, Gearboy, Gearsystem, Geargrafx, Genesis Plus GX, Mesen, Nestopia UE, Snes9x 2010, Stella 2014, SwanStation, VBA-M, ParaLLEl N64, MAME 2003-Plus and FB Alpha 2012.
- **Arcade in one tile:** Arcade, Neo Geo and CPS-1/2/3 share one tile on the home row when two or more have games. A opens the systems inside and B goes back. Settings › Look & sound › Arcade systems puts them back on the row.
- **PSP and Dreamcast** have their own shelves. On the RG DS Plus, games start in EasyPSP and EasyCast, which are downloaded the first time a game starts. On the RG DS, PSP games start in the built-in PPSSPP and Dreamcast is not available.
- **PokeDaisy is built into the image**, with its companion on the bottom panel. Pocket Native remains built in for the 3DS shelf, and Peel 3DS is available from the Store as a pre-release 3DS emulator.
- **Game & Watch** accepts MAME `.zip` sets with optional artwork and libretro `gw` `.mgw` ROMs, loose or in `.zip`/`.7z`. `.mgw` sets route to the `gw` core and MAME sets keep `mame-gnw`.
- **Launch and emulation fixes:** the right stick works again in RetroArch and PortMaster on the original RG DS; RetroArch's save-state slot survives a power-off; GBA saves no longer take over `saves/gba`; arcade games no longer flicker with V-Sync on; core load errors and failed starts are shown on screen and kept in `banana/logs/game.log`.

**The menu and look**

- **Home row:** Recently played first, then Favorites, the systems and an Apps tile. The row can go round (Endless row) or stop at both ends, and apps can appear among the systems instead of in a tile. The menu always starts on Recently played.
- **Look & sound rearranged:** Theme, Theme options, Home row, Scrape artworks, Screens, Sound, Clock, Date, Battery and Boot animation. Theme options gathers the accent colour, text colour, game pictures and motion. Screens holds both brightnesses and screen colours, which can be set for the top screen, the bottom screen or both.
- **Artwork and icons:** Games artworks (formerly Box art) fetches covers, logos, title screens, genres, developers, publishers, players and age ratings. A download or unpack that adds games starts the fetch by itself. The system and interface icons are new 64×64 pixel art.
- **Date** on the top bar has nine formats. **Reset options** keeps its rows anchored and resets emulator settings in their own scope. Play times survive a play-time file that cannot be read.
- **Languages:** German (Deutsch) is new; Simplified and Traditional Chinese are complete.

**Store, sharing and power**

- **New Store apps:** BananaBrowser (a two-screen web browser, RG DS only), Peel 3DS (a 3DS emulator with its own graphics driver), Qmunana, Manganana and BananaFileManager (RG DS Plus only). RetroArch has a tile of its own, and leaving the Store during a refresh returns to the menu at once.
- **Safer Store installs:** packages that try to write outside their own folder or are zip bombs are refused. The image's Store catalogue fixes `version_match` for Qmunana, Bilinana, Manganana and BananaFileManager; the online catalogue may still serve older patterns until PR #536 is merged.
- **Bshare and file sharing:** each upload writes its own part file and a retried file counts once; at most 32 connections are served at once. Bshare keys, Bluetooth pairings, root's SSH keys, Wi-Fi and account secrets stay off the shared card.
- **Updates:** a package that does not fit the free slot is refused before anything is written; no update or slot switch happens while a second BananaOS card is in the handheld.
- **Sleep, battery and shutdown:** deep sleep holds instead of falling back to a lighter sleep; the battery percentage is smoothed and 0% is a clean shutdown; a running game gets 6 seconds to quit before shutdown; the USB port behaves as on the stock firmware.
- **Under the hood:** the motion-sensor driver for the RG DS is built in (the menu does not use it yet); the system partition is compressed about a quarter smaller; the RG DS image is assembled from the same build as the RG DS Plus image; build and artifact checks refuse an image in which a shipped program cannot be started.

<a id="get-it"></a>
<img src="docs/img/readme/h-install.png" width="100%" alt="">

## Get it

### New installation

<p align="center">
  <a href="https://github.com/jesussaves-dev/banana-linux-flasher"><img src="docs/img/readme/flasher.png" width="100%" alt="BananaLinux Flasher by jesussaves-ai, the easy way onto a card: its window (choose your handheld, select the target drive, wipe and flash) next to a microSD card with the bunch on its label. 1, pick your handheld. 2, pick the microSD card. 3, Download and Flash. The newest release, SHA-256 checked, written straight to the card. Windows .exe, Linux, macOS. Get the flasher"></a>
</p>

Flashing erases the selected card. Back up anything on it you want to keep, and check the selected drive before you start.

The easiest route is the [BananaLinux Flasher](https://github.com/jesussaves-dev/banana-linux-flasher) by jesussaves-ai: choose your handheld, choose your microSD card, then download and flash. It fetches the newest BananaOS image, checks it against the release's SHA-256 and refuses your computer's own disks.

- Windows: download `BananaLinuxFlasher.exe` from [its releases](https://github.com/jesussaves-dev/banana-linux-flasher/releases/latest) and run it. It is an unsigned community build, so SmartScreen may ask: More info > Run anyway. It asks for elevation only when you start a flash.
- Linux: download `BananaLinuxFlasher-<version>-x86_64.AppImage` from its releases, make it executable and run it.
- macOS: run it from source with Python 3 and Tkinter (`python3 flash_banana.py`).

Or flash by hand: download the image for your handheld from the [0.8.0 release](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.0) and open it in [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (Choose OS > Use custom image) without unzipping it. Avoid balenaEtcher: several people have found it writes the card incorrectly, and the handheld then fails to boot.

| Handheld | Card image | Update package | Checksums |
|---|---|---|---|
| RG DS Plus | [banana-rgds-plus.img.gz](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/banana-rgds-plus.img.gz) | [banana-rgds-plus-0.8.0.update.tar](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/banana-rgds-plus-0.8.0.update.tar) | [SHA256SUMS-rgds-plus.txt](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/SHA256SUMS-rgds-plus.txt) |
| RG DS | [banana-rgds.img.gz](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/banana-rgds.img.gz) | [banana-rgds-0.8.0.update.tar](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/banana-rgds-0.8.0.update.tar) | [SHA256SUMS-rgds.txt](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.0/SHA256SUMS-rgds.txt) |

Insert the card and power on. The first boot prepares your data partition, plays its arrival animation, then guides you through language, Wi-Fi with a connection test, the time zone, the DS's name, a RetroAchievements account and box art. A continues, B goes back, and START skips the current step. To add games, open the `BANANA` drive on your computer and copy them into `roms/nds`, `roms/gba` and the other system folders, or copy them over Wi-Fi. `banana/README.txt` on the card lists the folders and BIOS files.

<a id="update"></a>
### Update an existing installation

- **From 0.7.0 or an 0.8.0 beta:** put `banana-rgds-plus-0.8.0.update.tar` (RG DS Plus) or `banana-rgds-0.8.0.update.tar` (RG DS) in `banana/updates` on the card, then open Settings › System › Updates › Update, press A on the package and A again. Or use Check for updates and Download over Wi-Fi. The updater checks every file against the package's `sha256sums`, writes the other system slot, reads it back and only then switches the default. The running system is never touched. The new slot starts on trial and rolls back to the previous slot if it does not reach the menu within 120 seconds. Games, saves and settings stay, but both slots share the same data partition: back up saves and settings first.
- **From 0.6.0.1 directly:** update to 0.7.0 first if you want boot trial and automatic rollback on the next update, because 0.6.0.1's updater did not copy `boot-confirm`. Settings › System › Updates › Previous version works both ways once 0.7.0 or later is installed.
- **From 0.6.0 or earlier:** install 0.6.0.1 first so the updater follows BananaOS to the Bananalinux organization, then update through 0.7.0 to 0.8.0.
- If a package is reported as damaged, download it again and compare its SHA-256 with the release's `SHA256SUMS-<handheld>.txt` file.

### Recovering a card

- If the handheld starts but the new version misbehaves, use Settings › System › Updates › Previous version. It switches back to the other slot and puts that slot on trial when it supports boot confirmation.
- If the menu does not come up, put the card in a computer. `BANANA-BOOT/extlinux/extlinux.conf` holds `DEFAULT a` or `DEFAULT b`; set it to the slot that worked, and delete `trial` and `rollback-failed` after reading them. Logs are in `banana/logs/` (`updates.log`, `boot-progress.txt`, `boot.txt`, `dmesg.txt`).
- The boot guard runs from `rcS`, so it cannot recover a failure before that (U-Boot, kernel, device tree, early boot) or an unwritable boot partition. [docs/BOOT-GUARD.md](docs/BOOT-GUARD.md) covers what it can and cannot recover and the manual steps.

### Move your saves

Coming from GammaOS or ROCKNIX? The [Save Mover](https://bananalinux.github.io/BananaLinux/save-mover/) backs up your saves, converts them and places them in the card's folders, all in your browser. A ROCKNIX `.dsv` next to a game is used as its save the first time.

Where they are on the card: since 0.5.3 every system RetroArch and BananaFront run (PlayStation and N64 too) keeps its saves in `saves/` itself, one folder for all, so Home server sync finds them; only the Game Boy Advance's are in `saves/gba` (one save for gpSP, mGBA and BananaGBA) and the DS's in `saves/nds` (BananaDS) and `drastic/backup` (DraStic). Older per-core folders were moved there once, with a copy kept in `banana/saves-legacy`.

<a id="a-tour"></a>
<img src="docs/img/readme/h-tour.png" width="100%" alt="">

## A tour

A look around BananaOS, captured on an RG DS Plus running 0.4.2. The icons, themes and some Settings labels have changed since, but the workflow is the same. For current themes, see [Themes](#themes).

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/img/readme/shot-home.png" alt="Home: the Nintendo DS on the system shelf (bottom), its 8 games, 7 played and 8h 15m on the top panel with the last game played"><br><sub>Home: your systems, recent games and play stats.</sub></td>
    <td align="center" width="33%"><img src="docs/img/readme/shot-library.png" alt="The DS library: Pokémon Black Version 2's box art, genre and year, 45 plays, 1h 47m and 6 of 187 achievements on the top panel; the games as cartridges on the bottom"><br><sub>Library: box art, play time and achievement progress.</sub></td>
    <td align="center" width="33%"><img src="docs/img/readme/shot-options.png" alt="A game's options: Emulator BananaDS, Shader, Threaded 3D, Microphone and Name, with the selected row explained on the top panel"><br><sub>Per-game options: choose an emulator and settings for each game.</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/readme/shot-game.png" alt="Mario Kart DS's title screen across both panels"><br><sub>In play: one DS screen on each display.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-game-menu.png" alt="BananaDS's in-game menu: Resume, Save, Load, Quick settings, Restart game and Quit game as tiles on the bottom panel; the game's session, last save and achievements on the top"><br><sub>In-game menu: save, load and adjust quick settings.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-store.png" alt="The App Store: eReaderDS with an update from 1.27.3 to 1.27.4 and its notes on the top panel; the Apps tab with eReaderDS and Bank & Trade on the bottom"><br><sub>Store: install and update apps from the menu.</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/readme/shot-settings.png" alt="Settings: six groups as tiles (Display & sound, Sleep & power, Nintendo DS, Other systems, Network, System); the selected group's contents on the top panel"><br><sub>Settings: six groups, with help on the top screen.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-light.png" alt="The light theme: the home screen in warm paper tones"><br><sub>Light theme: the same interface in a lighter palette.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-carts.png" alt="The Carts theme: the DS games as 3D cartridges on a shelf, Mario Kart DS selected, its stats on the top panel"><br><sub>Carts: browse your games on a 3D shelf. Experimental.</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/readme/shot-zh-home.png" alt="The home screen in Simplified Chinese"><br><sub>Simplified Chinese: translation by Majirefy.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-zh-settings.png" alt="Settings in Simplified Chinese: 显示与声音, 睡眠与电源, Nintendo DS, 其他系统, 网络, 系统"><br><sub>Simplified Chinese settings.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-nds.png" alt="Settings > Nintendo DS: Emulator BananaDS, Quick resume, DS language, DS name, Shader LCD grid 2x"><br><sub>Nintendo DS settings: emulator, shader, DS language and name.</sub></td>
  </tr>
</table>

<p align="center">
  <img src="docs/img/boot-animation.gif" width="300" alt="The boot animation: a pixel-art bunch of bananas drops onto the top screen while a BANANA cartridge slides into the console on the bottom screen">
</p>
<p align="center"><sub>The boot animation.</sub></p>

<a id="nintendo-ds"></a>
<img src="docs/img/readme/h-emulators.png" width="100%" alt="">

## Nintendo DS: two emulators, your choice

<p align="center">
  <img src="docs/img/readme/emulators.png" width="100%" alt="SuperDrastic: DraStic, built for both screens. 2x rendering with Gengis Engine 3D, per-game CPU tuning, save states with previews and shader settings. BananaDS: melonDS, with more ways to play. RetroAchievements and Nintendo WFC online play, real microphone support, cheats and fast-forward.">
</p>

Both put each DS screen on its own display and include an in-game menu for save states, shaders and quick settings. Choose a default in Settings › Nintendo DS, or press X on a game in the library to choose its emulator.

| | [SuperDrastic](https://github.com/Bananalinux/SuperDrastic) | BananaDS |
|---|---|---|
| Core | DraStic by Exophase, adapted for the RG DS and RG DS Plus | The melonDS core on BananaOS's display path and menu |
| 3D | Gengis Engine at 2x, threaded | Gengis Engine at 2x, threaded; 3x and 4x (experimental) |
| Low latency (experimental) | Yes | Yes: a press shows about two refreshes sooner |
| CPU clocks | Per-game tuning | Steps down only when the heaviest frames still fit |
| RetroAchievements | No | Softcore, with the account from setup |
| Online play | No | Nintendo WFC through Kaeru |
| Microphone | A "blow" key | The real microphone |
| Extras | Shaders, save slots with both screens as their picture | Cheats for 4,000+ games, fast-forward (R2), FPS counter, screenshots (F + L2), save slots with both screens as their picture |

Press F for the in-game menu; the Anbernic button also opens it. In DS games, both emulators: F + R saves a state and F + L loads it, L2 (or F + SELECT) swaps the two screens, R2 fast-forwards and L3 blows on the mic (Settings › Nintendo DS › Buttons changes L2, R2, L3 and R3). More in [docs/EMULATORS.md](docs/EMULATORS.md), the contract between the menu and any emulator.

**Quick resume note:** on the RG DS Plus, *Kirby: Canvas Curse* crashed twice on resume after saving a Quick resume state in SuperDrastic. Leave Quick resume off for SuperDrastic if affected; BananaDS resumed the game successfully in the release test. See [Known limitations](#status).

<a id="and-the-rest"></a>
<img src="docs/img/readme/h-systems.png" width="100%" alt="">

## More systems, apps and ports

BananaOS ships with RetroArch and a broad set of libretro cores, BananaFront for 2D systems, and two DS emulators. Additional emulators and apps can be installed from the Store.

### Built-in emulators

- **Nintendo DS:** SuperDrastic (DraStic) and BananaDS (melonDS).
- **BananaFront:** BananaOS's own frontend for Game Boy, Game Boy Color, GBA, Mega Drive, NES, SNES and PICO-8, and for Commodore 64 and ZX Spectrum. RetroArch can be selected instead in Settings › Other systems › Frontend.
- **RetroArch:** built in with the cores in the table below. More cores can be downloaded with RetroArch's Core Downloader and then chosen in Settings.
- **PokeDaisy:** built in for Pokémon games on Game Boy, Game Boy Color, GBA and DS, with its companion on the second screen.
- **Pocket Native:** built in for Nintendo 3DS games rebuilt on a PC with its kit from your own dumps.
- **Game & Watch:** MAME built in for MAME ROM zips and libretro `gw` `.mgw` ROMs, on both screens.
- **PPSSPP:** built in and used for PSP games on the RG DS. On the RG DS Plus, PSP games use EasyPSP instead.
- **Ports and PICO-8:** PortMaster is installed from the Store. PICO-8 runs through fake-08 built in, or the official PICO-8 when `pico8_64` is in `roms/pico-8`.

Each system runs on one screen; the other holds touch tiles for save, load, menu, fast-forward and quit, or a game companion. Shaders, screen borders, integer scaling, per-system and per-game configurations, and button assignments are in Settings › Other systems. R2 fast-forwards in the 2D systems' games. Settings › Other systems › Per system configurations gives every system its own emulator, screen, shader, border, picture size, colour options and buttons.

| System | Cores (first is the default; RetroArch cores built for the Cortex-A55) |
|---|---|
| GBA | gpSP, mGBA, BananaGBA or VBA-M |
| Game Boy, Game Boy Color | Gambatte, mGBA or Gearboy |
| NES | BananaNES (a FCEUmm fork), FCEUmm, Nestopia UE or Mesen |
| SNES | Snes9x, BananaSNES or Snes9x 2010 |
| Mega Drive | PicoDrive or Genesis Plus GX |
| Master System, Game Gear, SG-1000 | PicoDrive, Genesis Plus GX or Gearsystem |
| Mega CD, 32X | PicoDrive (Mega CD also Genesis Plus GX) |
| Famicom Disk System | FCEUmm, Nestopia UE or Mesen |
| PlayStation | PCSX ReARMed, SwanStation or Beetle PSX |
| N64 | Mupen64Plus-Next or ParaLLEl N64 |
| Atari 800, XL, XE and 5200 | Atari800 |
| Amstrad CPC | Caprice32 |
| DOS | DOSBox Pure |
| TIC-80 | TIC-80 (Lua carts) |
| Arduboy | Ardens |
| Commodore 64 | VICE |
| ZX Spectrum | Fuse |
| PICO-8 | fake-08 (or the official PICO-8 when on the card) |
| Neo Geo Pocket and Color | RACE or Beetle NeoPop |
| WonderSwan and Color | Beetle Cygne |
| Lynx | Handy or Beetle Lynx |
| Virtual Boy | Beetle VB |
| Pokémon mini | PokeMini |
| PC Engine and PC Engine CD | Beetle PCE FAST, Beetle PCE or Geargrafx |
| Atari 2600 | Stella or Stella 2014 |
| Atari 7800 | ProSystem |
| ColecoVision | Gearcoleco |
| Intellivision | FreeIntv |
| Vectrex | vecx |
| Odyssey 2 | O2EM |
| Arcade, Neo Geo, CPS-1/2/3 | FinalBurn Neo, MAME 2003-Plus or FB Alpha 2012 (no MAME 2003-Plus for CPS-3) |
| Game & Watch | MAME (MAME `.zip` sets) or libretro `gw` (`.mgw`) |
| Nintendo 3DS | [Pocket Native](https://github.com/whovian64/pocket-native) built in; Peel 3DS from the Store |
| PSP | PPSSPP built in on RG DS; [EasyPSP](https://github.com/artmanul7/easypsp) on RG DS Plus |
| Dreamcast (RG DS Plus) | [EasyCast](https://github.com/artmanul7/easycast) |

BIOS files are the user's own and go in `bios/`; none is included. DSi games and DSiWare need `dsi_bios9.bin` and `dsi_bios7.bin` dumped from your own DSi (optionally `dsi_nand.bin`); without them they stop at a white screen. DSi-enhanced DS games run as DS games.

### Store-installable emulators and packages

The Store installs and updates:

- **EasyPSP** (artmanul7): PPSSPP with Arm's Mali Vulkan driver for the RG DS Plus. Also downloaded automatically the first time a PSP game starts on the Plus.
- **EasyCast** (artmanul7): Flycast with Arm's Mali Vulkan driver for the RG DS Plus. Also downloaded automatically the first time a Dreamcast game starts on the Plus.
- **Peel 3DS** (Noctil Patchworks): a pre-release Nintendo 3DS emulator with its own Mesa graphics driver. Tested on the RG DS Plus; experimental on the RG DS.
- **GBA DS** (kyannon): a dual-screen Game Boy Advance emulator built on mGBA, with second-screen map and HUD support for 37 games.
- **PortMaster:** ports, as on ROCKNIX, on the Ports shelf.
- **Poketool** (Pokémon bank and save editor), **Banana Player** (media player), **Banana Kana**, **Pixelado Party** (local multiplayer for DS and GBA games), **Bshare** (LocalSend), **PokeDaisy** and **Pocket Native**. Bshare, PokeDaisy and Pocket Native are built in; the Store updates or reinstalls them.
- **RG DS Plus only:** eReaderDS, Qmunana, Manganana and BananaFileManager.
- **RG DS only:** BananaBrowser.

Built-in apps also include Files, Store, Activity, Randomizer, RetroArch's tile and Döda Kvarter.

### Companions and extras

- **Companions on the second screen:** the Pokémon companion for Ruby, Sapphire, Emerald, FireRed, LeafGreen and the hacks Glazed, Gaia, Heart & Soul, Lazarus, Seaglass, SoulGold and Unbound (with a Nuzlocke-style Challenge mode); game companions for 500+ GBA games (off by default); and the DS Pokémon companion (alpha) for Diamond, Pearl, Platinum, HeartGold, SoulSilver, Black, White, Black 2 and White 2 in BananaDS (off by default). More in [docs/COMPANIONS.md](docs/COMPANIONS.md).
- **Game & Watch** uses MAME ROM zips and artwork zips in `roms/gameandwatch` and `roms/gameandwatch/artwork`, or libretro `.mgw` ROMs. Multi-screen games put one screen on each panel, with the unit's artwork around the LCD. Names and covers fill in by themselves for MAME zip sets. F opens MAME's menu, L2 swaps the panels and F + L2 takes a screenshot.
- **Activity** shows play time, a timeline and trends, and what to play next. **Randomizer** picks one random game from the card.
- **Search and artwork:** search names, genres or years across every system (Select; a Chinese name can also be found by the first letters of its pinyin). Recently played and Favorites shelves, artwork from libretro, [TwilightBoxart](https://boxart.kirovair.com/) or IGDB, games on a second SD card on the RG DS Plus, and a game companion beside supported titles.
- **Your library on a home server** (Settings › Network › Home server): BananaOS's own Romhost syncs games, box art and saves. With RomM, saves sync both ways and games can be downloaded one at a time from the server. How saves are kept safe is described [below](#saves-and-a-home-server).
- **Files:** copy, move, rename and delete files and folders, and make folders, on the card and the RG DS Plus's second SD card. It also gets games from a NAS or a computer over SMB, SFTP or FTP(S), into the guessed folder or any folder chosen, or pasted where you want them. A cut download resumes where it stopped; zip, 7z and RAR archives are unpacked, including multi-volume and password-protected ones. Close the lid and the download finishes before the handheld sleeps.
- **File sharing:** over Wi-Fi the card is `\\<address>\banana` (default login `banana` / `linux`, changeable in Settings › Network › File sharing), with `\\<address>\sd2` for the RG DS Plus's second card. With a name and password, `sftp://<address>` works with the same login for FileZilla or a phone's file manager; Guest mode opens the share without a password and turns SFTP off. Wi-Fi, account, SSH and pairing secrets are hidden from the share. Copied games show up in the menu.

### Saves and a home server

With **RomM 5.4 or newer**, each game's save is its ROM's `autosave` slot, shared with the other devices on your RomM (Grout, other handhelds), unless Save slot on the Home server page names another. Which way a save goes is decided by its contents against the version both sides last had, never by the files' dates.

- **A save is never lost to the sync.** Every save it replaces is kept on the card first, in `banana/save-vault`, and nothing on the server is deleted or overwritten.
- **Changed on both sides:** both are kept and the save is held. You are asked before the game starts, or you choose on Settings › Network › Home server › Manage saves, which also lists the kept copies.
- **A save gone or blank on the card** is never sent, and one that had synced before is never refilled by itself: you are asked whether to take the server's. A game that never synced takes the server's save.
- **Around a game,** with Auto sync on, its save goes to the server as you leave it and is kept in the vault at once when the server cannot be reached. On RomM 5.4 or newer it can also be brought up to date before the game starts (Sync before playing).
- **DS:** DraStic's and BananaDS's saves are kept in step by their contents. When both changed, the emulator you start plays its own and the other is kept in the vault.
- **Save states** with RomM sync only when Save states is switched on; a state from the server goes to the vault, never in place of yours. DraStic's states do not sync.
- **An older RomM** (before 5.4) syncs saves after a game only, with no slots. **Romhost** follows Homeport's conflict plan.

Back up `saves/`, `states/` and `drastic/` on the card before your first sync with a new server. Nothing on the handheld removes a kept copy; `banana/save-vault` can be cleared by hand.

<a id="themes"></a>
<img src="docs/img/readme/h-themes.png" width="100%" alt="">

## Themes

A theme file can draw the whole menu: where everything is, how it looks and how it moves. Fourteen full layout themes are built in: Comic Panel, Coral Reef, Felt Table, Glass dark, Glass light, Neon Arcade, Oak Bookshelf, Orbital HUD, Paper Notebook, Phosphor Terminal, Plaza dark, Plaza light, Swiss Poster and Vinyl Lounge. The simpler Canvas, Ocean, Sakura, Sunset and Terminal colour themes and the standard Dark, Light and Carts looks are also included. Pick one in **Settings › Look & sound › Theme** (A opens a gallery with previews).

<p align="center">
  <img src="docs/img/readme/themes.png" width="100%" alt="The ten original layout themes on the home screen: Comic Panel, Coral Reef, Felt Table, Neon Arcade, Oak Bookshelf, Orbital HUD, Paper Notebook, Phosphor Terminal, Swiss Poster and Vinyl Lounge">
</p>
<p align="center"><sub>The ten original layout themes, top over bottom, as the Banana Theme Studio draws them. Glass and Plaza light/dark followed in 0.7.</sub></p>

- Make your own, or edit one of these: open the [Banana Theme Studio](https://bananalinux.github.io/BananaLinux/theme-studio/). Nothing to install, and nothing you make leaves your computer.
- Put your theme in `banana/themes/` on the card (over file sharing, or with the card in a computer), then pick it in Settings. A file there with the same name as a built-in theme replaces it. Pick **Dark** to go straight back to the normal look.
- The built-in themes cannot be deleted: they are part of the read-only system and always stay in the list. The copies in `banana/themes/` are yours to change or delete; a deleted copy only brings back the built-in one of that name.
- The guide: [docs/MAKE-A-THEME.md](docs/MAKE-A-THEME.md). The file format: [docs/THEMES.md](docs/THEMES.md).

<a id="made-for-it"></a>
<img src="docs/img/readme/h-hardware.png" width="100%" alt="">

## Built for two screens and a lid

- Suspend and resume: close the lid and the game pauses, the card is flushed and the handheld sleeps. Open it and the game carries on. Woken in a bag, it goes back to sleep. With Power off after sleeping, a long sleep on the battery saves the game and turns the handheld off; press power and you are back in it.
- Deep sleep is that same sleep, with nothing to switch on: closing the lid, a short press of the power button, **Sleep** in the Power menu (START on the home screen, then Y) and idle minutes in the menu (10 unless changed) all suspend the handheld to RAM (`mem_sleep = deep` in `bananad.conf`, the default). Only if a suspend fails does that one sleep use a lighter kind. On the charger it stays awake with the screens off instead, so the charging light stays on. `banana/logs/sleep.log` on the card has a line for every sleep.
- Sound without setup: the speakers or headphones switch the moment headphones are plugged in, during a game too. Bluetooth headphones and speakers work as well, with aptX, aptX HD, LDAC and FastStream. A speaker EQ (Settings › Look & sound › Sound) has a tuned profile for the RG DS Plus speakers.
- Battery care: while asleep it checks the battery and shuts down cleanly before it runs flat. The LEDs work as on ROCKNIX: green, red at 20%, blinking red at 5%, amber while charging.

<details>
<summary>Hardware details</summary>

- Both 640x480 (RG DS) or 1024x768 (RG DS Plus) screens are driven directly, with no compositor.
- The RG DS's screens are retuned from 60.10 Hz to 60.0013 Hz in the device tree; on the RG DS Plus, `banana-panel-tune` reads the real pixel clock on the first boot and retunes both screens to 59.999 Hz.
- No sound server: audio goes to the RG DS Plus's AW88166 amplifiers or the headphones directly; the microphone records from the rk817 at full level.
- The RG DS has two analog sticks and the RG DS Plus has one. The right stick works in RetroArch and PortMaster on the RG DS.
- The RG DS's ICM-42607P gyroscope and accelerometer driver is built into the kernel; nothing in the menu uses it yet.

</details>

<a id="status"></a>
<img src="docs/img/readme/h-status.png" width="100%" alt="">

## Status and known issues

BananaOS 0.8.0 was tested on a physical RG DS Plus: the corrected 0.8.0 beta was updated to the release package, both slots and saved data were checked, and startup and a cold boot were confirmed. Both screens, controls, touch, speakers, lid sleep and wake, Wi-Fi and the Store were tested. EasyPSP, EasyCast, BananaDS, SuperDrastic (cold start) and GBA via gpSP/BananaFront were played; BananaDS also resumed with Quick resume enabled. Bluetooth discovery started; pairing and Bluetooth audio were not tested.

The original RG DS passed automated package and simulated update checks only; it was not physically tested for 0.8.0. Both models' automated checks included downloads from a local release feed, virtual boot, Previous version and simulated failed-start recovery. No physical rollback or live GitHub OTA download was attempted. The virtual display could not show GBA gameplay; actual GBA graphics were verified only on the RG DS Plus. The two card images were built and checked locally, not by the optional CI image job. [Upstream checks for this commit](https://github.com/Bananalinux/BananaLinux/actions/runs/49910560867) are on GitHub. These checks are not a compatibility guarantee.

Known limitations in 0.8.0:

- **SuperDrastic Quick resume:** on the RG DS Plus, *Kirby: Canvas Curse* crashed twice on resume after saving a Quick resume state. Leave Quick resume off for SuperDrastic if affected. BananaDS resumed the same game successfully in the release test.
- **Game & Watch artwork and game panel:** name and cover generation scans only `*.zip`/`*.ZIP` MAME sets, so added `.mgw` and `.7z` files show the file name and their own picture instead of generated MAME names and covers. A `.mgw` game routed to the `gw` core does not get the game panel on the other screen. A `.7z` that MAME does not recognize is sent to the `gw` core without checking for an `.mgw` member.
- **Audio route changes:** switching between speakers and headphones while a game is running takes effect the next time the emulator opens the audio device ([docs/EMULATORS.md](docs/EMULATORS.md)). Open reports include the microphone in *The Legend of Zelda: Spirit Tracks* ([#532](https://github.com/Bananalinux/BananaLinux/issues/532)) and fast-forward ratio and sound adjustments on GB/GBC/GBA ([#517](https://github.com/Bananalinux/BananaLinux/issues/517)).
- **Artwork:** Pixelado Party's Store icon and screenshots are fetched from GitHub rather than shipped, so they do not show offline. PSP games do not use their internal `ICON0.PNG` as fallback box art ([#526](https://github.com/Bananalinux/BananaLinux/issues/526)).
- **Store online catalogue:** the image's catalogue includes the `version_match` fix for #531, but the Store refreshes its catalogue from `main`; until PR [#536](https://github.com/Bananalinux/BananaLinux/pull/536) is merged there, an online refresh can still offer the old patterns. The offline copy in the image is fixed.
- **Reset options failure message:** if `settings.conf` cannot be written, the menu can still show a success toast. Low severity and pre-existing.
- **Device and feature limits:** EasyPSP, EasyCast, Qmunana, Manganana, BananaFileManager and eReaderDS are RG DS Plus only; on the RG DS, PSP uses PPSSPP and Dreamcast does not start. BananaBrowser is RG DS only. Peel 3DS is a pre-release emulator (tested on the RG DS Plus, experimental on the RG DS). Bluetooth devices that require a PIN or passkey, such as keyboards and Wii remotes, do not pair yet. The RG DS motion-sensor driver is unused by the menu.
- **Automatic rollback** is covered by host tests and simulated updates; it has not been observed recovering a failed start on a physical handheld for this release. A direct upgrade from 0.6.0.1 has no automatic rollback on its first boot, because 0.6.0.1's updater did not copy `boot-confirm`.
- **DSi games and DSiWare** (.dsi, .cia, also zipped or 7z'd) run on BananaDS only with the BIOS dumped from your own DSi: put `dsi_bios9.bin` and `dsi_bios7.bin` (64 KB each) in `bios/` on the card. Optionally add `dsi_nand.bin`; without it BananaDS keeps DSiWare saves on a NAND of its own. Without the BIOS they stop at a white screen. DSi-enhanced DS games (such as Pokémon Black 2 / White 2) run as DS games.
- **Home server sync** was developed and tested on PCs against stand-ins for RomM 5.4 and in QEMU; it was not exercised on a handheld for 0.8.0.

Not available yet:

- One card image for both handhelds: each has its own image and update package for now.

What's next: [docs/ROADMAP.md](docs/ROADMAP.md). Every release's notes: [Releases](https://github.com/Bananalinux/BananaLinux/releases).

<a id="build"></a>
<img src="docs/img/readme/h-build.png" width="100%" alt="">

## Build

### Build from source

On Linux (Debian/Ubuntu: `build-essential bc bison flex libssl-dev libelf-dev unzip rsync cpio file wget python3-dev swig libgnutls28-dev`). The latest release is the tag `v0.8.0`:

```sh
make rgds          # output/rgds/images/banana-rgds.img.gz
make rgds-plus     # output/rgds-plus/images/banana-rgds-plus.img.gz
```

`make both` builds the RG DS Plus image once and assembles both the RG DS Plus and RG DS images from it. The first build fetches Buildroot and everything it builds, and takes an hour or more. The whole image boots in QEMU with no handheld (`tools/qemu-boot.sh`, also the CI's `boot` job): the first boot, the menu on two virtual panels, a game started from the library, and a shutdown from the settings.

### Work on the menu

No handheld needed:

```sh
make ui            # ui/banana-ui for this computer
make test          # renders the menu from a test library into ui/tests/out
```

Some helper suites are skipped when optional libraries or tools are missing; read the test output rather than assuming every suite ran.

[CONTRIBUTING.md](CONTRIBUTING.md) has the packages to install, every test suite and what it needs, and how reports, translations and pull requests get in.

| Path | What |
|---|---|
| `ui/` | `banana-ui`: the KMS host (`src/`), ROCKNIXDS Pixel's engine (`rnds/`), its assets, the headless tests |
| `system/bananad/` | `bananad` (sleep, lid, power button, LEDs, sound routing, volume and brightness, battery guard) and `banana-panel-tune` |
| `system/rootfs/` | init, first boot, `banana-perf`, sleep hooks, the game launchers, default settings |
| `buildroot/` | defconfigs, Banana's packages, the RG DS board (kernel patches, device trees, drivers, U-Boot, image layout) |
| `store/` | the Store's catalogue and the built-in app sources |
| `tools/` | the menu engine's import, ROCKNIX's hardware sync, the pixel bunch, the logo, the boot animation, the Banana Theme Studio (`theme-studio/`), this page's pictures (`make-readme-art.py`) |
| `web/` | the website on GitHub Pages: the [Save Mover](https://bananalinux.github.io/BananaLinux/save-mover/), with the [Banana Theme Studio](https://bananalinux.github.io/BananaLinux/theme-studio/) (`tools/theme-studio/`) published next to it |
| `docs/` | [ARCHITECTURE.md](docs/ARCHITECTURE.md), [BOOT-GUARD.md](docs/BOOT-GUARD.md), [EMULATORS.md](docs/EMULATORS.md), [FIRST-BOOT.md](docs/FIRST-BOOT.md), [COMPANIONS.md](docs/COMPANIONS.md), [MAKE-A-THEME.md](docs/MAKE-A-THEME.md), [THEMES.md](docs/THEMES.md), [THEME-EDITOR.md](docs/THEME-EDITOR.md), [PERFORMANCE-0.5.0.md](docs/PERFORMANCE-0.5.0.md), [ROADMAP.md](docs/ROADMAP.md) |

<a id="credits"></a>
<img src="docs/img/readme/h-credits.png" width="100%" alt="">

## Built on community work

The people who make BananaOS (also in Settings › System › Credits):

- **Development:** JorreFog (maintainer) · jesussaves-ai · marlupatrocinio
- **Translation:** Majirefy (简体中文, Simplified Chinese) · Majirefy and Zhimiao (繁體中文, Traditional Chinese) · Vladislav (LVD) and Ruslan (Nestrahoff) (Русский, Russian) · Olympicus (Italiano, Italian) · HANHITSI (Suomi, Finnish) · Pixelado Dev (Español, Spanish) · marlupatrocinio (Português (Brasil), Brazilian Portuguese) · POTTomy (Deutsch, German)
- **QA:** Duncan · Majirefy · Smizzle · nigel777 · v (QA and mod)
- **UI/UX:** Numberjerry

Thanks to:

- Vladislav (LVD) and Ruslan (Nestrahoff) for the Russian (Русский) translation.
- Olympicus for the Italian (Italiano) translation.
- HANHITSI for the Finnish (Suomi) translation.
- Pixelado Dev for the Spanish (Español) translation.
- marlupatrocinio for the Brazilian Portuguese (Português (Brasil)) translation.
- POTTomy for the German (Deutsch) translation.
- Majirefy and Zhimiao for the Traditional Chinese (繁體中文) translation.
- Majirefy for the Simplified Chinese (简体中文) translation. The characters are drawn with [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) (缝合像素字体) by TakWolf. To translate BananaOS into your language, ask for the translation document; `tools/lang-from-docx.py` turns a filled-in one into `ui/assets/lang/<language>.tsv`.
- jesussaves-ai: the [BananaLinux Flasher](https://github.com/jesussaves-dev/banana-linux-flasher), the card writer for Windows, Linux and macOS, and in BananaOS the PS1 game panel, the game panel's idle dimming, the microphone routing and the Reset rows.
- casualducko: the zero-copy panel patch for LÖVE apps on both panels (eReaderDS).
- swouapiy: the shutdown animation (the boot animation backwards).
- The Pokémon companion is inspired by [PokeDaisy](https://pokedaisy.com) by Lidor Itzhari (lidor30), the companion app for Android handhelds with two screens. BananaOS's is its own code, written from the games' documented data.
- 3DS games rebuilt with [Pocket Native](https://github.com/whovian64/pocket-native) by whovian64, a fork of fearkov's [Zakuro](https://github.com/fearkov/zakuro) (MIT). BananaOS also comes with [PokeDaisy](https://gitlab.com/pokedaisy/pokedaisy) by the PokeDaisy team (pokedaisy.com, GPL-3.0). Peel 3DS is a pre-release 3DS emulator by Noctil Patchworks, available from the Store.
- The menu is ROCKNIXDS Pixel, from [ROCKNIXDS](https://github.com/Bananalinux/ROCKNIXDS), where BananaOS started. Banana's mark is the bunch of BananaUI, redrawn as pixel art.
- The RG DS's kernel support, device trees and drivers come from [ROCKNIX](https://rocknix.org). DS emulation is DraStic by Exophase (through [SuperDrastic](https://github.com/Bananalinux/SuperDrastic)) and [melonDS](https://melonds.kuribo64.net/)'s core (BananaDS).
- [Retro Game Corps](https://www.youtube.com/@RetroGameCorps), [forthenext](https://www.youtube.com/@forthenext) and [Trenton Faykus](https://www.youtube.com/@trentonfaykus) for showing BananaOS to a lot of people, and GammaOS for all the inspiration.

### Development and AI

Much of the code, tests and documentation was developed with Claude as a coding assistant. The maintainer directs, reviews and tests the work on real hardware. Bug reports and contributions are welcome.

### Licenses

BananaOS is MIT licensed ([LICENSE](LICENSE)); bundled components keep their own licenses, listed in [THIRD_PARTY.md](THIRD_PARTY.md). BananaOS contains no games, ROMs or BIOS files.

<p align="center"><a href="https://discord.gg/3wf73cK2Qq"><b>Questions, reports, setups: join the Discord</b></a></p>
