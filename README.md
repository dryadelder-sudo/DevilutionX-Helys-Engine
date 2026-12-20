# DevilutionX – Helys Engine

**DevX - Helys Engine 0.1 · Build #1 · source-available engine extension**

A non-commercial renderer and world-authoring extension for DevilutionX.
This repository contains the engine modifications as a source overlay; the
upstream source is obtained separately. This is modified software, not an
official Blizzard product.

## Current functionality

- Android ARM64 target with first-person and native 2D views.
- Vulkan direct world rendering, CPU reference/fallback and shared scene data.
- Bounded procedural geometry, indexed material generation and native input sampling.
- Model catalog and live world editor: placement, rotation, scaling, deletion,
  2D/3D adjustment, ground categories and placement export.
- Developer diagnostics and portable geometry/material contract tests.

The bundled ARC1 catalog includes 13 untextured standalone meshes (10 buildings,
1 hall and 2 wall modules) adapted from Brutal Diablo's clay models, under
[CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). See the
[catalog attribution and license](overlay/android-project/app/src/main/static-assets/architecture/ATTRIBUTION.txt). No original Blizzard
textures, game archives or source-scene placements are supplied; users must
supply their own lawfully obtained game data. The grant covers the author's
own work only.

[Build instructions](BUILD.md) · [Roadmap](ROADMAP.md) · [License](LICENSE.md)
· [Attribution](MODIFICATION-NOTICE.txt)

Free non-commercial use and redistribution under the Sustainable Use License;
source-available, not OSI-approved open source. Third-party terms are independent.

## Build status

Build #1 (0.1) has passed Android ARM64 compilation and signed-package checks.
The exact built source is pinned at [`build-1`](../../tree/build-1), commit
`7443054e826a749215983b3ccfc94641b211d40a`.
Initial Android device diagnostics received; a public binary is not yet published.
Independent LGPL recipient-kit rebuild/relink verification passed.

The public release line is the primary development target. Personal experiments
remain separate. Version 0.2 will use its own Android export folders; see [Build instructions](BUILD.md).
