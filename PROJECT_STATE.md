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
| Android ARM64 compilation, signing and package checks | Passed in CI. Downloaded APK SHA-256, ABI, catalog, notices and v2/v3 signing-block certificate digests verified against Build #1 certificate. |
| Matching source and redistribution kit | Both produced; downloaded archive and file digests verified, dependency report pins the exact source SHA. |
| Independent LGPL recipient-kit relink | Passed: independent recipient-kit rebuild/relink and both modified-library markers verified. |
| Exact source overlay and signed/redistribution artifacts | Created and checksum verified in restricted maintainer storage. |
| Android update without uninstall | Pending 0.2 handset validation. |
| Device rendering, movement, editing, export, persistence | 0.2 device report received: 74,009 total frames, 20,621 ISO 3D Vulkan-direct frames and 42,825 FPS Vulkan-direct frames, 96.8 average FPS across the mixed session, zero Vulkan retry errors. Tester reports residual native collision and screenshots show generated rock proxies overlapping an architecture model. Runtime acceptance remains open. |

Release run identifier: `50592116957` (maintainer CI).
Signed artifact: `17352841699`; matching redistribution artifact:
`17353075677`; relink evidence artifact: `17352194275`. Verified APK SHA-256:
`2fd872d68164f09877193b2316f67c337156786c746eeef7aa458bca5f76bb2c`.
0.2 signed APK is available to the maintainer for private device testing;
public release is not authorized by these checks alone. Device operation in
0.2 is confirmed by diagnostics; in-place upgrade without uninstall and full
runtime acceptance are not yet confirmed.

## Current device findings and next action

- The uploaded 0.2 report records `PROP GENERATORS rock=502`;
  `PROP IDENTITY rock=501`; `clay_rocks_imported_peak=0`. These counts are
  scene-level generated prop counts, not a location-specific diagnosis.
  The screenshot shows rock-like proxies overlapping an architecture model.
  The likely source is the native-input procedural rock pass, not Clay.
- The current model collision grid opens only recorded architecture-owner
  and deleted-origin cells, then rasterizes placed/transformed model surfaces.
  Unclaimed cells still use native solidity; generic generated rocks have
  no architecture owner, and manual placements do not release native source
  cells automatically. Do not equate adding model occupancy with replacing
  every original static collision. Preserve protected native interaction
  and actor checks. The exact blocked tiles and exact two prop identities
  are not recorded in the supplied report.
- Device catalog load reports `models=13` with parse success, but the
  downloaded signed APK contains ARC1 with 14 models including the well.
  Runtime asset lookup tries override paths/archives ahead of bundled assets,
  so stale external asset precedence is a plausible explanation; the report
  does not record the actual winning path. Verify the selected bytes and
  source on load. Do not delete user saves or authored placements.
- Planned correction: unify scene ownership and static collision replacement
  for generated/authoring modes, with explicit visible owner and shared
  occupancy for FPS and ISO. Suppress conflicting procedural props inside
  occupied architecture footprints rather than concealing a second owner.
  Keep native reference/fallback and protected gameplay checks. Make the
  packaged catalog version authoritative for the built-in catalog and give
  custom imports an explicit separate route. Add per-source and collision
  diagnostics and test in-place upgrades.
- Next acceptance: verify the well in the live catalog, collision against
  placed/moved/deleted models, removal of stale source collisions and props,
  ISO tile movement versus FPS free movement, view/editor alignment,
  save/reload, export, and GPU/CPU fallback. Continue only after a scoped
  correction and device retest. See [ROADMAP.md](ROADMAP.md).

Keep this file current at every meaningful handoff. Repeatable process:
[DEVELOPMENT.md](DEVELOPMENT.md). Mandatory continuity and signing:
[AGENTS.md](AGENTS.md).
