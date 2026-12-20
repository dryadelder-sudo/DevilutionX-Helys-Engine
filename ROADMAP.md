# Roadmap

## 0.1 — Build #1

- Signed ARM64 build and independent LGPL recipient-kit rebuild/relink passed.
- Initial Android device diagnostics received. The exact build source remains pinned.

## 0.2 — Build #2 candidate

- [x] Separate Android export locations; public release line is primary.
- [x] Standalone attributed well appended without changing existing model IDs.
- [x] Model-surface collision rasterization and native town navigation query.
- [x] Quarter-tile placement, per-axis additive scale and fine numeric transforms.
- [x] ISO 3D V1: shared Vulkan world geometry and orthographic view; legacy 2D fallback.
- [x] ISO 3D uses native tile-based navigation; FPS 3D retains continuous free movement.
- [x] Portable catalog, projection, collision and rendering contract tests.
- [x] Android ARM64 compilation, permanent signing identity, package checks and matching source.
- [x] Independent LGPL recipient-kit relink.
- [ ] Device validation of camera alignment, movement, editing, reload and interactions.
## 0.3 — Build #3 candidate

- [x] Generated props own and release source collision cells; visible generated
  meshes contribute the shared FPS/ISO town navigation grid.
- [x] Transformed authored footprint masks conflicting procedural rocks and
  vegetation; mixed native fallback art groups are clipped by contributor.
- [x] Release otherwise invisible native static collision; protect native
  interactions, unknown specials, bounds and visible fallback blockers.
- [x] Direct Android built-in catalog loading and byte/count validation; log
  exact runtime source. Stable catalog IDs, no save or override-file deletion.
- [x] Host C++ regression tests for footprint overlap, vertical separation,
  model occupancy, foliage and stale catalog bytes.
- [x] Android ARM64 compilation/signing, package checks and independent relink.
- [x] Initial handset evidence: packaged catalog 14 confirmed; both 3D views run.
- [ ] Full device acceptance: a rear-wall collision gap remains in both 3D views.

## 0.4 — Build #4 candidate

- [x] Conservative two-sided authored wall rasterization between tile centers;
  existing generic props, protected native interactions and open interiors retained.
- [x] Independent FPS/ISO 3D perspective and 2D/3D mode controls.
- [x] World Editor display-cutout safe layout, with matching map and hitboxes.
- [ ] Android ARM64 compilation, original signing key, package and independent relink.
- [ ] Handset verification: rear/sides/doorways in FPS and ISO, separate controls,
  Xiaomi 15T landscape cutout, editor persistence, upgrade install.
  
## Later

- Improve roof/wall occlusion, elevated-surface picking and actor presentation.
- Refine collision/protected cell handling and editor snap behavior.
- Improve Vulkan throughput, persistent GPU scene uploads and CPU fallback.
- Extend ground painting, importer, asset categories and persistence.
- Expand regression tests and device coverage; publish only verified binary builds
  with matching notices and corresponding source/relink materials.

The long-term goal is an extensible, reusable world editor and rendering backend.
