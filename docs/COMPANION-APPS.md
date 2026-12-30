# Companion apps

A companion can be a program of its own: installed from the Store, updated by its own releases, no new BananaOS needed.
BananaOS starts it with a game it is for and gives it two things: the game's memory, and a picture on the second screen.
What the app shows is its own affair. The built-in companions (docs/COMPANIONS.md) stay for the games no app takes.

In banana-ui: `ui/src/compapp.{h,cpp}`; an app as small as it gets is `stub()` in `ui/tests/compapp-test.cpp`.

## For the player

An installed app is used for the games it takes, whether the built-in companions are on or off. BananaOS has no setting
for it: turning it off is the app's own affair (a switch on the screen its tile opens, say), and an app that is off
takes no game, which leaves them all to the built-in companions. So does one that doesn't start. Its output is in
`/data/banana/logs/companion-app.log`, for the last game.

## The app's folder

`/data/store/apps/<id>/companion.conf`:

```
api = 1
name = Pokémon Companion
systems = gba nds
run = companion
```

| Key | |
|---|---|
| `api` | the version of this document it was made for: 1. An app made for another isn't used (the log says so) |
| `systems` | BananaOS's system ids (systems.conf) |
| `run` | the program (or a script with a `#!` line), in the folder |
| `name` | for the log |

The Store installs one as any app: with a tile when its catalog entry has a `menu`, opened as other apps are. What a tile
starts has `BANANA_COMPANION_API` in its environment, so an app can tell a BananaOS that starts companions from one that
doesn't.

## Which games

Before a game of those systems starts: `<run> --takes <system> <rom>`, in the app's folder. Exit status 0: the app takes
it. Look at the ROM's header (and the app's
own switch) and no more: the player is waiting. No answer in 1.5 s is a no. The ROM may be a `.zip` or a
`.7z`. The first app (by folder name) that takes the game has it.

## Beside a game

Then `<run>` alone, before the emulator, with this in its environment:

| | |
|---|---|
| `BANANA_COMPANION_API` | 1 |
| `BANANA_COMPANION` | the memory export's file (`ui/src/bcomp.h`, version 1). The app is the consumer: it maps the file and asks |
| `BANANA_COMPANION_OVERLAY` | the overlay's file (`ui/src/bovl.h`, version 1), made at the panel's size. The app is the painter: `bovl_open`, `bovl_painter_start`, then its icon, pictures and touches |
| `BANANA_COMPANION_VIEW` | `panel`: the second screen is the companion's (GBA and others), shown from the start; `overlay`: over a DS game's bottom screen, opened by its icon |
| `BANANA_SYSTEM`, `BANANA_ROM` | the game |
| `BANANA_DATA` | `/data/banana`: the player's settings (settings.conf), and `cache` for what the app keeps |
| `BANANA_THEME` | the theme to draw in, as settings.conf's `theme` (`dark` for a panel kept dark) |

- **`bovl_painter_start` within 2 s**: it says the app is up, and the emulator starts after it. Read the ROM afterwards.
- **Who shows the picture.** `panel`: banana-ui, on the game panel; the app's Menu button asks to close
  (`bovl_request_open(s, 0)`), which shows the panel's own tiles, and their icon in the top-right corner (with the
  app's badge count) opens it again, as the Companion button does. `overlay`: BananaDS, which draws the app's icon too.
  DraStic doesn't: the presenter never comes, so do as little as can be until `presenter_state` is ready.
- **The memory** is there once an emulator attached (`bcomp_attached`): BananaFront and BananaDS do; RetroArch doesn't,
  so banana-ui asks it for the app and answers in its place. Only one request at a time, answered between two frames.
  Not every address is there: look at each `status`.
- **The game comes first**: it shares the processor. Read about four times a second, paint only what changed, sleep
  otherwise.
- **The end**: SIGTERM when the game is over; save and leave. After 2 s it is killed. An app that ends earlier takes
  nothing with it: the panel is its menu, the game goes on.

Changes that would break an app get a new `api`; new variables may come without one.
