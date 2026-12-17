# Draft proposal for #553 — Systems can be marked as favorite, including derived collections

## Status

Proposal only. This draft PR contains no production code. It records the verified persistence/UI bug and an implementation/test plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #553 (tracking reference only; do not auto-close from this proposal)

## Root cause

- `ui/src/library.cpp` persists favorite systems in `favorite-systems.txt` (`favSystems`) and provides a toggle used by the library/systems UI path (`favSystems.erase/insert` followed by `saveFavs()`).
- `arrange()`/Favorites filtering is game-oriented, while collection shelves such as Favorites and Recently played (and derived system/collection rows) are treated as toggleable “systems.”
- `ui/src/layout.cpp` exposes the Y Favorite hint uniformly on home/library screens, so the action is offered even for rows that are not real persisted systems.
- As a result, users can favorite synthetic collection IDs; those IDs are written to `favorite-systems.txt`, where they have no meaningful system record, producing confusing or ineffective favorite state (and potentially persistent bad data).

This is a verified persistence/UI-contract bug.

## Affected files

- `ui/src/library.cpp`, `ui/src/library.h` — `favSystems` load/save/sanitize, favorite toggle, `arrange()` filtering.
- `ui/src/layout.cpp` — Y Favorite hint visibility/conditions.
- `ui/src/main.cpp` (or the key/action handler that invokes the favorite toggle) — guard the action through the centralized predicate.
- `ui/tests/` library/favorites persistence tests (or a new headless test) and any existing Favorites/hint UX tests.

## Implementation plan

1. Define a single `canFavoriteSystem(id)` predicate in `library.cpp`/`library.h` that returns true only for actual persisted systems; return false for transient rows, collection shelves, Favorites, Recently played, and other derived collection IDs.
2. Use the predicate in the favorite toggle/action handler **and** when rendering the Y Favorite hint, so the hint is not shown for non-favoritable rows.
3. On load of `favorite-systems.txt`, sanitize `favSystems`: drop/ignore IDs that fail `canFavoriteSystem` and never write them on save. Preserve all valid user system favorites. Decide whether to rewrite the file on change only (atomic write using existing helpers) rather than at every load.
4. Ensure `arrange()`/Favorites filtering still shows favorite games/systems correctly and does not treat derived collections as favoritable entries; define behavior for existing stale collection entries without crashing or hiding valid favorites.
5. Avoid changing localization keys unless the hint-key behavior changes; if a hidden hint is already supported, reuse existing layout mechanics.

## Regression tests

- Add/extend a headless library test that saves a preference file containing a mix of valid system IDs and synthetic collection IDs, loads it, and asserts valid favorites survive while synthetic ones are rejected and removed on save.
- Test toggle cycle: favoriting a real system writes and persists; attempting to favorite a derived shelf does not modify the file; un-favoriting a valid system removes only that entry.
- Test the layout/hint decision for a real system, Favorites, Recently played, and another collection row: hint shown only for the real system and the action is rejected for the others.
- Existing library/favorites sorting tests and `ui/tests/ux.sh` pass; the old code must fail the synthetic-ID persistence assertion.

## Hardware acceptance criteria

Requires RG DS and RG DS Plus hardware (UI/persistence verification):

- On home/library, navigate to a real system row and a derived collection row (Favorites, Recently played, a system collection shelf): the Y Favorite hint is offered only where the action is meaningful, and pressing it on a derived row does nothing.
- Favorite/unfavorite a real system; restart BananaOS and confirm state persists and Favorites filtering/list matches the choice.
- If an old `favorite-systems.txt` contains a collection ID, load it on device: the app starts normally, valid system favorites remain, and the invalid entry is dropped after save/change without corrupting the file.
- Verify on both models/panels that the hint/layout and touch/button actions behave consistently, and no unrelated home-row layout regressions occur.

## Risks and dependencies

- Do not delete valid user favorites during sanitization; keep the change to invented/derived IDs only.
- Confirm the exact IDs used for collections/shelves and whether "all games" or custom shelves are also in scope; include them in the predicate audit and tests.
- No open PR covers this fix.
