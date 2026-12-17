# Draft proposal for #440 — Store catalog hardcodes remote artwork URLs

## Status

Proposal only. This draft PR contains no production code or asset files. It records the remaining verified defect after the 0.8.0 refresh-exit fix. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #440 (tracking reference only; do not auto-close from this proposal)

## Scope and classification

**Partially fixed / unresolved residual bug.**

- The refresh-exit stall portion was fixed and released in 0.8.0.
- The remaining verified bug is that the Store catalog for **Pixelado Party** (the simple app section affected in the report) points at raw `https://raw.githubusercontent.com/...` artwork URLs instead of shipping verified local assets. With no network, changed upstream paths, or blocked GitHub access, the tile/detail art fails; the catalog also makes the Store dependent on mutable third-party URLs.

## Root cause

`store/catalog.json` (and possibly the app metadata that generates it) records remote raw GitHub URLs for the Pixelado Party icon/screenshot assets. The Store loads catalog JSON and expects local/package-managed assets; a raw URL can fail at runtime and is not pinned to a commit or validated by the catalog check. The remote path is not part of the release image, so offline or network-restricted behavior differs from the developer setup.

## Affected files

- `store/catalog.json` — replace affected remote URLs with committed local asset paths.
- `store/assets/` or the repository’s existing pinned asset location for the two Pixelado Party images (follow existing Store art conventions; do not invent a second layout).
- `store/` catalog source/generator if catalog entries are generated from templates rather than edited directly.
- `store/check-catalog.py` (or existing catalog validation script) — reject raw HTTP(S) artwork URLs and assert referenced local files exist.
- `system/tests` or Store test fixture that loads the packaged catalog with networking unavailable.

## Implementation plan

1. Locate every artwork URL in the Store catalog (not only Pixelado Party) and classify each as pinned/remote or local. For Pixelado Party, fetch the exact upstream images at a reviewed commit, record the source/commit in the asset provenance note, and commit the images under the existing Store asset directory.
2. Update the catalog entries to use the local relative paths and preserve the existing `version_match` release field and app metadata semantics; do not change unrelated app versions.
3. Extend `check-catalog.py` (or the existing validator) to fail on `http://`/`https://` artwork fields and to verify every referenced local asset exists under the Store asset root. Keep the check deterministic and runnable offline with `python3 -I`.
4. Confirm the Store loader resolves packaged asset paths on both main and release builds and does not require a network request to render Pixelado Party.
5. If a catalog generator owns the JSON, make the same change in the source and regenerate the committed catalog; avoid hand-editing generated output only.

## Regression tests

- Run the Store catalog validator (`python3 -I store/check-catalog.py` or exact repo command) after the change; it must fail if an old raw GitHub artwork URL is restored and must verify the two local Pixelado Party assets exist.
- Add a catalog fixture/unit check that loads Pixelado Party with networking unavailable and asserts icon/screenshot paths resolve locally.
- Run existing Store tests/CI JSON schema and companion validation; no change to app rows beyond the affected assets.
- Verify the release diff does not reintroduce an external URL through generated metadata.

## Hardware acceptance criteria

- On RG DS and RG DS Plus 0.8.0+ with networking disabled (or airplane mode), open Store and display Pixelado Party: icon, tile, and screenshot render from local assets; no black/placeholder art.
- Repeat after a Store refresh and after rebooting, and open/close the detail page; the previously fixed refresh-exit behavior remains responsive with no stall or crash.
- With networking enabled, no artwork request is required for these assets; if the Store intentionally supports remote fallback, it must not be required for this row.

## Risks and dependencies

- Asset licensing/provenance must be recorded for the committed images; use images from the project’s own upstream commit and do not copy arbitrary third-party art.
- Keep the change scoped to the catalog/art issue; do not revive the already fixed refresh-exit investigation as if it were unresolved.
- No open PR covers this residual fix.
