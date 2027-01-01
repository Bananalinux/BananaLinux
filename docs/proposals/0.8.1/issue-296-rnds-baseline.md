# Draft proposal for #296 — Residual CJK/Latin baseline alignment in the Rnds rasterizer

## Status

Proposal only. This draft PR contains no production code. It records the verified source-level cause and a testable fix plan. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #296 (tracking reference only; do not auto-close from this proposal)

## Root cause

The text layout and rasterization paths compute different optical centers:

- `ui/rnds/RndsUI.cpp` `baseline()` centers the font's full ascent+descent box.
- `ui/rnds/RndsRaster.cpp` `renderLine()` applies `fbDown` only to fallback `wideChar()` glyphs, and computes that offset from `mWideMid`/`mCap` with integer truncation and whole-multiple fallback sizing.
- As a result, fallback Latin/Greek/sign glyphs inside mixed CJK/Latin runs sit on a different optical center than the primary CJK glyphs. The reporter's screenshots and the maintainer's re-open show a residual offset after earlier alignment work.

This is a verified geometry/metrics bug in the UI rasterizer; it is not a font-rendering or hardware issue.

## Affected files

- `ui/rnds/RndsUI.cpp` — baseline/metrics calculation shared by layout.
- `ui/rnds/RndsRaster.cpp` — fallback glyph sizing, `fbDown` computation, and glyph placement.
- `ui/rnds/` shared metrics code if a common helper is extracted.
- `ui/tests/ux.sh` (or an Rnds-specific headless test) for alignment and screenshot/fixture regression coverage.
- `ui/rnds/UPSTREAM` — `ui/rnds` is imported code (`tools/import-rnds.sh`; CLAUDE.md: don't edit). Banana does carry local changes there, the earlier #296 work among them (`Font::mCap`, `mWideMid`, `renderLine`'s `fbDown`), but each one is listed in `ui/rnds/UPSTREAM` so the next import keeps it. This fix must be added to that list, and ideally to ROCKNIXDS's `dii-ess-aye/es-rgds-rnds.patch`.

## Implementation plan

1. Factor the font metrics into one shared helper for both layout and rasterization: ascent, descent, cap height, CJK midpoint, and fallback glyph box. Compute the expected optical center once instead of duplicating formulas.
2. Define the baseline correction in the same coordinate space for primary and fallback glyphs. Preserve the intended fallback scale (including whole-multiple sizing if required) but derive centering from the actual scaled glyph box rather than truncating the difference separately.
3. Apply rounding consistently at the final pixel placement step, avoiding double rounding and avoiding a correction that is only applied to fallback glyphs.
4. Keep line height and clipping behavior unchanged unless a test shows it is part of the defect.
5. Run the existing CJK/language screens to ensure no vertical clipping or line-spacing regression.

## Regression tests

- Add a deterministic headless render/layout test with mixed runs (CJK + Latin + digits + punctuation + Greek/signs) at 640x480 and 1024x768. Assert the optical center difference is within 1 px and no glyph clips the line box.
- Add fixture coverage for the exact screens/strings cited in #296 (including mixed-run labels and pause/menu text).
- Keep existing UX tests (`ui/tests/ux.sh` or equivalent) green; add an anti-regression case where the old fallback-only `fbDown` code fails.
- If screenshot golden tests are used, make them deterministic across headless font configuration and document how to update them.

## Hardware acceptance criteria

- On RG DS and RG DS Plus, visually verify English, Chinese, and mixed CJK/Latin labels in menus and pause overlays on both panels at supported resolutions.
- Fallback Latin/Greek/sign glyphs appear vertically centered with neighboring CJK glyphs (within 1 px at panel scale); no clipping or noticeable line-height change.
- No regression in long localized labels, small UI type, or both light/dark themes.

## Risks and open questions

- Font metrics may vary with fallback font selection; the shared helper must use the same selected font that the renderer uses.
- Whole-pixel integer placement on a low-DPI panel can leave a 1 px residual; acceptance should be <=1 px with a documented optical-center definition.
- No open PR currently covers this fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: `ui/rnds` is imported code, so the affected files now include `ui/rnds/UPSTREAM`, where Banana's local changes to it are recorded (the first #296 fix is already there). `baseline()` (RndsUI.cpp:608), `renderLine()` (RndsRaster.cpp:759) and `fbDown`/`mWideMid` (RndsRaster.cpp:507, 789-808) are where the document says.
