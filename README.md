# DevilutionX – Helys Engine

**DevX - Helys Engine 0.4 · Build #4 candidate · source-available engine extension**

A non-commercial renderer and world-authoring extension for DevilutionX.
This repository contains the engine modifications as a source overlay; the
upstream source is obtained separately. This is modified software, not an
official Blizzard product.

## Current functionality

- Android ARM64 target with first-person 3D, experimental orthographic ISO 3D, and native 2D reference/fallback.
- Vulkan direct world rendering, CPU reference/fallback and shared scene data.
- Bounded procedural geometry, indexed material generation and native input sampling.
- Model catalog and live world editor: placement, rotation, scaling, deletion,
  2D/3D adjustment, quarter-tile and per-axis scale steps, ground categories and placement export.
- Model-derived town navigation shared by FPS and ISO 3D: source-cell release for generated props, transformed architecture footprint arbitration, reversible prop suppression and native fallback clipping. The built-in catalog is read directly from the Android APK.
- Developer diagnostics and portable geometry/material contract tests.

The bundled ARC1 catalog includes 14 untextured standalone meshes (10 buildings,
1 hall, 2 wall modules and 1 well) adapted from Brutal Diablo's clay models, under
[CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). See the
[catalog attribution and license](overlay/android-project/app/src/main/static-assets/architecture/ATTRIBUTION.txt). No original Blizzard
textures, game archives or source-scene placements are supplied; users must
supply their own lawfully obtained game data. The grant covers the author's
own work only.

[Build instructions](BUILD.md) · [Roadmap](ROADMAP.md) · [License](LICENSE.md)
· [Attribution](MODIFICATION-NOTICE.txt)

Maintainer documentation: [Project instructions](AGENTS.md) ·
[Current project state](PROJECT_STATE.md) · [Development and release workflow](DEVELOPMENT.md).

Free non-commercial use and redistribution under the Sustainable Use License;
source-available, not OSI-approved open source. Third-party terms are independent.

## Build status

Build #1 (0.1) has passed Android ARM64 compilation and signed-package checks.
The exact built source is pinned at [`build-1`](../../tree/build-1), commit
`7443054e826a749215983b3ccfc94641b211d40a`.
Initial Android device diagnostics received; a public binary is not yet published.
Independent LGPL recipient-kit rebuild/relink verification passed.

The public release line is the primary development target. Personal experiments
remain separate. Version 0.2 uses separate Android export folders; see [Build instructions](BUILD.md).
The 0.2 source contains ISO 3D V1 (Vulkan only), native 2D fallback, and model-surface navigation occupancy. Android ARM64 compilation, signing, package checks and independent LGPL relink passed. Initial device diagnostics confirm both 3D routes run; collision/prop ownership and live catalog consistency still require correction and device retesting. Roof/occlusion handling and exact picking parity are not claimed.

0.3 passed ARM64 signing, package and independent LGPL relink. Device diagnostics confirm the 14-model packaged catalog and report rear-wall collision gaps.

0.4 candidate: conservative actor-height authored wall coverage, separate FPS/ISO and 2D/3D controls, and Android display-cutout safe World Editor layout. Android CI and handset retesting are pending.
