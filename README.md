# DevilutionX – Helys Engine

**DevX - Helys Engine 0.8 · Build #8 · public WIP pre-release · source-available engine extension**

A non-commercial renderer and world-authoring extension for DevilutionX.
This repository contains the engine modifications as a source overlay; the
upstream source is obtained separately. This is modified software, not an
official Blizzard product.

[Download Android ARM64 0.8 (WIP)](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/releases/tag/v0.8) — signed APK, exact prepared source, LGPL recipient kit, checksums and model-import guide. Independent relink passed. Windows and full handset acceptance remain pending.

## Current functionality

- Android ARM64 target with first-person 3D, experimental orthographic ISO 3D, and native 2D reference/fallback.
- Vulkan direct world rendering, CPU reference/fallback and shared scene data.
- Bounded procedural geometry, indexed material generation and native input sampling.
- Model catalog and live world editor: placement, rotation, scaling, deletion,
  2D/3D adjustment, quarter-tile and per-axis scale steps, ground categories and placement export.
- Model-derived town navigation shared by FPS and ISO 3D: source-cell release for generated props, transformed architecture footprint arbitration, reversible prop suppression and native fallback clipping. The built-in catalog is read directly from the Android APK.
- Shared actor facing between both ISO views and FPS: nearest 45-degree direction on leaving FPS.
- Local GLB import in World Editor and Blank Canvas; see the guide below.
- Developer diagnostics and portable geometry/material contract tests.

The bundled ARC1 catalog includes 14 untextured standalone meshes (10 buildings,
1 hall, 2 wall modules and 1 well) adapted from Brutal Diablo's clay models, under
[CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). See the
[catalog attribution and license](overlay/android-project/app/src/main/static-assets/architecture/ATTRIBUTION.txt). No original Blizzard
textures, game archives or source-scene placements are supplied; users must
supply their own lawfully obtained game data. The grant covers the author's
own work only.

[Build instructions](BUILD.md) · [Roadmap](ROADMAP.md) · [License](LICENSE.md)
· [Attribution](MODIFICATION-NOTICE.txt) · [Helys notice](HELYS-NOTICE.txt)
· [Project contributions](CONTRIBUTIONS.md)

Maintainer documentation: [Project instructions](AGENTS.md) ·
[Current project state](PROJECT_STATE.md) · [Development and release workflow](DEVELOPMENT.md).

Free non-commercial use and redistribution under the Sustainable Use License;
source-available, not OSI-approved open source. Third-party terms are independent.

For any inadvertently included texture, mesh or other asset with incompatible
license terms, see our [asset rights and correction policy](HELYS-NOTICE.txt).

## Make and import a GLB model

1. Build an original static mesh in Blender (or another glTF 2.0 exporter).
2. Put its base on the ground, apply rotation/scale, triangulate, unwrap UVs
   and use opaque materials. Use Principled BSDF Base Color and embedded PNG
   textures; keep the model simple.
3. In Blender, select the mesh(es), choose **File → Export → glTF 2.0**,
   select **glTF Binary (.glb)**, export selected objects with materials and
   UVs (no animations/skins, compression or external images).
4. **Android:** create `Download/Models/` (shown as Downloads/Models in
   your file manager). Copy the GLB there. In single-player town open
   MENU → DEV → WORLD EDITOR → IMPORT, choose the GLB(s) in Android's
   picker, wait for the notification, then tap REFRESH → CUSTOM + → NEW.
   Use the map pin in ISO, or aim in FPS; SAVE after placing.
5. **Windows source (desktop build not yet verified):** put GLBs in
   `Documents/DevX-Helys-Engine/Models/` under your real Windows Documents
   known folder. In single-player town F12 opens the World Editor; REFRESH
   → CUSTOM + → NEW. CANVAS switches between town and detached Blank Canvas.

Supported 0.5 subset: GLB 2.0, static triangles, at most 16 MiB per file,
20,000 triangles, 65,535 vertices and five material slots per model, 32 custom
catalog slots. Embedded PNGs up to 1024×1024 are converted to indexed 128×128
materials. The engine centers the base and treats one unit as one world tile.
See [MODEL_IMPORT.md](MODEL_IMPORT.md) for detailed Blender, Android and
Windows instructions, unsupported features and persistence.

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

0.4 signed ARM64 and independent LGPL relink passed. Handset diagnostics confirmed all three routes; the tester reported rear walls closed but Pepin's doorway blocked.

0.5 implements facing transfer, actor-height geometry-aware doorway navigation and custom GLB import. Host tests, signed ARM64 CI, package verification and independent LGPL relink passed. Physical Android acceptance and Windows build/runtime verification are pending. Refer to [current project state](PROJECT_STATE.md) for exact status.

0.6 signed ARM64 package, matching source and independent LGPL relink passed. Physical device acceptance and Windows verification remain pending. The exact build is pinned in PROJECT_STATE.md; later Helys attribution changes are for the next version.

## 0.6 surface authoring

In supported single-player town ISO 3D open World Editor and tap the map to
place a pin. Select **GROUND**, **WATER**, **BRIDGE**, or **SURF RESET**.
Each action paints one tile and atomically saves a separate local surface
file (`world-surfaces-v1.txt`) in the configuration folder. WATER is a recessed
non-walkable surface; BRIDGE is a walkable level deck over water, with solid
mesh blockers still respected. Extend a crossing by painting adjacent bridge
tiles from land to land; paint WATER to remove its deck, or SURF RESET to
return to the original surface/ownership policy. The protected actor/object/
trigger/stair/bounds cells cannot be painted. The player cannot paint the tile
they occupy. No original 2D assets or native tiles are modified.

This is generic, explicit authoring: existing legacy art is not automatically
classified as water or bridge. The Vulkan FPS and ISO 3D consumers share the
height-aware surface and bank geometry. Legacy CPU FPS displays the new
material on its existing flat plane; legacy native ISO 2D is unaffected.
Current scope is tile-aligned ground-level decks, not ramps, stacked floors,
swimming, or fluid simulation. Physical Android and Windows tests are pending.

## 0.7 navigation

In the supported 3D town views, retained reference art is visual only. Actual
generated props and authored geometry remain solid according to their scene
collision representations. ISO remains tile-based; FPS remains continuous.
Both check shared base surface, live actor/object occupancy and mesh clearance.
Native 2D is unchanged. Android CI and physical acceptance remain pending.

## 0.8 bounded height navigation

Flat authored support up to 0.30 world tiles can raise physical foot clearance.
FPS eye and ISO local-player display ease to the support over 130 ms; collision
remains authoritative. No general slopes, stairs, stacking or native 2D changes.
Host tests passed; native Android CI and physical acceptance remain pending.
