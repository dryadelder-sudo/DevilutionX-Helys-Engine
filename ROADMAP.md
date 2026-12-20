# Roadmap

## 0.1 — Build #1

- Signed ARM64 build compiled and package checks passed.
- Initial Android device diagnostics received; complete device validation before public binary publication.
- Independent LGPL recipient-kit rebuild/relink verification passed.
- Preserve the exact build source, signing identity, notices and corresponding source/relink materials.

## 0.2 — Next public release

- Separate Android export destinations and file names from private builds (source change; pending APK validation).
- Develop the public release line first; keep personal experiments in a separate private project.

- Extend the attributed clay catalog with the well only; keep existing catalog IDs and attribution.
- Derive placement collision geometry from each model and its transform rather than
  relying on hard-coded map-cell obstructions. Preserve interactions, native
  simulation and navigation; keep the blank editing canvas free of obsolete collision.
- Add precise optional snapping and quarter-tile left/right and front/back offsets,
  fine rotation, and scale presets 0.25, 0.50, 0.75 and 1.00 with per-axis adjustment
  where useful. Keep 2D placement and 3D fine adjustment synchronized.
- Verify collision changes after moving, rotating, scaling, deleting and reloading
  placements. Increment Android versionCode while retaining the release signing identity.

## Longer-term priorities

- Improve Vulkan throughput, persistent GPU scene uploads and CPU fallback.
- Improve ground painting, asset categories, generic importer and persistence.
- Expand regression tests and device coverage.
- Publish independently verified binary builds with complete matching notices
  and corresponding source/relink materials.

The long-term goal is an extensible, reusable world editor and rendering backend.
