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
- [ ] Correct residual native static collision and overlapping generated prop ownership in authored/generated views.
- [ ] Verify runtime catalog selection (device reports 13 models; packaged ARC1 has 14) and separate built-in catalog from external overrides.

## 0.3 and later

- Improve roof/wall occlusion, elevated-surface picking and actor presentation.
- Refine collision/protected cell handling and editor snap behavior.
- Improve Vulkan throughput, persistent GPU scene uploads and CPU fallback.
- Extend ground painting, importer, asset categories and persistence.
- Expand regression tests and device coverage; publish only verified binary builds
  with matching notices and corresponding source/relink materials.

The long-term goal is an extensible, reusable world editor and rendering backend.
