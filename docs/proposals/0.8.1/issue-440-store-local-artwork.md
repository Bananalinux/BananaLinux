# Draft proposal for #440 — Store catalog hardcodes remote artwork URLs

## Status

Proposal only. This draft PR contains no production code or asset files. It records the remaining verified defect after the 0.8.0 refresh-exit fix. Do not merge it as a fix.

- Audited `origin/main`: `5aa0e8de` (0.7.0)
- Audited `origin/release/0.8.0`: `2c04ba1c` (0.8.0)
- Issue: #440 (tracking reference only; do not auto-close from this proposal)

## Scope and classification

**Partially fixed / unresolved residual bug.**

- The refresh-exit stall portion was fixed and released in 0.8.0.
- The remaining verified bug: **Pixelado Party**'s `icon` and `screenshots` in `store/catalog.json` are full `https://raw.githubusercontent.com/pixeladodev/pixelado-party/<commit>/...` URLs (pinned to commit `92f8b305`). Every other app gives a path relative to the catalog (`apps/<id>/icon.png`). The Store fetches both kinds over the network (`media_for()`), but a relative path is joined to the address the catalog itself came from (`url_of()` with `catalog_base()`), so it follows a mirror of the catalog. Pixelado Party's full URLs always go to raw.githubusercontent.com, so where that host is unreachable (the reporter's case, in mainland China) every refresh waits on them until `curl` times out.

## Root cause

`store/catalog.json` gives Pixelado Party's icon and screenshot as absolute URLs on a third-party repository. They are pinned to a commit, but they bypass wherever the catalog was fetched from, and the catalog check does not look at artwork fields. The Store's pictures are never in the image: relative or absolute, they are downloaded on refresh and cached per URL under the Store's `media/<id>`.

## Affected files

- `store/catalog.json` — replace affected remote URLs with committed local asset paths.
- `store/apps/pixelado-party/` — the two images, as every other app keeps them (`store/apps/<id>/`).
- `store/check-catalog.py` (on `release/0.8.0`; reaches `main` with #536) — reject absolute artwork URLs and assert each relative one exists under `store/`.
- `store/test-banana.py` — the Store's own test, which already serves a made-up GitHub from files.

## Implementation plan

1. Check every artwork field in the catalog (as of Dec 19 only Pixelado Party's two are absolute). Take its images from the commit the URLs already pin (`92f8b305`), record that source, and commit them as `store/apps/pixelado-party/icon.png` and its screenshot.
2. Point the catalog entries at those relative paths; change nothing else in the entry.
3. Extend `check-catalog.py` to fail on an absolute `icon`/`screenshots` URL and on a relative one that does not exist under `store/`. Keep it offline and runnable with `python3 -I`.
4. In `store/test-banana.py`, with a catalog served from a stand-in address, check that Pixelado Party's media is requested from that address and never from raw.githubusercontent.com.

## Regression tests

- `python3 -I store/check-catalog.py`: fails with the old absolute URLs restored, passes with the two files in `store/apps/pixelado-party/`.
- `store/test-banana.py`: Pixelado Party's media comes from the catalog's own base address.
- Run existing Store tests/CI JSON schema and companion validation; no change to app rows beyond the affected assets.
- Verify the release diff does not reintroduce an external URL through generated metadata.

## Hardware acceptance criteria

- On RG DS or RG DS Plus, refresh the Store and open Pixelado Party: icon and screenshot show, as for other apps. (The pictures are downloaded on refresh for every app; this change does not make them work offline.)
- Repeat after a Store refresh and after rebooting, and open/close the detail page; the previously fixed refresh-exit behavior remains responsive with no stall or crash.
- If possible, refresh with raw.githubusercontent.com blocked (or with a mirrored catalog): leaving the Store returns to the menu at once and Pixelado Party's art comes from the mirror.

## Risks and dependencies

- Asset licensing/provenance must be recorded for the committed images; use images from the project’s own upstream commit and do not copy arbitrary third-party art.
- Keep the change scoped to the catalog/art issue; do not revive the already fixed refresh-exit investigation as if it were unresolved.
- No open PR covers this residual fix.

## Corrections (Dec 19 audit)

Checked again against `origin/release/0.8.0` (`2c04ba1c`) and `origin/main` (`4323ca9d`, which adds only the #582 GPT fix since `5aa0e8de`). What changed in this document: the earlier version said the URLs were not pinned to a commit and that relative paths are local, packaged assets that work offline. Neither is so: the URLs pin `92f8b305`, and the Store downloads every app's pictures, joining relative paths to the catalog's own address (`rocknixds-store`: `media_for()`, `url_of()`, `catalog_base()`). The fault #440 reports is that Pixelado Party's absolute URLs skip that address. The images belong in `store/apps/pixelado-party/` (as #440 suggests), and the offline hardware check is replaced with one that fits.
