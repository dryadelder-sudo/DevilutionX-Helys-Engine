# Current project state — DevX – Helys Engine

Last reviewed: 2026-12-20.

## Active release line

- Public development: `main`, source overlay. Private personal work remains
  separate and is not included in this repository.
- Current candidate: **0.2 / public Build #2 / Android versionCode 2**.
- Previous verified Android build: 0.1 / Build #1 / versionCode 1,
  [pinned source](../../tree/build-1)
  `7443054e826a749215983b3ccfc94641b211d40a`.
- 0.2 Android CI input is pinned to source commit
  [5fbe0176](../../commit/5fbe017644a1d7d0d9ae48fccfde49f42a0eadee).
  Subsequent docs-only commits do not change that input.
- Android application ID: `org.helys.engine`. Permanent public certificate:
  [certificate](signing/DevX-Helys-Engine-public-signing-cert.pem);
  DER SHA-256
  `ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a`.
  See [AGENTS.md](AGENTS.md): the original 0.1 signing key is mandatory for
  all public upgrades.

## Current implementation

- Vulkan direct FPS and ISO 3D V1 share world geometry; native 2D remains
  reference/fallback. ISO uses native tile-based navigation; FPS retains free
  continuous movement.
- Live editor uses a shared placement/rotation/scale state, quarter-tile
  placement, per-axis scale and numeric transforms; persistent independent
  model placements, model-surface town collision and detached Blank Canvas.
- Attributed standalone catalog: 14 meshes including the well, 31,020
  triangles; stable preceding model IDs preserved. Catalog SHA-256:
  `3d419eb0ed8165bb4614fddb25afe8790395de1794d977d1f955534f87a57113`.
- Android exports separated into public/debug folders. Save/config location
  and package identity unchanged.

## Verification and release gates

| Gate | Current evidence |
| --- | --- |
| Host C++ tests | 3/3 passed for pinned 0.2 source; projection, picking, collision, catalog and scene contracts. |
| Java export identity / CI source materialization | Passed in the pinned 0.2 CI run. |
| Android ARM64 compilation, signing and package checks | In progress at last review; not yet accepted. |
| Matching source and redistribution kit / independent relink | Pending successful build and relink job. |
| Exact source overlay backup | Created and checksum verified in restricted maintainer storage. |
| Android update without uninstall | Pending 0.2 handset validation. |
| Device rendering, movement, editing, export, persistence | 0.2 pending device validation; no claim of complete visual or input parity. |

Release run identifier: `50592116957` (maintainer CI).
No 0.2 APK has been verified or delivered at the time of this review.

## Next action

Finish the pinned Android build and independent relink, inspect the
actual CI results and verify the APK, certificate, version, catalog, notices
and checksums. Archive the matching release artifacts and deliver the exact
signed APK. Test installing 0.2 over 0.1 without uninstall, then validate the
well, ISO tile movement, FPS free movement, model collision, view/editor
alignment, save/reload, export and GPU/CPU fallback. Report evidence here.
Proceed with [ROADMAP.md](ROADMAP.md) after those gates.

Keep this file current at every meaningful handoff. Repeatable process:
[DEVELOPMENT.md](DEVELOPMENT.md). Mandatory continuity and signing:
[AGENTS.md](AGENTS.md).
