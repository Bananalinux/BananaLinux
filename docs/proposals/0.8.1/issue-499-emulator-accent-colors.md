# Draft proposal for #499 — Follow BananaOS accent colours in BananaDS and BananaFront

## Status

Proposal only. This draft PR contains no production code, pin bump, or external-repo change. It records the verified root cause in the pinned emulator sources and a coordinated fix plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #499 (tracking reference only; do not auto-close from this proposal)

## Root cause

BananaOS pins BananaDS (`BANANADS_VERSION = b735f96b3acf8bfaba12004c7a7d53a3e95d5355` in `buildroot/package/bananads/bananads.mk`) and BananaFront (`BANANAFRONT_VERSION = 1e087ab262b0eacf093eb20a7061b620ce7d7e43` in `buildroot/package/bananafront/bananafront.mk`).

At those pins:

- `bananads/src/menu.c` hardcodes `C_BLUE 0xf0b429` for selected tiles/rows and `C_CYAN 0xffe68a` for accent text/bars; overlay/menu paths such as `ov_draw_level` and fixed `C_ONSEL`/`0xc9921f` shades also bypass the BananaOS theme.
- `bananafront/src/menu.c` likewise hardcodes `C_BLUE 0xf0b429` and `C_CYAN 0xffe68a`, and its menu/overlay/volume-pill colors are fixed.
- Neither emulator reads BananaOS `settings.conf` theme/accent settings (`theme`, named `accent`, `accent_text`, and user-theme accent base/light). Consequently DS/GBA in-game menus and the volume/brightness overlay stay yellow regardless of Settings/theme choice.

This is a verified external-component integration bug; the fix spans the two pinned emulator repositories plus BananaOS pin bumps.

## Affected files

- External repo `Bananalinux/SuperDrastic`, subdirectory `bananads/`: `menu.c`, shared theme/accent helper, menu/overlay/volume-pill drawing code, tests/Makefile.
- External repo `Bananalinux/BananaFront`: `menu.c`, shared accent helper, menu/overlay/volume-pill drawing code, tests/Makefile.
- `buildroot/package/bananads/bananads.mk` — bump `BANANADS_VERSION` to the merged commit SHA after emulator fixes; keep `BANANADS_MELONDS_VERSION` unchanged.
- `buildroot/package/bananafront/bananafront.mk` — bump `BANANAFRONT_VERSION` to the merged commit SHA.
- Any shared palette documentation or test fixture in this tree; do not duplicate theme parsing logic inconsistently across emulators.

## Implementation plan

1. Coordinate with the reporter/maintainers of the external repositories; the reporter (KClough) opened Bananalinux/SuperDrastic#41 (BananaDS) and Bananalinux/BananaFront#5 on Dec 11, both open and linked from #499. Review those rather than starting again.
2. In each emulator, add a small startup accent/theme loader reading `/data/banana/settings.conf` using the same path/keys as banana-ui: `theme`, named `accent`, `accent_text`, and user-theme `accent` base/light. Preserve the current yellow defaults when the file is absent or keys are invalid.
3. Port the relevant banana-ui theme color resolution (`applyTheme` in `ui/src/theme.cpp`; `setAccent`, `inkOn` and `subInkOn` in the imported `ui/rnds/RndsUI.cpp`) so text contrast on accent backgrounds matches the launcher for light/dark and custom themes.
4. Replace hardcoded `C_BLUE`, `C_CYAN`, fixed `C_ONSEL`, and `0xc9921f` uses in menu pages (Save/Load/Quick settings selections/bars/accent text), `ov_draw_level`, volume/brightness pills, and popup accents with runtime theme colors. Leave semantic colors (danger/red, toast/status) unchanged.
5. Add deterministic tests in the emulator repos covering named accents, custom user theme base/light, `accent_text` auto contrast, and yellow fallback when settings are absent. Merge upstream changes in the emulator repos first.
6. In BananaOS, bump the two version pins to the merged SHAs (note: BananaFront's current pin `1e087ab` is on its `feat/c64-zxspectrum` branch, not main, so a bump to a main-based fix must keep that work), build both packages, and verify the pinned sources contain no accidental unrelated changes. Do not include a production patch to the external repos in this proposal PR.

## Regression tests

- SuperDrastic `bananads/tests/menu_accent_test.c` and BananaFront `tests/test_menu_accent.c` (or equivalent existing test targets) pass for all named/custom/fallback cases and contrast combinations.
- BananaOS package builds succeed for both bumped pins; existing emulator launch and launcher tests pass.
- Static check confirms no remaining hardcoded legacy accent constants in the menu/overlay paths covered by the issue (except semantic colors/default constants used for fallback).
- No change to `BANANADS_MELONDS_VERSION` or unrelated package pins.

## Hardware acceptance criteria

Requires RG DS and/or RG DS Plus hardware (prefer both if available):

- In a DS game with BananaDS (set `nds_emulator = bananads`; the default is `superdrastic`), open the in-game menu (selected tile/rows, accent bars, Quick settings, save/load pages) and the volume/brightness overlay: colors match the current BananaOS accent/theme.
- In BananaFront pages and in GBA volume/brightness pills/overlays: colors use the same accent source.
- Test default yellow, at least one named accent (for example Blue), and a custom user theme with light and dark base; check text contrast is readable on both panels and both emulators.
- Restart the emulator after changing Settings to confirm the new theme is read without stale cached colors; remove/rename `settings.conf` to confirm fallback defaults.

## Risks and dependencies

- Requires coordinated PRs in two external repositories before the BananaOS pin bump; this draft does not implement them.
- Keep theme parsing minimal and shared per emulator; avoid coupling emulators to banana-ui internals or shipping a second divergent color table.
- Verify volume pills drawn in both emulators use the same color source and that invalid/missing settings do not make UI unusable.
- Open PRs cover this issue in the emulator repos: Bananalinux/SuperDrastic#41 and Bananalinux/BananaFront#5. No BananaLinux PR bumps the pins yet.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: the reporter's fixes exist as open PRs (SuperDrastic#41, BananaFront#5); three of the four colour functions are in imported `ui/rnds/RndsUI.cpp`, not `theme.cpp`; the BananaFront pin is on a feature branch; the DS check needs `nds_emulator = bananads`. Claims about the emulators' own code could not be checked from this repository.
