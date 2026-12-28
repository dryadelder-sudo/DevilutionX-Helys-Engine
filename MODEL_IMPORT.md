# Kayo-compatible local world — unbuilt checkpoint

The default authored 3D scene route accepts a local KWP1 package. This is
a Helys container around Kayo's FPL mesh format, not a drop-in port of Kayo's
full renderer. Supply only authorized local geometry and placement records.
No stock scene package ships. Native fallback remains when the package is
missing, invalid, or for another level. The current FPL decoder preserves UV
coordinates but uses Helys palette materials; original FPL2 embedded texture
tables are not yet displayed. World pack contains at most 128 mesh definitions,
512 instances, 65,000 placed triangles, 16 MiB total.

Create KWPLAC1 text: first line `KWPLAC1 count`; each following line is
`meshIndex x y z yaw scaleX scaleY scaleZ cellCount [cellIndices...]`.
Mesh indices are zero-based in the input FPL, cell indices are zero-based in
the engine grid. Claimed cells suppress native upper art, only after full
scene validation; protected gameplay cells reject a claim. This is a generic
format for authored scenes, not an automatic conversion of game layouts.

Use `python3 tools/architecture/pack_kayo_world.py authorized.fpl placements.txt world.bin --type N --level N`
in the prepared source tree. Import the .bin via the existing Android model
picker or place it in the Windows Models folder. Reload the level to load
the world. The pack remains local, is not added to the APK, and requires no
individual in-game model placement. World pack geometry is not added to
the editable catalog. The retired built-in 14 catalog slots remain reserved
and unavailable; existing user custom IDs are unchanged.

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
