<p align="center">
  <img src="docs/img/readme/banner.png" width="100%" alt="BananaOS on an RG DS Plus, showing play statistics above the system library">
</p>

# BananaOS

Lightweight Linux for the Anbernic RG DS and RG DS Plus.

A pixel-art menu, two DS emulators and a system built around your handheld's two screens and lid. Add your games, choose an emulator and start playing.

<p align="center">
  <a href="https://bananaos-cfw.dev">Website</a> ·
  <a href="https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.3">Download</a> ·
  <a href="#get-it">Install</a> ·
  <a href="#new-in-0-8-3">What's new</a> ·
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

> [!WARNING]
> **0.8.3.** Back up your saves, then read [its notes](docs/0.8.3.md): which handhelds it was tried on, how to install, update and go back, and the known issues. If something goes wrong, [docs/FIRST-BOOT.md](docs/FIRST-BOOT.md) explains which logs to include in a report.

<a id="what-it-is"></a>
<img src="docs/img/readme/h-what.png" width="100%" alt="">

## What it is

BananaOS is a complete Linux system built specifically for the RG DS and RG DS Plus. It uses Buildroot, a Linux kernel with [ROCKNIX](https://rocknix.org) hardware support, BusyBox init and a dedicated interface for both screens. The system image is read-only; games, saves and settings live on a separate exFAT partition.

It starts directly in the menu, releases display, input and audio resources when launching a game, and pauses play when you close the lid. Updates come over Wi-Fi and install to a second system slot, so the previous version remains one restart away; a new version that doesn't reach the menu within two minutes goes back by itself. The menu speaks English, Simplified Chinese (简体中文, translated by Majirefy), Russian (Русский, translated by Vladislav (LVD) and Ruslan (Nestrahoff)), Italian (Italiano, translated by Olympicus), Finnish (Suomi, translated by HANHITSI), Spanish (Español, translated by Pixelado Dev), Brazilian Portuguese (Português (Brasil), translated by marlupatrocinio), Traditional Chinese (繁體中文, translated by Majirefy and Zhimiao) and German (Deutsch, translated by POTTomy).

<p align="center">
  <img src="docs/img/readme/stats.png" width="100%" alt="9.8 s from the power button to the menu, BananaDS 12.6% faster, 14 built-in layout themes, 2 DS emulators">
</p>
<p align="center"><sub>The two speeds are 0.5.0's, not measured again since. 9.8 s from the power button to the menu (12.0 s in 0.4.2), timed with a stopwatch by a QA tester (which handheld was not recorded); BananaDS's fast-forward throughput at 2x on an RG DS Plus, average of 9 games, against 0.4.2. From the kernel starting to the menu, 0.4.2 measured 3.9 s on the RG DS and 5.9 s on the RG DS Plus.</sub></p>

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

<a id="new-in-0-8-3"></a>
<img src="docs/img/readme/h-new.png" width="100%" alt="">

## New in 0.8.3

The full list, and how to install, update and go back: [the 0.8.3 notes](docs/0.8.3.md).

- **EasyPSP and EasyCast are built in** on the RG DS and RG DS Plus; PokeDaisy now comes from the Store.
- **More memory for games:** the menu gives back what its pictures used when a game starts.
- **The Store survives a bad connection:** it keeps the last known list, versions and updates, and says **Unknown** when it never could check. **START** checks again.
- **Sleep, charging and shutdown fixes**, and a power cut no longer leaves a half-written file.
- **Game & Watch** takes the buttons again, and file sharing runs at full Wi-Fi speed.

<a id="new-in-0-8-1"></a>

## New in 0.8.1

The full list: the [0.8.1 notes](docs/0.8.1.md).

- **New cards survive Windows:** Windows could rewrite a card's partition table and leave it unable to start ([#582](https://github.com/Bananalinux/BananaLinux/issues/582)). Cards written with 0.8.1 or newer images are laid out so that it can't.

> [!IMPORTANT]
> **An update doesn't repair an older card.** Don't write the full card images from 0.8.0 or before. If your card was first written with one, keep it away from Windows and refuse its offers to repair or format it, or start over with the newest image on another card and copy your files back.

<a id="new-in-0-8-0"></a>

## New in 0.8.0

The full list: the [0.8.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.0).

- **31 new systems,** from Master System, Mega CD and PC Engine to Neo Geo Pocket, WonderSwan, Atari, DOS and Amstrad CPC, with many more RetroArch cores to choose from. [The full table](#and-the-rest).
- **PSP and Dreamcast** have shelves of their own.
- **Arcade in one tile:** Arcade, Neo Geo and CPS-1/2/3 share one on the home row (Settings › Look & sound › Arcade systems puts them back).
- **A game that can't start says why** on the screen.

<a id="new-in-0-7-0"></a>

## New in 0.7.0

The full list: the [0.7.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.7.0).

- **PSP** through PPSSPP, and **Arcade, Neo Geo and CPS-1/2/3** through FinalBurn Neo.
- **Settings per system and per game:** emulator, screen, shader, border, picture size, colours and buttons.
- **Parental controls:** a PIN and an optional daily play time.
- **RomM saves** kept in step before and after a game, both kept when they changed on two devices ([how](#saves-and-a-home-server)), and file sharing over SFTP as well.
- **A new version is on trial:** when it doesn't reach the menu, the handheld goes back to the one before. [What that can and can't save](docs/BOOT-GUARD.md).
- **Glass and Plaza themes,** the **Randomizer**, and the menu in **Traditional Chinese** and **Brazilian Portuguese**.

<details>
<summary><b>Older releases: 0.6.0 to 0.5.0</b></summary>

<a id="new-in-0-6-0"></a>

## New in 0.6.0

The full list: the [0.6.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.6.0). Over Wi-Fi only: there is no new card image.

**0.6.0.1** (over Wi-Fi): Update keeps finding new versions when BananaOS's GitHub home moves to the Bananalinux organization. Install it before the move; 0.6.0 and older stop finding updates there.

- **No more silent speakers on the RG DS Plus:** the amplifiers start when the sound does, so a game started after the menu sat idle has sound on both speakers (#272 by VektorKnight).
- **Nintendo 3DS:** put `.3ds`, `.cci`, `.cxi`, `.3dsx` or `.zcci` games in `roms/3ds` and install Peel 3DS from the Store. The same shelf runs [Pocket Native](https://github.com/whovian64/pocket-native) games, rebuilt from your own dumps right on the handheld with its app from the Store, or on a PC with its kit (copy the kit's "Pocket Native" folder into `roms/3ds`). Open `.cia` installers in Peel itself.
- **Commodore 64 at full speed** on the RG DS Plus, the panel at the C64's 50 Hz in BananaFront, and the on-screen keyboard types into C64 and ZX Spectrum games there.
- **Box art per screen:** pick the top and bottom screens' covers (libretro, TwilightBoxart or IGDB) for all games, a system or one game.
- **New in the Store:** Pixelado Party (Pixelado Dev), Banana Kana (Parzival3971), EasyCast and EasyPSP (artmanul7), PokeDaisy and Pocket Native.
- **Fixes from your reports:** CJK game names in the pause menus, PortMaster's phantom stick on the Plus, separate Swap A/B and Swap X/Y, play time without lid-closed time and optionally without apps, touch after a screen swap in SuperDrastic, PortMaster ports that wouldn't start, and .7z DS and N64 games.
- **Translations:** Chinese updated by Majirefy, Spanish updated by Pixelado Dev.

<a id="new-in-0-5-3-6"></a>

## New in 0.5.3.6

The full list: the [0.5.3.6 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.5.3.6). It brings together the 0.5.3.5 and 0.5.3.6 builds the beta testers ran first. Over Wi-Fi only: there is no new card image.

- **Your voice reaches DS games:** BananaDS turns the quiet microphone up before its noise gate, so Nintendogs hears its name. Programs that record one channel get the mic's own channel.
- **RetroAchievements list:** X on a game › Achievements, or All achievements in the in-game panel, with badges and the ones you have earned.
- **Integer scaling:** sharp pixels at a whole multiple of the game's size (Settings › Other systems › Picture & sound). BananaFront also keeps the Picture size you pick for each system.
- **No more dimming mid-game:** the menu knows a game is running and no longer dims or sleeps the handheld during it.
- **A full audit of the system, with more than 30 fixes:** two Banana cards in the handheld, Check for updates, lid and sleep, GBA saves from the Save Mover, Delete game with its saves, damaged zips and ROMs, Wi-Fi rescans, Bshare and Activity.
- **Also:** Menu sounds Off silences both DS emulators' menus, 3D resolution lists 1x to 4x in order, games with the same name show their file names, a machine ID per handheld, the VPN module (tun) for Tailscale, and **Banana Player** by tonywei92 in the App Store.

<a id="new-in-0-5-3-4"></a>

## New in 0.5.3.4

The full list: the [0.5.3.4 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.5.3.4). It brings together the 0.5.3 builds the beta testers ran first. Over Wi-Fi only: there is no new card image.

> [!IMPORTANT]
> **Poketool and PortMaster now come from the App Store.** They are no longer built in: install them from the Store, and your bank and your ports stay on the card.

- **Three new languages:** Spanish (Español) by Pixelado Dev, Italian (Italiano) by Olympicus and Finnish (Suomi) by HANHITSI. Thank you! The language is picked from a list (Settings › System › Language), and the Pokémon companions read the Spanish releases.
- **GBA Pokémon companion:** the DS companion's pages (Battle, Party, Team, Here, Map, Guide, Pokédex, journey log) for Ruby, Sapphire, Emerald, FireRed, LeafGreen and the hacks Glazed, Gaia, Heart & Soul, Lazarus, Seaglass, SoulGold and Unbound, with a Nuzlocke-style **Challenge mode**: Settings › Other systems › Second screen.
- **Speaker EQ:** a tuned profile for the RG DS Plus speakers, seven sliders, or your own Equalizer APO profile (Settings › Look & sound). Speakers only.
- **Game & Watch** on both screens, through MAME, and **Commodore 64** and **ZX Spectrum** (basic support).
- **Activity** on the home row: play time, a timeline and trends, and what to play next.
- **Clearer Settings:** one plain sentence per row, and a line under each choice saying what it does.
- **BananaDS:** black caves and washed-out fog fixed (Black 2's Chargestone Cave), a per-game **DS CPU speed** up to 2133 MHz, no crackle when fast-forward ends.
- **Safer saves and updates:** RetroArch and BananaFront saves move to one folder (`/data/saves`, old copies kept in `banana/saves-legacy`), a full card no longer cuts saves short, and a cut-off update can't leave the handheld unable to start. Plus sleep, lid and Bluetooth fixes.
- **App Store:** GBA DS by kyannon, dual-screen GBA.

<a id="new-in-0-5-2-2"></a>

## New in 0.5.2.2

The full list: the [0.5.2.2 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.5.2.2). It brings together 0.5.1 and 0.5.2, which went to the closed beta first. Over Wi-Fi only: there is no new card image.

> [!IMPORTANT]
> **Shut down and Restart have moved.** They are no longer in Settings › System. Press **START** on the home screen, then **Y** for **Power**: Sleep, Restart and Shut down (press A twice). Holding the power button for 2 seconds still shuts down from anywhere.

- **BananaFront, BananaOS's own player:** Game Boy, Game Boy Color, GBA, Mega Drive, NES, SNES and PICO-8 start in it instead of RetroArch, with up to half the CPU work (Game Boy Color −50%, GBA −40%, Mega Drive −33% on an RG DS). Same saves, states and hotkeys; RetroArch is one setting away (Settings › Other systems › Frontend).
- **New cores:** [BananaNES](https://github.com/Bananalinux/BananaNES) (about twice as fast, now the NES default), [BananaGBA](https://github.com/Bananalinux/BananaGBA) and [BananaSNES](https://github.com/Bananalinux/BananaSNES).
- **DS Pokémon companion (alpha)** for all nine main-series DS games, Diamond to White 2: battle help with catch chances and IVs, party, team score, the area's wild Pokémon, a guide, a Dex with the game's own sprites and a journey log, behind an icon on the touch screen. BananaDS only, off by default: Settings › Nintendo DS › BananaDS › NDS Pokémon companion (alpha).
- **Russian (Русский),** translated by Vladislav (LVD) and Ruslan (Nestrahoff). Thank you both!
- **Buttons pages:** choose what L2, R2, L3 and R3 do. New DS defaults: L2 swaps the screens, F + R saves, F + L loads.
- **A tidier Settings:** a page per emulator, and subpages such as System › Updates and Network › Bluetooth.
- **BananaDS:** faster at 3x and 4x, and a per-game "Fast, DSi CPU" timing (Pokémon HeartGold: Origin at 60 fps).
- **Files and sharing:** games from a NAS or a computer (SMB, SFTP, FTP), archives unpacked on the handheld, and Bshare for LocalSend in the App Store.

<a id="new-in-0-5-0"></a>

## New in 0.5.0

The full list, with every fix: the [0.5.0 release notes](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.5.0).

**Nintendo DS**

- **BananaDS is 12.6% faster and runs 5 °C cooler.** A full-speed game needs about a quarter less CPU (HeartGold: Origin, ~126% → ~94% of a core). Numbers per game: [docs/PERFORMANCE-0.5.0.md](docs/PERFORMANCE-0.5.0.md).
- **3x and 4x resolution (experimental)** in BananaDS: Settings › Nintendo DS › Resolution, or per game. 4x is the RG DS Plus's native screen size; Mario Kart DS's demo races at 55–59 fps. Heavy 3D games heat the handheld at 4x; 2x stays the default.
- **Low latency, fixed (experimental):** in BananaDS a press shows about two refreshes sooner (17–23 ms from a frame's start to the screen, against 48–60 ms), now without the pitch dip and with far fewer skipped frames. SuperDrastic's low latency no longer stutters on the RG DS.
- **F + SELECT swaps the two screens** (touch follows), kept per game. **Save slots show both screens**, and the redesigned **pause menu** has save/load with pictures, quick settings, hotkeys and Restart.
- **DS cartridges** on the home row, with box art or the game's own icon, and **Power off after sleeping**: asleep on the battery for a while, the game saves itself and the handheld turns off; press power and you are back in the game.

**Bluetooth**

- **Headphones and speakers** with aptX, aptX HD, LDAC and FastStream (Low latency or Best quality), and **controllers** in the menu and the emulators. Wi-Fi keeps working while Bluetooth plays.

**Updates and your library**

- **Updates over Wi-Fi** (Settings › System › Update), checked, downloaded and verified on the handheld.
- **Home server sync** with BananaOS's own **Romhost** or with **RomM**: games, box art and saves kept in step with a server on your network. A conflict keeps both saves.
- **Delete a game** from its page; its saves stay on the card.

**Companions on the second screen**

- **Pokémon companion**, redesigned for the whole bottom screen (inspired by [PokeDaisy](https://github.com/lidor30/pokedaisy) by Lidor Itzhari): party, summary, battles with types and move effectiveness, Map, Bag, Dex and Guide. Ruby, Sapphire, Emerald, FireRed, LeafGreen and Pokémon Unbound.
- **Game companions for the Game Boy Advance** (off by default): status, items, bosses, map and progress for 500+ games. Some are still unverified: tell us when a number is wrong.

**Look and feel**

- **Ten layout themes, built in:** a theme file can now draw the whole menu, and [ten come with the system](#themes), made with the Banana Theme Studio. Pick one in Settings › Look & sound › Theme. The theme engine got 2–4x faster on the RG DS without changing a pixel.
- **A new first boot:** an arrival animation, then a step-by-step setup (language, Wi-Fi with a connection test, time zone, the DS's name, RetroAchievements, box art). Run it again from Settings › System › First-time setup.
- **Credits** (Settings › System › Credits), and the UX team's review: brightness kept across restarts, box art in a fixed frame, accent colours, L/R page jumps, stick navigation, a Power menu, Shown systems and a Hotkeys page.

**Other systems and speed**

- **N64, much faster:** rendered at the N64's native resolution, Banjo-Kazooie run unthrottled went from 64 to 126 frames a second on the RG DS Plus, and Bomberman 64 from 70% to 99% speed on the RG DS. **PlayStation:** no more stutter or crackle (Silent Hill on the RG DS Plus: 20–41 late frames and 3–6 sound dropouts per 30 s → 0). **GBA** games with RetroAchievements start in a quarter of a second instead of up to 26 s. An emulator choice per system and a screen border.
- **Boot** 12.0 s → 9.8 s from the power button to the menu (a QA tester's stopwatch; handheld not recorded); **deep sleep** works again where it got stuck in a lighter sleep.
- **Simplified Chinese (简体中文):** Majirefy's 0.5.0 translation, 610 new lines and 344 revised ones. Thank you, Majirefy! RetroArch's own menu and messages now follow the language too.

</details>

<a id="get-it"></a>
<img src="docs/img/readme/h-install.png" width="100%" alt="">

## Get it

### New installation

<p align="center">
  <a href="https://github.com/jesussaves-dev/banana-linux-flasher"><img src="docs/img/readme/flasher.png" width="100%" alt="BananaLinux Flasher by jesussaves-ai, the easy way onto a card: its window (choose your handheld, select the target drive, wipe and flash) next to a microSD card with the bunch on its label. 1, pick your handheld. 2, pick the microSD card. 3, Download and Flash. The newest release, SHA-256 checked, written straight to the card. Windows .exe, Linux, macOS. Get the flasher"></a>
</p>

Flashing erases the selected card. Back up anything on it you want to keep, and check the selected drive before you start.

The easiest route is the [BananaLinux Flasher](https://github.com/jesussaves-dev/banana-linux-flasher) by jesussaves-ai: choose your handheld, choose your microSD card, then download and flash. It fetches the newest BananaOS image, checks it against the release's SHA-256 and refuses your computer's own disks.

- Windows: download `BananaLinuxFlasher.exe` from [its releases](https://github.com/jesussaves-dev/banana-linux-flasher/releases/latest) and open it; it asks for permission when it writes the card. It is an unsigned community build, so SmartScreen may ask: compare it with the release's `SHA256SUMS`, then More info > Run anyway. Its author says version 3 hasn't been tried with a real card on Windows yet.
- Linux: download the `.AppImage` from the same page, make it executable and open it (64-bit, glibc 2.39 or newer, such as Ubuntu 24.04).
- macOS: there is no version 3 for it yet; run the older Python version from source, as its page explains.

Or flash by hand: download the image for your handheld from the [0.8.3 release](https://github.com/Bananalinux/BananaLinux/releases/tag/v0.8.3) and open it in [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (Choose OS > Use custom image) without unzipping it. Avoid balenaEtcher: several people have found it writes the card incorrectly, and the handheld then fails to boot.

| Handheld | Image | Update package |
|---|---|---|
| RG DS Plus | [banana-rgds-plus.img.gz](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.3/banana-rgds-plus.img.gz) | [banana-rgds-plus-0.8.3.update.tar](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.3/banana-rgds-plus-0.8.3.update.tar) |
| RG DS | [banana-rgds.img.gz](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.3/banana-rgds.img.gz) | [banana-rgds-0.8.3.update.tar](https://github.com/Bananalinux/BananaLinux/releases/download/v0.8.3/banana-rgds-0.8.3.update.tar) |

Insert the card and power on. The first boot prepares your data partition, plays its arrival animation, then guides you through setup step by step: language, Wi-Fi with a connection test, time zone, your DS's name, a RetroAchievements account and box art. START skips a step and B goes back one. To add games, open the `BANANA` drive on your computer and copy them into `roms/nds`, `roms/gba` and the other system folders, or copy them over Wi-Fi. `banana/README.txt` on the card lists the folders.

<a id="update"></a>
### Update an existing installation

**Back up your saves first.** An update keeps games, saves and settings, but both systems on the card share them.

- **Over Wi-Fi:** Settings › System › Updates › Update checks the releases, downloads the package for your handheld and checks it before it installs.
- **From the card:** copy the update package for your handheld (the table above) to `banana/updates` on the card and pick it on the same page. If it says the package is damaged, download it again and compare its SHA-256 with the release's `SHA256SUMS-<handheld>.txt`.
- **Going back:** Settings › System › Updates › Previous version. A new version that doesn't reach the menu within two minutes goes back by itself; [docs/BOOT-GUARD.md](docs/BOOT-GUARD.md) says what that can't catch.
- **From 0.6.0.1,** the first update has no automatic way back, as 0.6.0.1's updater doesn't know about it yet. Previous version still works. To have it, update to 0.7.0 first.
- **From 0.6.0 or before,** the handheld no longer finds new versions by itself: they look at BananaOS's old address. Copy the package to the card instead.
- **A card first written with 0.8.0 or before** keeps its old partition table, which an update doesn't repair: see [0.8.1](#new-in-0-8-1).

### Move your saves

Coming from GammaOS or ROCKNIX? The [Save Mover](https://bananalinux.github.io/BananaLinux/save-mover/) backs up your saves, converts them and places them in the card's folders, all in your browser. A ROCKNIX `.dsv` next to a game is used as its save the first time.

Where they are on the card: since 0.5.3 every system RetroArch and BananaFront run (PlayStation and N64 too) keeps its saves in `saves/` itself, one folder for all, so Home server sync finds them; only the Game Boy Advance's are in `saves/gba` (one save for gpSP and mGBA) and the DS's in `saves/nds` (BananaDS) and `drastic/backup` (DraStic). Older per-core folders were moved there once, a copy kept in `banana/saves-legacy`.

<a id="a-tour"></a>
<img src="docs/img/readme/h-tour.png" width="100%" alt="">

## A tour

A look around BananaOS, captured on an RG DS Plus running 0.4.2, so some pages look a little different now. For the layout themes, see [Themes](#themes).

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/img/readme/shot-home.png" alt="Home: the Nintendo DS on the system shelf (bottom), its 8 games, 7 played and 8h 15m on the top panel with the last game played"><br><sub>Home: your systems, recent games and play stats.</sub></td>
    <td align="center" width="33%"><img src="docs/img/readme/shot-library.png" alt="The DS library: Pokémon Black Version 2's box art, genre and year, 45 plays, 1h 47m and 6 of 187 achievements on the top panel; the games as cartridges on the bottom"><br><sub>Library: box art, play time and achievement progress.</sub></td>
    <td align="center" width="33%"><img src="docs/img/readme/shot-options.png" alt="A game's options: Emulator BananaDS, Shader, Threaded 3D, Microphone and Name, with the selected row explained on the top panel"><br><sub>Per-game options: choose an emulator and settings for each game.</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/readme/shot-game.png" alt="Mario Kart DS's title screen across both panels"><br><sub>In play: one DS screen on each display.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-game-menu.png" alt="BananaDS's in-game menu: Resume, Save, Load, Quick settings, Restart game and Quit game as tiles on the bottom panel; the game's session, last save and achievements on the top"><br><sub>In-game menu: save, load and adjust quick settings.</sub></td>
    <td align="center"><img src="docs/img/readme/shot-store.png" alt="The App Store: eReaderDS with an update from 1.27.3 to 1.27.4 and its notes on the top panel; the Apps tab with eReaderDS and Bank & Trade on the bottom"><br><sub>App Store: install and update apps from the menu.</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/readme/shot-settings.png" alt="Settings: six groups as tiles (Look & sound, Sleep & power, Nintendo DS, Other systems, Network, System); the selected group's contents on the top panel"><br><sub>Settings: six groups, with help on the top screen.</sub></td>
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

Both put each DS screen on its own display and include an in-game menu for save states, shaders and quick settings. Choose a default in Settings > Nintendo DS, or press X in the library to choose one for a game.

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

<a id="and-the-rest"></a>
<img src="docs/img/readme/h-systems.png" width="100%" alt="">

## More systems, apps and ports

- Other systems: Game Boy, Game Boy Color, GBA, Mega Drive, NES, SNES and PICO-8 in BananaFront, BananaOS's own player; Commodore 64 and ZX Spectrum through it too, with a touch keyboard on the second screen (or F + B over the game); PlayStation and N64 in RetroArch; each on one screen. The other screen holds touch tiles for save, load, menu, fast-forward and quit, or a game companion. Shaders and a screen border are included (Settings > Other systems), and each system can use its own emulator. R2 fast-forwards in the 2D systems' games, and Settings › Other systems › Buttons gives L2, R2, L3 and R3 other jobs.
- Companions on the second screen: the Pokémon companion for Ruby, Sapphire, Emerald, FireRed, LeafGreen and the hacks Glazed, Gaia, Heart & Soul, Lazarus, Seaglass, SoulGold and Unbound (with a Nuzlocke-style Challenge mode), game companions for 500+ GBA games (off by default), and the DS Pokémon companion (alpha) for Diamond, Pearl, Platinum, HeartGold, SoulSilver, Black, White, Black 2 and White 2 in BananaDS (off by default). More in [docs/COMPANIONS.md](docs/COMPANIONS.md).
- Game & Watch on both screens, in MAME: the MAME ROM zips and artwork zips as you download them (`roms/gameandwatch` and `roms/gameandwatch/artwork`), Multi Screen games one screen a panel, the unit's artwork around the LCD. Names and covers fill in by themselves (the covers drawn from your artwork). F opens MAME's menu, L2 swaps the panels, F + L2 takes a screenshot. RetroArch's `.mgw` games work from the same folder.
- Ports and PICO-8: PortMaster (from the App Store) with its ports, as on ROCKNIX; PICO-8 through fake-08, or the official PICO-8 when it is on the card.
- App Store: about thirty apps and games, most of them made by the community, installed and updated from the menu. Among them:
  - Games and emulators: PortMaster, PokeDaisy, Peel 3DS, Pocket Native, GBA DS (dual-screen GBA), EasyRPG, ONScripter Yuri, BananOS-PC98, Balatro Native (bring your own game file), Döda Kvarter and Pixelado Party.
  - Video, music and reading: Banana Air (internet TV and radio), Banana Player, CMP, Twinana (Twitch) and, on the RG DS Plus only, eReaderDS, Qmunana, Bilinana and Manganana.
  - Tools: Poketool (a Pokémon bank and save editor), Bshare (LocalSend), Moonlight, RG DS SSH, BananaChat, Banana Kana, and BananaBrowser on the RG DS only.
- Activity: your play time, a timeline and trends, and what to play next, from a tile on the home row.
- Randomizer: one random game from the card on the top screen and start / pick another / close on the bottom one.
- Search and artwork: search names, genres or years across every system (Select; a Chinese name also by the first letters of its pinyin, "sed" for 塞尔达), Recently played and Favorites shelves, box art from libretro or [TwilightBoxart](https://boxart.kirovair.com/), and games on a second SD card on the RG DS Plus.
- Your library on a home server (Settings › Network › Home server): BananaOS's own Romhost syncs games, box art and saves; with RomM, saves sync both ways (by RomM 5.4's save slots, before and after a game; an older RomM's sync after a game, with no slots) and a game comes by Get games, one download each, with its box art. How saves are kept safe: [below](#saves-and-a-home-server).
- Files: copy, move, rename and delete files and folders, and make folders, on the card and the RG DS Plus's second SD card, from a tile on the home screen (it stays open while it copies; Y twice stops). It also gets games from a NAS or a computer over SMB, SFTP or FTP(S): into the folder their type says, or any folder chosen (or made) on either card, or pasted where you want them. A cut download resumes where it stopped, whatever the protocol; zip, 7z and RAR archives are unpacked (multi-volume and password-protected ones as well), and archives already on a card too. Close the lid and the download finishes before the handheld sleeps.
- File sharing: over Wi-Fi the card is `\\<address>\banana` (log in as `banana` / `linux`), and `sftp://<address>` with the same login for FileZilla or a phone's file manager. Copied games show up in the menu.

| System | Core (first is the default; RetroArch 1.22's cores, built for the handhelds' Cortex-A55) |
|---|---|
| GBA | gpSP, mGBA, BananaGBA or VBA-M |
| Game Boy, Game Boy Color | Gambatte, mGBA or Gearboy |
| NES | BananaNES (a FCEUmm fork), FCEUmm, Nestopia UE or Mesen |
| SNES | Snes9x, BananaSNES or Snes9x 2010 |
| Mega Drive | PicoDrive or Genesis Plus GX |
| Atari 800, XL, XE and 5200 | Atari800 |
| TIC-80 | TIC-80 (Lua carts) |
| PICO-8 | fake-08 |
| Arduboy | Ardens |
| Commodore 64 | VICE |
| ZX Spectrum | Fuse |
| PlayStation | PCSX ReARMed, SwanStation or Beetle PSX |
| N64 | Mupen64Plus-Next or ParaLLEl N64 |
| PSP | [EasyPSP](https://github.com/artmanul7/easypsp) by artmanul7 on the RG DS Plus; PPSSPP on the RG DS |
| Dreamcast | [EasyCast](https://github.com/artmanul7/easycast) by artmanul7 (not yet tried on the RG DS) |
| Amstrad CPC | Caprice32 |
| DOS | DOSBox Pure |
| Nintendo 3DS | Peel 3DS (Store) for ROM files, [Pocket Native](https://github.com/whovian64/pocket-native) for games rebuilt from your own dumps, with its app from the Store or on a PC with its kit. Keep its folder intact in `roms/3ds`. |
| Master System, Game Gear, SG-1000 | PicoDrive, Genesis Plus GX or Gearsystem |
| Mega CD, 32X | PicoDrive (Mega CD also Genesis Plus GX) |
| Famicom Disk System | FCEUmm, Nestopia UE or Mesen |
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

### Saves and a home server

With **RomM 5.4 or newer**, each game's save is its ROM's `autosave` slot, shared with the other devices on your RomM (Grout, other handhelds), unless Save slot on the Home server page names another: only devices on the same slot share a save. Which way a save goes is decided by its contents against the version both sides last had, never by the files' dates, so a handheld whose clock is wrong can't send an old save over a new one.

- **A save is never lost to the sync.** Every save it replaces is kept on the card first, in `banana/save-vault`, and nothing on the server is deleted or written over.
- **Changed on both sides:** both are kept and the save is held. You are asked before the game starts (this handheld's, the server's, or later), or you choose on Settings › Network › Home server › Manage saves, which also lists the kept copies, to put back.
- **A save gone or blank on the card** (an emulator reset, a cleared folder) is never sent, and one that had synced before is never refilled by itself: you are asked whether to take the server's. A game that never synced takes the server's save.
- **Around a game,** with Auto sync on (Leaving a game, or And on Wi-Fi; a pairing turns it on when it was off): its save goes to the server as you leave it, and is kept in the vault at once when the server can't be reached. On RomM 5.4 or newer it is also brought up to date before the game starts (Sync before playing, which a pairing turns on as well): up to 20 s, of which about 8 s for Wi-Fi coming up and 5 s for the server's first answer; B plays at once.
- **DS:** DraStic's and BananaDS's saves are kept in step by their contents; when both changed, the emulator you start plays its own and the other is kept in the vault. Only the first time after the update, with nothing yet to compare the contents against, do two that differ go to the newer file, as they did before it, the other kept in the vault. A DraStic `.dsv` from another device is taken as the raw save.
- **Held, not taken:** a save in a format or size this handheld can't use (an N64 standalone emulator's file, a zip, a DS save of no cartridge's size) stays on the server (and in the vault when it could be fetched), and Manage saves says why.
- **Save states,** with RomM, sync only when you switch them on (Settings › Network › Home server › Save states); a state from the server goes to the vault, never in place of yours.
- **Updating from 0.6.0.1 or before,** whose sync kept RomM's saves outside the slots: each game's save moves into the slot at its first sync. One that another handheld had played on since comes down first, and two that can't be told apart are kept on both sides until you choose. The old saves stay on the server as they were.
- **An older RomM** (before 5.4) has no save slots: every save syncs after a game, none before one, a save going up only when the server's copy is the one this handheld last synced, and one changed on both sides kept on both until you choose. And **Romhost** follows the plan of Homeport (the home server app Romhost is part of), which decides its conflicts.

The save sync was tested on PCs and in QEMU against a stand-in for RomM 5.4.1, its behaviour measured on a real one. Grout on a real device and a sync around Power off after sleeping haven't been checked on the handhelds. Back up `saves/`, `states/` and `drastic/` on the card before your first sync with a new server. Nothing on the handheld removes a kept copy; `banana/save-vault` can be cleared by hand.

<a id="themes"></a>
<img src="docs/img/readme/h-themes.png" width="100%" alt="">

## Themes

A theme file can draw the whole menu: where everything is, how it looks and how it moves. Fourteen layout themes come built in, next to Dark, Light, Carts and a few in other colours: pick one in **Settings › Look & sound › Theme** (A opens a gallery with previews). The first ten were made with the **Banana Theme Studio**, the theme editor that runs in your browser.

<p align="center">
  <img src="docs/img/readme/themes.png" width="100%" alt="The first ten layout themes on the home screen: Comic Panel, Coral Reef, Felt Table, Neon Arcade, Oak Bookshelf, Orbital HUD, Paper Notebook, Phosphor Terminal, Swiss Poster and Vinyl Lounge">
</p>
<p align="center"><sub>The first ten, each one's home screen, top over bottom, as the Banana Theme Studio draws it. Glass and Plaza, each dark and light, came in 0.7.0.</sub></p>

- Make your own, or edit one of these: open the [Banana Theme Studio](https://bananalinux.github.io/BananaLinux/theme-studio/). Nothing to install, and nothing you make leaves your computer.
- Put your theme in `banana/themes/` on the card (over file sharing, or with the card in a computer), then pick it in Settings. A file there with the same name as a built-in theme replaces it. Pick **Dark** to go straight back to the normal look.
- The built-in themes can't be deleted: they are part of the read-only system and always stay in the list. The copies in `banana/themes/` are yours to change or delete; a deleted copy only brings back the built-in one of that name.
- The guide: [docs/MAKE-A-THEME.md](docs/MAKE-A-THEME.md). The file format: [docs/THEMES.md](docs/THEMES.md).

<a id="made-for-it"></a>
<img src="docs/img/readme/h-hardware.png" width="100%" alt="">

## Built for two screens and a lid

- Suspend and resume: close the lid and the game pauses, the card is flushed and the handheld sleeps. Open it and the game carries on. Woken in a bag, it goes back to sleep. With Power off after sleeping, a long sleep on the battery saves the game and turns the handheld off; press power and you are back in it.
- Deep sleep is that same sleep, with nothing to switch on: closing the lid, a short press of the power button, **Sleep** in the Power menu (START on the home screen, then Y) and idle minutes in the menu (10 unless changed) all suspend the handheld to RAM (`mem_sleep = deep` in `bananad.conf`, the default). Only if a suspend fails does that one sleep use a lighter kind. On the charger it stays awake with the screens off instead, so the charging light stays on. `banana/logs/sleep.log` on the card has a line for every sleep.
- Sound without setup: the speakers or headphones switch the moment headphones are plugged in, during a game too. Bluetooth headphones and speakers work as well, with aptX, aptX HD, LDAC and FastStream. A speaker EQ (Settings › Look & sound) has a tuned profile for the RG DS Plus speakers.
- Battery care: while asleep it checks the battery and shuts down cleanly before it runs flat. The LEDs work as on ROCKNIX: green, red at 20%, blinking red at 5%, amber while charging.

<details>
<summary>Hardware details</summary>

- Both 640x480 (RG DS) or 1024x768 (RG DS Plus) screens are driven directly, with no compositor.
- The RG DS's screens are retuned from 60.10 Hz to 60.0013 Hz in the device tree; on the RG DS Plus, `banana-panel-tune` reads the real pixel clock on the first boot and retunes both screens to 59.999 Hz.
- No sound server: audio goes to the RG DS Plus's AW88166 amplifiers or the headphones directly; the microphone records from the rk817 at full level.

</details>

<a id="status"></a>
<img src="docs/img/readme/h-status.png" width="100%" alt="">

## Status and known issues

0.8.3 was tried on one RG DS Plus, updated from 0.8.1, back and again, and on one RG DS, from a new card. What was checked, and how, is in [the qualification notes](docs/investigations/2026-12-0.8.3-qualification.md). Known issues:

**Battery, sleep and starting**

- **The battery can read far too high,** 100% at about 41% on one RG DS, so the low-battery warning comes late. What put it right was a sleep of 20 minutes off the charger, then a restart.
- **The first sleep after a start** can take a few seconds longer: something wakes the handheld as it falls asleep, and it tries again by itself.
- **RG DS Plus:** some never start ([#584](https://github.com/Bananalinux/BananaLinux/issues/584)), have a dead touchscreen ([#619](https://github.com/Bananalinux/BananaLinux/issues/619)) or don't charge ([#556](https://github.com/Bananalinux/BananaLinux/issues/556)). The causes aren't known. Wrong colours on the top screen after a cold start ([#594](https://github.com/Bananalinux/BananaLinux/issues/594)) go away after a sleep, and charging asleep can leave a ghost image on the bottom screen ([#369](https://github.com/Bananalinux/BananaLinux/issues/369)).
- **RG DS:** one starts Android instead of BananaOS when it was fully off ([#383](https://github.com/Bananalinux/BananaLinux/issues/383)).
- **Black screens at power-on that depend on the card:** some handhelds start from one microSD card and not from another, or only after the card is taken out and put back ([#267](https://github.com/Bananalinux/BananaLinux/issues/267), [#311](https://github.com/Bananalinux/BananaLinux/issues/311)). Another card (not the one that came with the handheld), written again, has helped.
- **Charging while switched off** works, but no light shows it.

**Games and apps**

- **Large LÖVE ports** (the PortMaster Balatro) can run out of memory. Balatro Native from the Store ran on an RG DS Plus, for under a minute.
- **A port can start with a black bottom screen** ([#654](https://github.com/Bananalinux/BananaLinux/issues/654)): quit and start it again.
- **Peel 3DS with Vulkan** can stop for several seconds early in a game. OpenGL, its default, ran smoothly.
- **RetroArch's Ozone menu** has no icons ([#557](https://github.com/Bananalinux/BananaLinux/issues/557)): use RGUI, the default.
- **Dreamcast** hasn't been tried on the RG DS.
- **Pokémon White 2** can freeze when switching Pokémon in battle in BananaDS ([#169](https://github.com/Bananalinux/BananaLinux/pull/169)); SuperDrastic is not affected.
- **Puzzle Quest** in SuperDrastic starts with its screens swapped ([#333](https://github.com/Bananalinux/BananaLinux/issues/333)).
- **4x resolution** heats the handheld in heavy 3D games; use 2x for long sessions.
- **The DS Pokémon companion is an alpha,** in BananaDS only.
- **DSi games and DSiWare** (.dsi, .cia, also zipped or 7z'd) need the BIOS dumped from your own DSi in BananaDS: put `dsi_bios9.bin` and `dsi_bios7.bin` (64 KB each; a dump's `DSI_bios9.bin` names and a `DSi BIOS` folder inside it work too) in `bios/` on the card. Your DSi's NAND (`dsi_nand.bin`, optional) goes there too; without it BananaDS keeps DSiWare saves on a NAND of its own. Without the BIOS they stop at a white screen. DSi-enhanced DS games (Pokémon Black 2 / White 2) run as DS games.
- **RetroAchievements** shows "Achievement Unlocked: Unsupported Game Version" for a game it doesn't recognise; nothing is unlocked.

**Everything else**

- **File sharing with a password is full access:** whoever signs in can put a program on the card that the handheld runs. Use it on networks you trust.
- **Updates aren't signed.** They are checked against the checksums published with them, over HTTPS.
- **The Speaker EQ's tuned profile** is for the RG DS Plus; the RG DS gets the sliders only.
- **Translations:** lines added since a language's last round show in English, or as a machine draft, until its translator gets to them.
- **One card image for both handhelds** isn't available: each has its own.

Something else? [Report it](https://github.com/Bananalinux/BananaLinux/issues/new/choose), one report for each problem.

What's next: [docs/ROADMAP.md](docs/ROADMAP.md). Every release's notes: [Releases](https://github.com/Bananalinux/BananaLinux/releases).

<a id="build"></a>
<img src="docs/img/readme/h-build.png" width="100%" alt="">

## Build

### Build from source

On Linux (Debian/Ubuntu: `build-essential bc bison flex libssl-dev libelf-dev unzip rsync cpio file wget python3-dev swig libgnutls28-dev`). The latest release is the tag `v0.8.3`:

```sh
make rgds          # output/rgds/images/banana-rgds.img.gz
make rgds-plus     # output/rgds-plus/images/banana-rgds-plus.img.gz
make both          # the RG DS Plus's, then the RG DS's assembled from the same build
```

The first build fetches Buildroot and everything it builds, and takes an hour or more. The whole image boots in QEMU with no handheld (`tools/qemu-boot.sh`, also the CI's `boot` job): the first boot, the menu on two virtual panels, a game started from the library, a shutdown from the settings.

### Work on the menu

No handheld needed:

```sh
make ui            # ui/banana-ui for this computer
make test          # renders the menu from a test library into ui/tests/out
```

[CONTRIBUTING.md](CONTRIBUTING.md) has the packages to install, every test suite and what it needs, and how reports, translations and pull requests get in.

| Path | What |
|---|---|
| `ui/` | `banana-ui`: the KMS host (`src/`), ROCKNIXDS Pixel's engine (`rnds/`), its assets, the headless tests |
| `system/bananad/` | `bananad` (sleep, lid, power button, LEDs, sound routing, volume and brightness, battery guard) and `banana-panel-tune` |
| `system/rootfs/` | init, first boot, `banana-perf`, sleep hooks, the game launchers, default settings |
| `buildroot/` | defconfigs, Banana's packages, the RG DS board (kernel patches, device trees, drivers, U-Boot, image layout) |
| `store/` | the App Store's catalogue |
| `tools/` | the menu engine's import, ROCKNIX's hardware sync, the pixel bunch, the logo, the boot animation, the Banana Theme Studio (`theme-studio/`), this page's pictures (`make-readme-art.py`) |
| `web/` | the website on GitHub Pages: the [Save Mover](https://bananalinux.github.io/BananaLinux/save-mover/), with the [Banana Theme Studio](https://bananalinux.github.io/BananaLinux/theme-studio/) (`tools/theme-studio/`) published next to it |
| `docs/` | [0.8.3.md](docs/0.8.3.md) (this release's notes), [ARCHITECTURE.md](docs/ARCHITECTURE.md), [EMULATORS.md](docs/EMULATORS.md), [FIRST-BOOT.md](docs/FIRST-BOOT.md), [BOOT-GUARD.md](docs/BOOT-GUARD.md), [COMPANIONS.md](docs/COMPANIONS.md), [MAKE-A-THEME.md](docs/MAKE-A-THEME.md), [THEMES.md](docs/THEMES.md), [THEME-EDITOR.md](docs/THEME-EDITOR.md), [PERFORMANCE-0.5.0.md](docs/PERFORMANCE-0.5.0.md), [ROADMAP.md](docs/ROADMAP.md) |

<a id="credits"></a>
<img src="docs/img/readme/h-credits.png" width="100%" alt="">

## Built on community work

The people who make BananaOS (also in Settings › System › Credits):

- **Development:** JorreFog (maintainer) · jesussaves-ai · marlupatrocinio
- **Translation:** Majirefy (简体中文, Simplified Chinese) · Vladislav (LVD) and Ruslan (Nestrahoff) (Русский, Russian) · Olympicus (Italiano, Italian) · HANHITSI (Suomi, Finnish) · Pixelado Dev (Español, Spanish) · marlupatrocinio (Português (Brasil), Brazilian Portuguese) · Majirefy and Zhimiao (繁體中文, Traditional Chinese) · POTTomy (Deutsch, German)
- **QA:** Duncan · Majirefy · Smizzle · nigel777 · v (QA and mod)
- **UI/UX:** Numberjerry

Thanks to:

- Vladislav (LVD) and Ruslan (Nestrahoff) for the Russian (Русский) translation.
- Olympicus for the Italian (Italiano) translation.
- HANHITSI for the Finnish (Suomi) translation.
- Pixelado Dev for the Spanish (Español) translation.
- marlupatrocinio for the Brazilian Portuguese (Português (Brasil)) translation.
- Majirefy and Zhimiao for the Traditional Chinese (繁體中文) translation.
- POTTomy for the German (Deutsch) translation.
- Majirefy for the Simplified Chinese (简体中文) translation. The characters are drawn with [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) (缝合像素字体) by TakWolf. To translate BananaOS into your language, ask for the translation document; `tools/lang-from-docx.py` turns a filled-in one into `ui/assets/lang/<language>.tsv`.
- jesussaves-ai: the [BananaLinux Flasher](https://github.com/jesussaves-dev/banana-linux-flasher), the card writer for Windows and Linux, and in BananaOS the PS1 game panel, the game panel's idle dimming, the microphone routing and the Reset rows.
- casualducko: the zero-copy panel patch for LÖVE apps on both panels (eReaderDS).
- swouapiy: the shutdown animation (the boot animation backwards).
- The Pokémon companion is inspired by [PokeDaisy](https://github.com/lidor30/pokedaisy) by Lidor Itzhari (lidor30), the companion app for Android handhelds with two screens. BananaOS's is its own code, written from the games' documented data.
- 3DS games run in Peel 3DS (Store), and rebuilt from your own dumps in [Pocket Native](https://github.com/whovian64/pocket-native) by whovian64, a fork of fearkov's [Zakuro](https://github.com/fearkov/zakuro) (MIT); the Store also has [PokeDaisy](https://gitlab.com/pokedaisy/pokedaisy) (pokedaisy.com, GPL-3.0).
- The menu is ROCKNIXDS Pixel, from [ROCKNIXDS](https://github.com/Bananalinux/ROCKNIXDS), where BananaOS started. Banana's mark is the bunch of BananaUI, redrawn as pixel art.
- The RG DS's kernel support, device trees and drivers come from [ROCKNIX](https://rocknix.org). DS emulation is DraStic by Exophase (through [SuperDrastic](https://github.com/Bananalinux/SuperDrastic)) and [melonDS](https://melonds.kuribo64.net/)'s core (BananaDS).
- [Retro Game Corps](https://www.youtube.com/@RetroGameCorps), [forthenext](https://www.youtube.com/@forthenext) and [Trenton Faykus](https://www.youtube.com/@trentonfaykus) for showing BananaOS to a lot of people, and GammaOS for all the inspiration.

### Development and AI

Much of the code, tests and documentation was developed with Claude as a coding assistant. The maintainer directs, reviews and tests the work on real hardware. Bug reports and contributions are welcome.

### Licenses

BananaOS is MIT licensed ([LICENSE](LICENSE)); bundled components keep their own licenses, listed in [THIRD_PARTY.md](THIRD_PARTY.md). BananaOS contains no games, ROMs or BIOS files.

<p align="center"><a href="https://discord.gg/3wf73cK2Qq"><b>Questions, reports, setups: join the Discord</b></a></p>
