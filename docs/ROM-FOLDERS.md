# Optional ROM folders

Organize a large library without changing the flat ROM catalogue or the launch/save paths.

- Give a directory a leading underscore to turn it into a browsable folder; e.g. `roms/nes/_Action` appears as **Action**. Only the first underscore is hidden.
- Open it with A or touch and return to its parent with B (including an empty folder).
- Put a PNG with exactly the directory's name inside the directory: `_Action/_Action.png` or `_Action/_Action.PNG`. ASCII case is ignored in the icon lookup. Without a PNG, the standard folder artwork is used.
- Marked folders can contain other marked folders. Ordinary directories still follow the system's usual flat/recursive rules, so existing library organization is unchanged.
- This is a navigation entry, not a ROM. The folder and its matching PNG are excluded from the game count, Favorites, Recently played, Search, launch, and game options.
- Real ROMs keep their original paths, titles, sort order, statistics, Favorites and Search behavior. A game opened by its path or resumed returns to the correct folder.

Example:

```
roms/nes/
  Loose.nes                 # an ordinary ROM in the root list
  _Action/
    _Action.PNG             # custom folder artwork (not a game)
    First.nes               # real game
    Second.nes
    _Classics/
      _Classics.png
      Classic.nes
  Regions/
    Game.nes                # shown directly on the NES list
```

The leading underscore is a convention for opt-in behavior, not a requirement for the underlying architecture. Maintainers could instead use a different marker or a designated icon/art directory. For a selective rollout a per-system policy could opt in only chosen platforms; these alternatives are not implemented by this patch. Built-in app/absolute-path shelves keep their previous scan behavior.
