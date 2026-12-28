## Optional independent model packs

The editor accepts FPH1, FPM1, FPL1 and FPL2 `.bin` files through the existing import flow. The optional prepared asset paths `assets/kayo/houses.bin`, `housemesh.bin`, `landmarks.bin`, `dungeonkit.bin` are discovered if supplied. For FPH1+FPM1 town houses, FPM1 overrides the same model name; the semantic footprint detector fits models by proportions. FPL landmarks/dungeon kits can be placed in the editor or supplied with an independently authored KWP/KWK manifest using `tools/architecture/pack_kayo_world.py`. No specific game scene rules or model payloads are supplied. FPH uses neutral shade swatches rather than art-derived texture matching; FPM classes use generic materials.

## Native binary material inputs (WIP)

`assets/kayo/dungeontex.bin` is the original generic FPT1 pack (not models); `assets/kayo/hellsky.bin` is the full procedural sky index field in palette-free KSC1 form. Source and renderer load through the engine asset layer. Authorized user-authored FPL1/FPL2 `.bin` mesh imports retain magic validation and shared scene placement. Neither stock mesh/level data nor original game palette is bundled.

## Source ground and special runtime surfaces (WIP)

Source-generated open-air ground and recessed banks share existing runtime material providers without saving extracted assets. Town terrain admission is gated on accepted building geometry; sky, editor and collision remain Helys-owned. Source flat tiles and Hell floor classification provide opaque runtime material handles, resolved by the existing renderer and bounded independently. Generic source stairwells use source steps/pits when native transitions do not overlap; model-based or overlapping native stairs are not claimed. Synthetic host geometry and bridge tests passed; device verification pending.

## Primary dungeon terrain adapter (WIP)

The automatic dungeon path submits source semantic terrain and source structures at natural heights, not rescaled to Helys RoomHeight. Successful admission disables the native base surfaces, including in the CPU fallback, while native gameplay actors and stairs stay enabled. Rejected geometry records an explicit fallback diagnostic. No stock layout or art reconstruction is included. Town uses the prior separate generic foundation path; source transition, special surface and device verification remain incomplete.

## Automatic town source (KBT1 optional)

Town no longer requires a manually authored KBT1 file for source geometry.
The active Kayo source module fp_buildings exposes DetectBuildingFootprints
using connected solid foundations, original MinBuildingTiles/MaxBuildingSpan,
and the fully solid rectangle criterion shared with original MakeCandidate.
The original rectangle loop is now a shared incremental row-intersection
helper with the original equal-area ordering. Helys feeds semantic native
solidity/structural hints, excludes already claimed cells, protected gameplay
cells, known independent props, foliage and water/bridge surfaces. The
automatic path admits compact rectangular support (no empty or protected
cells enclosed), leaves ambiguous/large/thin/unhinted regions native, and
does not extend roofs outside collision footprints. The original source
MakeWalls and MakeRoof half-spaces are tessellated by the same bridge as
the authored source. Generic height/roof proportions and credited generic
FPT stone/timber material sampling avoid original art projection, game-specific
models or stock placement tables. No manual coordinate data is bundled.
Authorized local scene providers retain precedence, a matching KBT1 file is
optional override, invalid/missing override falls back to automatic source;
if there is no admissible footprint or scene budget fails, native visuals
remain. Native collision, actors, doors, gameplay, Helys camera/HUD/sky,
weapons and Vulkan remain unchanged. The diagnostic reports layout signature,
automatic/authored/native mode, mesh batches, accepted cells and timing.

The earlier KBT1 format below remains supported only as an explicit override;
its absence is no longer a blocker for generic automatic town geometry.

## Optional authored town geometry (KBT1)

Town now also has a source-based generic provider: fp_buildings exposes
MakeWalls and MakeRoof as tessellated half-space bodies, using only
author-supplied rectangular footprints, dimensions and palette indices.
The runtime reads optional config-path kayo-town-geometry-v1.txt, capped
at 64 KiB, only for matching world signature; claims must be nonoverlapping,
inside the map and native solid/unprotected. The original game-specific
building placements/art fitting are not activated. No town placement file
is bundled, so town defaults to native Helys visuals unless the maintainer
provides a matching authored recipe or existing local world package.

Town recipe file format (classic locale, whitespace-delimited):
```
KBT1 <decimal-layout-signature> <building-count>
<x0> <y0> <x1-exclusive> <y1-exclusive> <eave> <rise> <overhang> <ridgeAlongX-0-or-1> <wall-palette-index> <roof-palette-index>
```
The automatic diagnostic `WORLD KAYO town layout=<signature>` identifies
the current layout. Count 1..128; footprint dimensions 1..32, eave .25..12,
rise .1..8, overhang 0..0.5, colors 1..255; only native solid/unprotected
cells are accepted. Palette materials are intentionally plain, not textures
projected from stock art. An existing authorized direct/pack provider may
instead supply fully textured custom geometry.

Other level types use original generic source structure slices; no new
stock placement data is shipped. Existing full/partial local scene providers
retain priority. Native base surfaces/stairs/doors are preserved.

## Active upstream producer bridge (WIP)

The vendor source remains a pinned reference; active source is now in
Source/fp of the prepared overlay. fp_helys_bridge calls the original generic
masonry source and adapts CleanQuad and CleanSampler into KayoDirectScene.
No external model extract, sprite reconstruction or exact placement data is
needed for this slice. Cathedral/crypt only; the native surface, collision,
stairs and actor components remain authoritative. Other level themes and town
are not complete active providers. Preserve Helys sky, weapons and HUD.

## Upstream source staging

The actual producer source is in vendor/kayo-world/Source/fp. Its license,
source revision and modifications are recorded beside it. This directory
is not linked by the existing build and contains no default stock scene.
See its README for integration limits.

## Kayo generic semantic grid source

For an original authored scene, register FirstPersonSetKayoCleanGridProvider
with a callback supplying KayoCleanGrid (row-major Empty, Open, Wall, Pillar,
ArchX, ArchY, dimensions, roof/ceiling, and five indexed materials in
floor/wall/ceiling/stone/arch order). Arch runs must terminate at supports.
Geometry is generated into the existing direct stream, not loaded as a
pre-baked mesh. This is a generic source port, not the complete upstream
software renderer or its game-specific town/dungeon scene generation.
The registered grid must correspond to the caller's own native simulation
and collision; no default grid or reconstructed maps are shipped.

## Compile a local geometry producer into Helys

Set `HELYS_LOCAL_WORLD_PROVIDER_SOURCES` to absolute paths of the reviewed
local C++ producer source files (and `HELYS_LOCAL_WORLD_PROVIDER_INCLUDE_DIRS`
if needed). CMake compiles them into `libdevilutionx`, which automatically
calls `devilution::first_person::HelysProduceLocalWorld(int type, int level,
uint64_t layout, const TownVolumePalette&, KayoDirectScene&)` during level
loading, ahead of the local pack/native fallback. Return `true` only for a
complete authorized static scene. The callback receives the live layout
fingerprint; it may access the local game state as a linked module. A
runtime registered provider overrides this built-in hook. No executable
code is loaded from a data file and no manual placement is required for a
producer that already emits the complete scene. The default source tree
does not include the concrete upstream full-world producer; the option
is not equivalent to a complete stock Kayo integration.

## Direct local geometry producer (no world pack conversion)

An authorized local renderer can register a game-thread callback through
`FirstPersonSetKayoSceneProvider`. It returns `KayoDirectScene` using
`AdaptKayoQuad` and `AdaptKayoSampler` for compatible already-created
world-space quad/sampler records. `BuildKayoDirectScene` keeps coordinates,
world texture repeats, indexed light variants and extra face darkness.
Sky-only surfaces and their unused materials are excluded. Direct producer
takes precedence over KWP2/KWK1/KWP1; invalid or absent producer preserves
fallback. No upstream stock producer or game scene data is linked yet.
A complete authored producer must return floors, walls, ceilings and props,
not just a subset of structural quads. This interface is not a promise of
pixel-identical rendering.

# Kayo-compatible textured local worlds — checkpoint

Main authored geometry path reads local FPL1/FPL2 packs. Kayo FPL2 RGB
textures are quantized to native indexed colors; signed per-face texture
IDs, UV repeat with inverted V, art-colour flags and the exclusion of
red-sensitive near-black palette indices are preserved. Original texture
dimensions are retained and shared across all instances in a scene; cache
splits retain only referenced textures. Current renderer uses nearest
base-level texture sampling, not Kayo mip sampling. No complete Kayo
renderer, stock scene, texture or layout assets supplied.

## Supported local world modes

- **KWP2** full authored scene: provide the FPL pack and KWPLAC1 placement
  text, with the exact `WORLD KAYO layout=` unsigned fingerprint from the
  in-game diagnostics (first observed loaded tile grid). When valid the
  scene replaces native static 3D terrain; gameplay collision/actors and
  overlays stay native. Every placement must use cellCount=0.
- **KWK1** automatic reusable tile kit: provide standalone FPL meshes and
  explicit author-supplied mapping of input tile IDs to meshes. Instantiates
  real meshes for changing maps; no procedural reconstruction or manual
  per-level placement. First line `KWKIT1 count`, following rows
  `tileId meshIndex offsetX offsetY z yaw scaleX scaleY scaleZ`.
  meshIndex=-1 intentionally makes a nonzero tile invisible. Every nonzero
  runtime tile must have a rule; zero is void. Up to 16 meshes per tile,
  4096 rule rows, 8192 instances and 65,000 placed triangles. Any uncovered
  input tile rejects the kit, preserving native fallback.
- **KWP1** partial scenery for static town only, header `KWPLAC1 count`,
  rows `meshIndex x y z yaw scaleX scaleY scaleZ cellCount [cellIndices...]`.
  Zero-based FPL index; claimed grid cells suppress native upper art, never
  protected gameplay cells. This does not replace the entire world.

Exact scene > reusable kit > partial scenery > native fallback. KWP2 and
KWK1 are complete visual replacements but don't override simulation. Packages
are bounded, validated transactionally, and never distributed in the APK.
Use only geometry, textures and mappings you are authorized to supply.

## Pack a locally authorized scene or kit

```sh
python3 tools/architecture/pack_kayo_world.py authorized.fpl placements.txt world.bin --type N --level N --full-layout FINGERPRINT
python3 tools/architecture/pack_kayo_world.py authorized.fpl rules.txt kit.bin --type N --kit
```

Import the resulting .bin through the existing Android model picker or
copy it to Windows Models. Reload the level to activate. No separate
player placement is needed. Custom scene packs remain private; the
retired 14 built-in Clay slots remain unavailable and user custom IDs
are preserved.

# World Editor — custom GLB models

The local importer introduced in 0.5 remains available in 0.8 WIP. It uses the same scene, material, transform
and collision pipeline as the supplied architecture meshes. Custom models
are not added to the release APK or uploaded by the engine.

## Blender: create your own static model

- Start with a simple original object (for example a crate, table, arch or
  house). Work in metric units if useful; one exported unit equals one
  engine world tile. Model dimensions must fit within 32 × 32 × 26 tiles.
- Put the baseline of the object at ground level. Apply scale and rotation
  (`Ctrl+A` → Rotation & Scale). The importer converts glTF Y-up to engine
  Z-up, uses the selected scene's node transforms, centers the horizontal
  bounds, and grounds the bottom automatically.
- If textured: unwrap a UV map (UV0), use opaque Principled BSDF Base Color
  textures in PNG format, pack the images, and avoid texture transforms.
  Image resolution must not exceed 1024 × 1024. The engine converts textures
  to its palette and 128 × 128 indexed material maps, so expect retro colors
  and lower resolution rather than modern physically based shading.
- Keep a real opening in the geometry for every doorway that should be
  traversable. Never use a black solid face as a fake doorway. The engine
  derives collision from actual actor-height triangles; narrow or off-center
  openings may require adjustment for eight-direction tile movement.
- Triangulate the mesh, select the desired objects and choose File > Export >
  glTF 2.0. Choose **glTF Binary (.glb)**, export selected objects, include
  materials/UVs, and disable animation, skinning, morph targets and Draco
  or other mesh compression. Embed PNG images, not separate files. Export
  a single self-contained GLB with the active scene. Export original shapes,
  not other creators' assets unless you have permission to use them.

## Android (ARM64)

1. In Files, create Models under Downloads (filesystem name
   `Download/Models/`). Copy one or more .glb files from your computer or
   an Android authoring app into it.
2. Start DevX – Helys Engine; load single-player town. Select MENU → DEV →
   WORLD EDITOR. IMPORT opens Android's system file picker at the preferred
   folder if the file provider supports that hint. Navigate to Downloads →
   Models manually when needed; another folder also works.
3. Select up to 32 files per selection; Android copies the selected files
   into a private inbox without broad storage access. Wait for the toast,
   return to World Editor and select REFRESH. The native importer validates
   their full contents. The picker toast counts staged files, not successfully
   parsed meshes; REFRESH shows the validated count and rejected inputs.
4. CUSTOM + browses valid custom models, MODEL +/- browses categories.
   In FPS aim where you want the new object; in either ISO mode tap the
   editor map to set the pin. Press NEW. Adjust X/Y/Z, rotation and scale;
   select SAVE to persist the placement. CANVAS opens/closes isolated Blank
   Canvas, where navigation collision is intentionally disabled.
5. When importing a revised GLB, use IMPORT and REFRESH again. Byte-identical
   inputs are deduplicated; a changed file creates a new catalog slot. Use
   SWAP and SAVE to replace an instance if desired. DELETE removes the
   placement, not the original model file or its reserved ID.

## Windows (source support; desktop build/device acceptance pending)

- Use your actual Documents known folder, including redirected Documents:
  `Documents/DevX-Helys-Engine/Models/`. Place the GLB files in the folder.
- In the desktop Vulkan-direct build, open town, press F12 to open the
  World Editor. IMPORT creates the folder if needed; copy files in it and
  press REFRESH. CUSTOM + and NEW follow the same workflow as Android.
  F12 or CLOSE saves and closes the panel; F10 changes 3D perspective,
  F11 changes legacy 2D/3D. Use mouse buttons in the panel and ISO map.
- This build has not yet been compiled or run on Windows. Do not treat
  the Android APK as a Windows executable.

## Limits and failure handling

| Supported in 0.5 | Limit |
| --- | --- |
| GLB 2.0 static triangle meshes | 16 MiB/file; 65,535 vertices; 20,000 triangles; 5 materials |
| PNG Base Color, UV0, base-color factor | 1024×1024 input, 128×128 indexed output; opaque only |
| Local transforms | Active scene hierarchy; up to 512 node visits and depth 32 |
| Custom catalog | 32 immutable reserved slots after the 14 built-in models |
| Placed model geometry | Existing editor placement and 65,000-triangle edit budget |

No OBJ, external .gltf, JPEG textures, animations, skinned characters,
morph targets, compressed/sparse accessors, PBR normal/metal/roughness
maps, transparent surfaces or external URI loading in this initial subset.
If a model is rejected, simplify/re-export it and try REFRESH. The status
reports a bounded error; no untrusted script or external asset is executed.

Your original GLB stays in your folder. The accepted bytes are copied into
an immutable app/config cache with a reserved slot ID; deleting or replacing
the original external file will not silently change existing placements.
Back up your model source files, private `custom-models-v1` cache (including
the slot-name markers), and editor placement records together before moving
devices or clearing app data. A missing cached model remains a reserved
slot and displays no mesh; restore the corresponding cached bytes rather
than renumbering models. The cache currently has no destructive purge UI.
Placement/export alone does not include GLB bytes.

## Česká rychlá verze

Blender: vyber objekt → aplikuj rotaci a měřítko → UV → neprůhledné
materiály s PNG texturou → File > Export > glTF 2.0 → GLB. Bez animací a
komprese. Na Androidu dej soubor do Download/Models, ve hře otevři World
Editor → IMPORT → vyber soubor → REFRESH → CUSTOM + → NEW → SAVE.
Ve Windows je složka v Dokumentech/DevX-Helys-Engine/Models; editor F12.

## Design guide for world objects (0.8 WIP)

- **Trees / bushes:** make an original low-poly trunk and opaque canopy. Use solid geometry rather than alpha-cutout leaf cards; keep the base near ground level. Test that the trunk blocks passage while the higher crown leaves headroom. Multiple materials are limited to five per model.
- **Buildings / doors:** use separate wall sections, a real opening and a roof above actor height. Keep thresholds low; 0.8 supports authored flat surfaces with step-up/down of at most 0.30 world tiles. Test both approaches in FPS and ISO 3D; tile-centered paths can still reject narrow openings.
- **Rocks, props, bridges:** use simple triangulated meshes with stable bases. Test bridge support and water boundaries in the actual level; custom GLB import alone does not define water, world terrain, navigation triggers or entire levels.
- **World assembly:** import reusable modular objects individually, place them with NEW, adjust transforms, save and reload. Blank Canvas is useful for alignment, but collision is disabled there; validate navigation in the real scene. Leave the legacy art as a reference only where the editor provides it.
- Start with a low triangle budget; check frame rate, visibility and collision with multiple copies. Export self-contained original or correctly licensed assets and retain their attribution. Character animation and full terrain authoring are not part of this importer.

### Česky: stromy, budovy a objekty světa

Strom: jednoduchý kmen a neprůhledná low-poly koruna. Budova: skutečný otvor dveří, nízký práh, střecha nad postavou. Most: zkoušej podpůrnou plochu a hranice vody v reálné scéně. Importuj moduly jednotlivě, umisťuj je ve World Editoru, ulož a znovu načti. V Blank Canvas kolize neplatí; závěrečný test udělej ve FPS i ISO 3D. Vlastní GLB sám o sobě nezavádí terén, vodu, triggery ani animované postavy. Používej vlastní nebo řádně licencované modely.
