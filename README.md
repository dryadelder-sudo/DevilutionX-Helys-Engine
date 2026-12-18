# DevilutionX – Helys Engine

**Build #1 · source-available engine extension**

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

Architecture model support is present, but no third-party mesh catalog or
commercial game assets are shipped. Users must supply their own lawfully
obtained data; optional model packs must be independently authorized.

[Build instructions](BUILD.md) · [Roadmap](ROADMAP.md) · [License](LICENSE.md)
· [Attribution](MODIFICATION-NOTICE.txt)

Free non-commercial use and redistribution under the Sustainable Use License;
source-available, not OSI-approved open source. Third-party terms are independent.
