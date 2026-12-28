## Primary semantic terrain bridge (WIP)

Helys integration adds renderer-neutral terrain geometry emission and a transactional source-terrain ownership switch. Source classification, dimensions, doorway geometry and original structure generation retain their upstream attribution. The adapter does not replace the Vulkan renderer or native gameplay.

# DevX – Helys Engine contributions

Project maintainer: **Dryadelder (dryadelder-sudo)**, 2026.

This file documents the Helys-specific implementation, integration and
development work. It is not a claim of authorship or exclusive rights over
upstream or third-party components. See [HELYS-NOTICE.txt](HELYS-NOTICE.txt)
for the attribution notice and [LICENSE.md](LICENSE.md) for the applicable
license. Retain the original notices for all included underlying components.

## Helys-specific development

- Android ARM64 integration, touch controls, diagnostics and release workflow.
- Vulkan Direct rendering integration, shared indexed materials, frame
  capture and CPU/native reference fallback.
- FPS and orthographic ISO 3D views over a common simulation, view controls
  and synchronized facing.
- Generic scene geometry, material and ownership integration, independent
  transformations and geometry-aware collision and navigation.
- World Editor, model catalog, persistent placements, Blank Canvas and local
  GLB model import.
- Explicit terrain surface authoring, recessed water, banks and walkable
  bridge decks.
- Portable regression tests and build, validation and redistribution tooling.

Model catalogs, upstream engine code, adapted geometry/algorithms, native
dependencies and their associated notices have separate authors and licenses
as identified in [MODIFICATION-NOTICE.txt](MODIFICATION-NOTICE.txt), the
`notices/` directory and the packaged component notices. No claim is made
over independently obtained game content.

## Redistribution

Keep the Helys attribution notice with distributions containing Helys-specific
contributions, including source and binary distributions, alongside the
applicable licenses and modification notices. Do not remove the credits of
any upstream or third-party contributor. This file does not change any
license terms or claim rights over an independent upstream build.

- WIP: native source ABI and renderer-neutral bridge to Kayo-b's original
  generic masonry geometry and light-row material output; not authorship of
  the underlying upstream generator.

- WIP: generic-only source structure slices, original Kayo wall/roof body
  tessellation for explicitly authored town footprints, bounded KBT1 input.

- WIP: native-semantic automatic footprint discovery with Kayo's shared solid
  rectangle rule and original bodies; optional KBT1 override retained.
