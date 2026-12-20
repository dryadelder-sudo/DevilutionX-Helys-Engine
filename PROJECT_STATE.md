# Current project state — DevX – Helys Engine

Last reviewed: 2026-12-20.

## Active release line

- Public development: `main`, source overlay. Private personal work remains
  separate and is not included in this repository.
- Current verified CI build: **0.4 / public Build #4 / Android versionCode 4**.
  Candidate source pinned to commit `a7a7c9bf5879b0ff66e8ae6d6b9826629dd64172`.
  Maintainer CI commit `b93ec36f9b09dda835a6c7163d6ec3b94679ef12`;
  run `50604148230` succeeded (build and independent LGPL relink).
  Signed artifact `17357242953`; redistribution artifact `17357506888`;
  relink evidence `17358121538`. Downloaded archive digests and all three
  release SHA-256 sums matched. Verified standalone APK SHA-256:
  `2934323973eea30ca178b6d2e54c2df478f8900e5bd9d2cdbf266ee0bb15f1c7`.
  APK made available to the maintainer; source, docs, APK and redistribution
  and relink archives backed up privately. Handset testing remains pending.
- Android application ID: `org.helys.engine`. The permanent 0.1 public
  signing certificate and key identity are unchanged. See [AGENTS.md](AGENTS.md).
- Previous verified source: 0.3 / Build #3 / versionCode 3, commit
  `20ee5deb5fcde16ae5064ca787ddec0f257f3504`.
  Release run `50596658013`; signed artifact `17353974947`;
  redistribution artifact `17354004847`; relink evidence `17354956798`.
  Verified APK SHA-256:
  `cf8fb2aed9d415cd6f0ad9652873d2f424def9e4f6cd75c3faf2f735bd43175f`.
  ARM64 package/signing, catalog, exact source and independent LGPL relink
  passed. The downloaded standalone APK was offered for maintainer testing.
  Build #2 source `5fbe017644a1d7d0d9ae48fccfde49f42a0eadee`,
  run `50592116957`; Build #1 source tag `build-1` remains immutable.

## Current implementation

- Vulkan direct FPS and ISO 3D share world geometry; native 2D remains
  reference/fallback; ISO uses native tile-based navigation; FPS retains free
  continuous movement.
- Live editor retains placements, rotation, scaling, quarter-tile/numeric
  transforms and detached Blank Canvas. No save-format or asset change.
- Attributed standalone catalog: 14 meshes including the well, 31,020
  triangles; stable IDs; catalog SHA-256:
  `3d419eb0ed8165bb4614fddb25afe8790395de1794d977d1f955534f87a57113`.
- Android exports remain separate public/debug paths. Package identity and
  save/configuration locations are unchanged.

## 0.3 handset evidence and 0.4 scope

- Latest current-version report: `HELYS AUTODIAGNOSTICS schema=9 version=3`.
  23,798 Vulkan-direct frames; 3,438 ISO 3D and 19,526 FPS producer frames;
  mixed session average 107.664 FPS and zero Vulkan retries. Catalog bytes
  loaded directly from APK, expected fingerprint and 14 models verified.
  Initial scene collision records 6044 open, 2067 blocked, 4433 native cells,
  5 suppressed props and 3 clipped native groups. These counts are not
  location-specific. Additional appended older report must not be mixed into
  current-version statistics.
- Tester reports entering model through the rear in both FPS and ISO 3D.
  Center-radius rasterization (0.22 tile) can miss thin surfaces between
  centers. Reproduced on the user's actual transformed model locally: 21
  blocked cells under 0.3 versus 43 with the conservative wall coverage.
  That comparison does not imply precise physics or a handset retest.
- 0.4 rasterizes actual actor-height authored wall surfaces against tiles,
  independent of triangle winding, including shifted, rotated and vertically
  projected faces. A deterministic grid-line tie-break avoids blocking both
  sides solely on exact boundary contact. Ground/roof outside actor height,
  interior space and sufficiently wide real openings remain unfilled.
  Generic prop collision stays unchanged; native protected interactions
  retain authority. Navigation remains tile-quantized, not triangle physics.
  `ARCH SCENE COLLISION` logs additional cells reached by wall coverage.
- Independent controls: camera FPS/ISO 3D; 2D/3D independently enters or
  exits the chosen 3D camera (F10/F11 and separate controller actions).
  ISO 3D requires the supported Vulkan single-player path; CPU fallback stays.
- Tester reports World Editor information lines intersect the Xiaomi 15T
  display camera cutout. Android publishes display-relative left/right
  cutout safe insets; editor panel, map and hitboxes share the offset,
  without changing overall Vulkan surface or UI appearance. Diagnostic
  `ARCH EDITOR SAFE` logs the logical inset values.
- Host C++ tests 3/3 passed in the verified previous prepared snapshot with
  the 0.4 overlay changes. Local JDK compiler unavailable; existing Java
  export contract test runs in pinned CI.
- Pinned Android CI, package/sign/relink gates passed; downloaded APK
  checksum and archive integrity matched the release manifest. Next: handset QA.
  Verify both camera directions, oblique movement, doorway clearance,
  native 2D/FPS/ISO switching and CPU fallback, editor information text
  in both landscape orientations, transforms, persistence and update install.
  No 0.4 handset runtime success is claimed before measured evidence.

Keep this file current at every meaningful handoff. Repeatable process:
[DEVELOPMENT.md](DEVELOPMENT.md). Mandatory continuity and signing:
[AGENTS.md](AGENTS.md).
