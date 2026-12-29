## 2026-12-29 — Architecture reset: Kayo producer first, Helys Vulkan backend second (accepted direction, implementation pending)

**Stop condition:** Do not continue extending the current competing world-generation adapter or repair visual distortion by adding approximations to it. Do not silently unlock legacy Helys generators. Preserve the existing working branch and Windows build #7 as a rollback/reference point. The user reports town Kayo rendering missing, dungeon geometry distorted and PC selection/UI unusable; green CI only established compile/reference-test success, not in-game acceptance.

### Source of truth and render boundary

- Work from the authorized generic Kayo engine source, under its applicable license and existing asset exclusions. Upstream released v1.2 tag resolves to `dff4f0c735e0af02a150afdf913ea5605876a7b7`; newest master at inspection is `d626d1563d1d8b2e28f81511e1b701db52bab89b` (three commits ahead). Recheck the upstream revision before starting; use an exact pin, not a moving branch. Retain all notices; do not copy proprietary game assets, stock level placement, BTSX or Daggerfall content. Use original/authorized geometry, textures and scene inputs only.
- Reference entry: upstream `Source/engine/render/scrollrt.cpp::DrawView` → `Source/fp/fp_view.cpp::DrawFirstPersonView` (master line 1208). Keep this orchestration and its authoritative camera, visibility and geometry-producing logic. The upstream implementation does not emit a single complete world mesh.
- `fp_dungeon.cpp::BuildCleanGeometry` outputs structures (quads/triangles, torch-stand cells, floor holes) only. Floors, ceilings and walls have separate draw passes. Town meshes reach `fp_buildings.cpp::RasterizeTriangles` and related model submission; catacombs and hell have their own draw passes. Hook the hardware submission at the appropriate producer/draw boundaries. Do not reinterpret a partial structure stream as a complete world or generate a competing town/dungeon using Helys approximations.
- Vulkan receives source-owned vertices, indices/winding, UV, normals, transforms, material identifiers and lighting inputs. Only the minimal format/coordinate conversion necessary for the hardware API is allowed; do not change geometry/scale/layout to make a bridge work. Helys is a backend and later an extension, not a parallel world producer.

### Ordered implementation and acceptance gates

1. **Freeze and inventory.** Read current development state, pin source, preserve existing branch/Windows build #7, and use an isolated experimental branch for the replacement if needed. Map all world passes, renderer state, licensing boundaries and renderer-independent input. Establish synthetic/authorized reference fixtures and diagnostic evidence of correct world submissions.
2. **Native producer baseline.** Keep producer algorithms, camera, update order, level transitions, collision and ownership unchanged. No Helys add-ons at this stage. Verify reference source output before touching renderer.
3. **Hardware backend only.** Hook Vulkan submission for town mesh and each dungeon pass separately (floor/ceiling/wall/structure, materials, liquid and transition geometry); test with authorized and synthetic scenes. Compare vertex/index counts, coordinates, normals, UVs, winding, model transforms, lighting and material identity against reference output. Add source-pipeline diagnostics (active provider, batches/triangles per pass, rejection reason); old G counters belong to disabled legacy generators. Never label an unverified fallback as Kayo.
4. **PC and Android input gate.** Test relative mouse capture/release, HUD/panel hit testing with logical-to-window coordinate mapping, keyboard/controller input, selection/interaction and camera on the actual device. Ensure render changes do not consume UI input. Verify the base in both environments before feature porting.
5. **Helys extensions, one at a time.** Integrate original Helys Vulkan effects, weapons, Horizon, original armor/thrusters, custom HUD and diagnostics only after the clean producer/backend baseline passes. Maintain separate regression evidence for each addition.
6. **Acceptance.** Keep native compile/reference tests, add renderer-boundary fixtures and retain in-game screenshots/reports for geometry, UI, movement, transitions and lighting on Windows and Android. A green build alone is never a completed milestone. Do not start a build or commit code without user authorization for that step.

At 2026-12-29 inspection, 25 relevant upstream source files from the release/master revisions were cached in scratch for review; scratch is ephemeral, so fetch exact pinned files again if missing. The binary release was not downloaded and upstream was not modified. No runtime change or new build is made by this documentation checkpoint.

## 2026-12-29 — Win64 empty legacy-light catalog compatibility (WIP)

Windows CI run 52458770527 passed all native reference checks, including the repaired world probe, then MSVC failed compiling fp_buildings.cpp with C2466 at the zero-sized legacy FlickerNow array. Replace it with standard std::array, use bounds-checked neutral flicker for absent recipes, and guard legacy rendering dispatch when the catalog is empty. This preserves the intentionally empty catalog and the independent geometry-derived Vulkan light probes; no recipes/assets restored. Extracted actual flicker helper passed strict C++17 and UBSan for empty and populated catalogs. Full native compilation and in-game validation are pending. No Android build requested.

## 2026-12-29 — Win64 world-probe reference stack repair (WIP)

Windows CI run 52456790751 passed the materializer, 19 math checks, world core and scene test; the world-probe reference executable failed with 0xC00000FD before the full engine build. Split independent fixtures into four non-inlined functions, allocate the remaining large AutoDiagnostics fixture on the heap, and retain every assertion (533 assertion-containing lines unchanged). Give only the scene and world-probe MSVC reference executables an 8 MiB stack reserve. The standalone changed world-probe compiled with GCC 14.2 and passed with a 1 MiB Linux stack; dependency headers were sourced from public upstream where not present in the overlay. Native MSVC and full-engine CI remain pending. Preserve parent 34fbb48 directional thrusters, geometry-sensitive lighting/opening spill, irregular liquid banks and spiral-flight geometry. No Android build requested.

## 2026-12-29 — Thruster visibility and environment refinements (WIP)

- Compose the Eternal armour's original directional rear/front thruster layers with its actor sprite: native body scale and foot anchor, eight directions, normal actor depth/occlusion. Native 2D layers use the same anchor. Marine's existing integrated art is unchanged. Generated 16-frame CLX, same RGB palette.
- Building lights now carry sampled geometry-derived visibility distances (24 azimuths × 5 elevations) and outward-facing opening spill. The fragment shader interpolates the mask; CPU reference and packed light buffer use the same layout. This is bounded and approximate, not exact authored window/lamp masks or a whole-scene shadow map.
- Irregular recessed liquid banks share a deterministic edge profile with the floor, preserve shared UVs, native transition apertures and original gameplay collisions. Spiral flights share 24-sided shaft/column/tread rings across 12 step levels in all orientations; native/source-owned transitions remain authoritative.
- Verified standalone scene tests on Linux with 1 MiB stack, both Vulkan shaders via shaderc, exact CLX generation/round-trip, and extracted terrain/shore/flight functions against the synthetic terrain fixture (all eight spiral directions). Full engine compilation and in-game visual/performance validation, all themes including Hellfire, exact lighting masks and transition visual parity are still pending. No new Android build.
- Windows CI 52454755866 passed math and world core and reached the retained retired-architecture assertion; baseline ZIP reintroduced Clay. Windows-only fix `d3203df8270f0b7b3e8ea2f4502de716d87111d8` excludes retired baseline assets and rejects overlay reintroduction, with a passing synthetic materializer test. Windows stays pinned to `16aa852bb46203b2c253aa9994edf3d3dc73749c` while that run is checked; this shared WIP is not in that build. Do not repin during an active run. No verified release or remote backup for this WIP.

## Windows MSVC compatibility repair — WIP 2026-12-29

## 2026-12-29 — Win64 reference-test stack fix (WIP)

Windows CI run 52451601696 compiled the reference executables and passed all 19 math checks plus world core, but failed in `first_person_scene_test` with Windows exception `0xC00000FD` (stack overflow), before compiling the full engine. Split independent fixture groups into non-inlined functions; preserve every assertion and the live light/shore tests. Set the MSVC scene-test-only linker stack reserve to 8 MiB; game executable stack and CI gates are unchanged. Windows fork will pin this source, including fragment lighting, town probes and liquid changes; native acceptance still pending. No Android CI requested.


## 2026-12-29 — Vulkan source lighting and liquid integration (WIP, no release)

- Parent: `11e792800989362f0d7350c140273cd016dce403`. Windows fork pin intentionally unchanged; no new Android/Windows build dispatched.
- Fragment-level source light-grid sampling, palette-row selection, world position, ordered dithering and CPU reference path. Resident and nonresident geometry share the live field; light changes need not rebuild geometry.
- Town: bounded warm local light probes from admitted building geometry (inn, smithy, church), actual triangle opening checks, indexed nearby lamps and subtle flicker. This is an approximation, not complete Kayo interior visibility, glass/emissive masks or dynamic occlusion.
- Recessed liquid surfaces now animate UVs and bank wet bands, without changing collision. Generic downward spiral backing/shaft corrected; existing kit stair selection retained. Exact special-transition geometry/orientations and shoreline silhouettes remain to be verified across all themes.
- Verification: standalone C++23 first_person_scene_test passed, including live CPU raster, opaque black, resident/nonresident host material packing, field interpolation, opening probes and liquid phase cases. Both material shaders compiled to SPIR-V with shaderc. No full native build, real Vulkan frame, Windows/Android runtime or device memory/performance validation; full source dependencies unavailable in local overlay. Drive mirror not verified.
- Next: verify every theme/transition and town light against in-game reference, improve window-specific masks/interior occlusion, verify curved/agitated shore geometry; measure atlas and fragment cost on Windows and Android before release.


Windows run `52390250440`, job `162052684523`, failed in the reference math target at `first_person_architecture_editor.hpp:246` (MSVC C2513), because the Windows SDK legacy `near`/`far` macros erased local identifiers. Rename the slab entry/exit values; also rename the same conflicting identifiers in `fp_buildings.cpp` and `fp_catacombs.cpp` without changing their calculations. The scene test now compiles the editor header with empty `near`/`far` macros on every platform, preserving any prior macros. On the recovered exact overlay headers, the old editor fails this regression and the repaired portable scene test passes. Full native/Java suite was not rerun (baseline dependencies unavailable in this workspace); native MSVC build, GPU/device validation and Drive mirror remain unverified. No assets, geometry functions, Android release version or sign identity changed. Next: repin the Windows WIP workflow to the corrected source and check its result only when requested. This is a narrow build repair, not a feature or release checkpoint.

## Transitions, live lighting and liquid surfaces — WIP 2026-12-28

Parent `76b138214dcc637770414d94584aac0bcbbe6288`. Source stairwell mesh admission is independent of secondary pillar/prop admission; the primary terrain only opens non-native stair apertures after the stair transaction succeeds. Native-stair detection commits ownership only after a valid flight and avoids duplicate triggers. Existing community kit stairs take precedence, with a generic straight/spiral flight using source Stone/Wood/Wall mip and light rows for other valid native transitions, and old native visual fallback if admission fails. Trigger, collision, movement and native stair rails remain authoritative.

Source dungeon light now samples the same current interpolated light grid per face for terrain, static meshes, imported stairs and animated object replacements; source signed surface bias is applied and clamped once. Native sprites, town palette/presentation and gameplay lighting remain unchanged. Flat cave/crypt liquids are recessed visually, bounded by exposed banks (no internal banks or transition holes), maintain native live indexed surface material/palette identity, and cave pools receive the source glow bias and continuous world-space UV noise. Runtime material gaps use nearby opaque indexed texels first. A failed runtime material group falls back to source generic material without losing unrelated successful groups. Existing Hell floor/blood-top handling and town water/bridge path retained. Diagnostics add source stair admission result and runtime material fallback counts.

Host checks: freshly compiled fp_dungeon.cpp and fp_helys_bridge.cpp, linked and ran primary terrain and upstream bridge regressions (all active CHECKs): two connected recessed liquid tiles, no internal bank, shared warped UVs, protected floor opening, signed bias bounds and per-face light selection, straight up/down both axes and orientations, spiral bounds, full source-mip/direct-scene admission, plus previous primary terrain and runtime material batching checks. first_person.cpp C++23 syntax passed. No platform CI/build dispatched; Windows pin and release/signing unchanged. No real-level runtime, shader rendering, or performance validation, and no verified Drive backup for this intermediate WIP. Remaining parity gaps: authored town interior/lamp/window-light pipeline, large-triangle per-pixel source lighting/shadows, exact source stair model/visual coverage and continuous animated/ragged pool shoreline fidelity; verify real levels and then Windows/Android acceptance after explicit build request.

## Town building and decoration composition — WIP 2026-12-28

Parent `1da72070eb947c44abbd3a0995b328b8b144af55`. In `overlay/Source/fp/fp_helys_bridge.hpp` and `overlay/Source/engine/render/first_person.cpp`, town composition now retains authored placements, admits unrelated imported landmark/decoration models against existing claims, then detects house footprints once and tries actual house models first. Rejected footprints reach Kayo's generic convex geometry producer; if its material admission fails, accepted model houses remain and uncovered cells keep native presentation. Duplicate and protected claims are rejected; native gameplay/collision, water/bridge exclusions, native foliage, old-generator lock, whole-world precedence and shared Vulkan scene are retained. Diagnostics separately count landmark models, fountain/cauldron decorations, imported houses, procedural houses and uncovered foundations. Other scenery (trees, rocks, barriers) remains native, not full Kayo parity.

Host checks: freshly compiled fp_buildings.cpp and linked automatic town regression (active CHECKs; empty catalog, mixed budget admission, fallback failure retention, unique claims); actual four-pack test passed (13 landmarks including two decorations; conflicting prior ownership rejected, other models retained); first_person.cpp syntax passed. No full engine, native level or device verification. Windows source pin unchanged, no Android/Windows build dispatched, no release/signing changes. Drive checkpoint backup remains unverified; this is an intermediate WIP. Next: independent generalized scenery/decor production, actual-level ownership/visibility checks and dungeon secondary geometry, then native acceptance.

## Primary dungeon terrain admission decoupled — WIP 2026-12-28

Parent `6d78c872982ea1a336ceb1d4791bc56a6ca9aca5`. Source structures are now staged as an independent optional transaction; a rejected material/mesh, exception or protected claim discards only the secondary structure batches, not primary terrain. On secondary rejection, restore backing for non-native stairs instead of emitting unsupported holes, retain native transition holes and unclaimed native pillar/fence/stand/prop presentation. Primary material/geometry validation is still atomic; whole-world precedence and single-player/QA restrictions remain. Source admission logs include primary batch counts and separate structural status. Synthetic stair admission/rollback policy plus prior terrain and bridge regression tests ran and passed, fp_dungeon.cpp and fp_helys_bridge.cpp host objects compiled, first_person.cpp syntax passed, attribution passed. Full engine, real-level coverage, shader/native/device acceptance and Drive backup remain unverified. No new builds or release promotion. Previous Windows source pin unchanged. Next: native terrain acceptance, then remaining generator subsystems individually.

## Primary terrain producer independence and topology — WIP 2026-12-28

Parent `d51aa88b91878062cdd4f9d71f4c1b2e2c4213d8`. Town ground is generated independently of authored/automatic building placement and partial town props, including empty/rejected building catalogs; whole-world providers retain precedence, QA/multiplayer/blank-editor exclusions unchanged. Native descending floor holes are not covered by the town floor or bank quads. Source terrain snapshots now invalidate on stair ownership changes and recompute the provider layout signature on each rebuild. Dungeon chamfers no longer cull an adjacent solid wall against a missing corner edge; both triangular floor/top materials survive. The whole-level terrain/runtime-material quad limit is 130,000, separate from the 32,000-quad direct batch limit. Native gameplay, placement, doors, specialized stairs, lighting, liquids/material selection and model binaries were not modified. Source terrain regression and source bridge regression ran with release-independent CHECK assertions (engine headers redefine assert); synthetic corner/edge, material, native aperture, 102,400-quad map, over-budget atomic rejection and 65,001-quad / 130,002 triangle split passed. Updated fp_dungeon / fp_helys_bridge compiled as host objects and first_person.cpp C++23 syntax check passed; attribution verifier passed. Prior Windows CI `7b6719f4759f6f3dd00214bb6568d2c8d4c03668` in [Windows build repository](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine-Windows) remains pinned to d51aa88; no new Windows or Android build, native/device evidence, or release promotion. Independent backup not verified; do not close checkpoint. Source dungeon admission still requires valid structural batch and supported themes; runtime materials and special-surface fidelity, complete source parity and actual map coverage must be verified on device. Next: test primary source terrain acceptance per supported level/theme before proceeding to remaining placement/structure subsystems.

## FPS ranged locomotion and Windows Vulkan candidate — WIP 2026-12-28

Parent 61d23f0760d15172853a514a34034642fc728607. Local, single-player FPS only: bow and firearm movement now commits collision-checked native tiles during PM_RATTACK without restarting the attack or changing its facing/target; movement plus held attack requests the normal attack at the permitted native animation boundary. ISO/2D, multiplayer, melee, spells, native clocks, weapon costs and damage remain unchanged. No altered game assets or gameplay maps. Community FPL model textures now use RGB-average packed mip chains through the existing CPU/Vulkan per-face filter flag (normalized square base capped at 256); the FPT source-terrain path retains original dimensions. All native door types now eligible for source door mesh, cave gates use an original generic lattice; crypt sarcophagi use the existing split mesh path. Imported Hell rib cages now render at upward stairs and the descending full mesh is vertically aligned using the cage's original floor datum. Admitted non-protected torch stands use the supplied kit. Source stair admission already excludes native ownership; no broad legacy generator unlock. Remaining differences: exact town prop/room lighting pipeline, full source stair geometry and model dimensional/lighting parity; real device acceptance pending. Host movement policy and Kayo binary/material contracts passed, including 38,267 filtered landmark faces and 13 synthetic landmark instances. C++23 syntax checks on changed runtime modules passed. BUILD-WINDOWS.ps1 now includes portable Kayo/model and motion policy tests, forced copied assets, exact six-pack hash verification and Helys attribution; no Android workflow or release pin change. A separate restricted Windows x64 Vulkan development CI candidate is authorized, not a public release; build and real game evidence pending. Independent Drive checkpoint backup still pending.\n\n## Community model packs — WIP 2026-12-28

Base source c7737e1c282653817d790f38e844f071635133e7. Four upstream model files are now included under overlay/assets/kayo/ as exact Git blobs; independent SHA-256 and source revision in MODEL_PACKS.md. All four binary formats inspected to EOF. Required CMake package entries on supported platforms, original CREDITS retained. FPL2 material-only record handled separately, runtime town uses house catalog and textured landmark candidates, cathedral pillar path uses dungeon kit; no claim of authentic per-landmark selection, door/stair/sarcophagus animation, fountain/cauldron placement or complete dungeon parity. Editor slot capacity expanded without renumbering existing slots. Vulkan direct, native gameplay authority, existing weapons, Horizon/HUD and town sky maintained; legacy generators remain locked. No native compile, shader compile, runtime/device test, build or CI dispatch. Windows Vulkan build is next requested; Android paused. Do not promote or archive this WIP as a release; independent backup remains pending.

## Source mip chains

The direct bridge stores original light rows for as many source mip levels as fit a bounded variable square atlas. Source texture repeat periods stay in world units; CPU and GLSL share mip thresholds and repeat-dither policy. Mesh filtering is per-triangle, separate from terrain image-ID filtering. Use the isolated upstream bridge, Kayo mesh and town fit tests and syntax checks. The eventual authorized Vulkan build compiles the changed `fp_material.frag`; no shader compiler available in host session.

## Generic Kayo model binary contracts

The existing FPL ABI now accepts bounded FPH1/FPM1 adapters. Voxel material shades use neutral swatches, not reconstructed game artwork. FPM1 triangle classes are retained. Run isolated `first_person_kayo_mesh_test.cpp` and `first_person_kayo_automatic_town_test.cpp` plus changed-module syntax checks. No game build/CI without authorization.

## Native Kayo BIN input

Use `tools/architecture/import_kayo_native_bins.py` with locally available pinned upstream generic texture and procedural sky files. It checks both Git blob hashes and writes the byte-identical FPT1 pack and palette-free full cubemap KSC1. Both material consumers prefer the monolithic FPT1; surface adapter filters theme only after validating framing. Run the isolated `test/first_person_kayo_mesh_test.cpp` from the prepared source root to check real assets, malformed pack rejection and shared sky/render contracts. Do not launch game CI unless requested.

## Source admission diagnostics and protected interactions (WIP)

Ownership flags independently encode native up/down transition (1/2) and protected interaction (4); source props skip protected cells and native staircase padding while source walls/ground remain authoritative. Source architecture batches partition oversized input under per-batch limits. Runtime admission reports exact stage and counts. Primary source route includes original generic procedural Hell spine bodies, catacomb scaffold frames, cave shoring and selected timber stair frames, without art extraction or traced silhouettes. Isolated host contracts include 32,001 quads split without loss. Real renderer/game verification remains pending; no build/CI.

## Source transitions and ground material contract (WIP)

Source generic stairwells are emitted only without competing native transition coverage. Their opening and floor strips supplement original source steps and pit sides. `BuildHelysGroundGeometry` returns owner-tagged open-air planes and banks from live semantic height grid; town uses separate non-colliding source ground batches after source building admission. `BuildKayoRuntimeBatches` routes lifetime-local runtime material handles to the existing renderer adapter; no game art or placement files are exported. Source `Flat` and `HellFloorPieceAt` consume these handles. Tests `first_person_kayo_primary_terrain_test.cpp` and `first_person_kayo_upstream_bridge_test.cpp` passed as isolated host executables, not as game builds. Source specialized transitions, full device render and visual parity remain pending.

## Source lighting and map invalidation (WIP)

Source terrain draws the source interpolated light field at triangle centroids using the shared indexed light rows. Cache reset per capture; no pixel-level lighting parity claimed. `KayoSourceAttempted` tracks both selected and rejected source snapshots; changes in native pieces, specials or object indices invalidate batches before subsequent rendering. Native actors/doors and transitions retain responsibility. Syntax only verified, no runtime admission evidence.

## Source corner and material contract (WIP)

The primary terrain adapter uses `ChamferAt` and source wall-height values for cave diagonals, exposes the corresponding triangular floor and retains the actual source crest outline. Generic `Base`, `Wall`, `Top` bands preserve the source texture set's vertical intervals. Synthetic terrain test includes corner and band checks; only syntax verified so far.

## Primary terrain source contract (WIP)

`fp::BuildHelysTerrainGeometry` takes a row-major semantic grid and emits source-height CleanQuad terrain. `BuildHelysRuntimeTerrain` supplies source classification and door orientation; the bridge validates both primary surfaces and source structure output before publishing any batches. `KayoTerrainOwnedActive()` switches the base passes off only after successful admission. `KayoWholeWorldActive()` remains independent for complete external providers; actor/door/transition responsibility remains native. Regression source: `overlay/test/first_person_kayo_primary_terrain_test.cpp`; syntax only verified, runtime test pending. No platform build or CI authorized.

## Automatic Kayo town geometry (WIP)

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

Portable test: compile test/first_person_kayo_automatic_town_test.cpp with
fp_buildings.o (C++23, dependency include paths, -ffunction-sections,
-fdata-sections, -Wl,--gc-sections), using only synthetic grid and material
fixtures. The original KBT1 fixture remains valid as an optional override.

Local host only: modified fp_buildings, fp_dungeon, fp_helys_bridge and
first_person.cpp objects compiled with C++23 against 0.9.23 source kit plus
WIP overlay; ld -r across fp objects and renderer has no unresolved internal
bridge symbols. PASS actual source automatic-town fixture with synthetic
foundation, central protected hole, thin wall, oversized and unhinted
components, vertex containment and atomic invalid sampler rejection.
PASS previous actual source authored-town fixture. No shipped WIP assets
or live town were tested; admitted footprint count and on-device appearance
unknown. This is not proof of complete Kayo visual parity. No APK, no CI,
no main/pin change, no verified Drive backup.

## Expanded upstream world integration (WIP)

All five dungeon themes now enter the original source architecture path:
cathedral/crypt masonry, catacomb arches and generic round pillar bodies,
cave crest/stalagmite/fence geometry, and plain Hell boundary tubes/supports.
The Helys-specific source slices skip native stairs, doors and transition
frames and do not generate or use art-derived textures, crowns, art-traced
spikes or stock placement data. Generic FPT1 texture preparation bypasses
art-derived surfaces and palette tinting; catacombs use the already credited
cathedral stone set and Hell uses existing generic stone/pillar materials
as neutral base fallback. Existing Helys base geometry/lighting, actors,
collision, camera, sky, HUD, weapons and Horizon stay authoritative.
Validated local whole-world or partial providers have precedence; the
upstream supplemental generator is not layered over claimed local geometry.
All accepted pillar/fence or authored town footprint claims mask native
visuals only, never native collision. A rejected or over-budget source
keeps the native fallback.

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

Host fixture test/first_person_kayo_authored_town_test.cpp links the
fp_buildings.o and fp_helys_bridge.o compiled with -ffunction-sections
-fdata-sections, using -Wl,--gc-sections to discard unrelated native engine
functions. Use the same dependency include paths and C++23 as the previous
source bridge test. Test uses synthetic coordinates only.

Host evidence, not a game/package build: changed fp_dungeon, fp_hell,
fp_buildings, fp_helys_bridge and first_person.cpp translation units compiled
against the verified 0.9.23 source kit with C++23; ld -r across the fp objects
and first_person.o has no unresolved internal Kayo/bridge symbols.
PASS actual source authored-town fixture (both ridge directions, bounds,
overlap, signature and transactional output). Previous source bridge,
clean-grid and linked-provider fixtures also passed; no new tests of shipped
FPT bytes or of an actual level/device. The previous old-kit asset test
blockers remain. No current whole-platform build, APK, CI dispatch, release
pin, main update or verified restricted Drive backup.

## Active upstream architecture integration (WIP)

Actual upstream Kayo source is now compiled by the WIP overlay (19 original
source/header files, 2 bridge files). The native Helys camera/stride ABI and
bounded FPT1 runtime asset loader replace the corresponding upstream
dependencies. On cathedral/crypt levels, the runtime calls the original
PrepareCleanDungeon and BuildCleanGeometry, submits the emitted arch/pillar
quads and sampler light rows via BuildKayoDirectScene into TerrainProps, and
masks native pillar visuals only after validating their cells. Base walls,
floors, ceilings, stairs, doors, collision, actors and gameplay remain native;
no raw software framebuffer is transferred. Whole-world providers retain
priority. Helys Vulkan, sky, HUD, weapons and Horizon stay in place; the
legacy Helys geometry generator remains locked. BTSX/Daggerfall excluded.
Town, cave, catacomb and hell source modules are compiled dependencies but
their specialized geometry is not yet a complete active scene provider.
No new art or map-placement data added. No complete-world parity claim.

The active files are overlay/Source/fp; vendor/kayo-world remains the immutable
source reference. CMake target libdevilutionx includes the eight upstream
translation units and the Helys bridge. first_person.cpp supplies camera ABI,
validates pillar claims and routes generated meshes through common scene.
The host fixture at test/first_person_kayo_upstream_bridge_test.cpp can be
compiled from prepared source using g++ -std=c++23 -ISource and installed
SDL2/fmt/unordered_dense/magic_enum/tl dependency include paths. No asset
fixtures are used by that test. Keep desktop shared state available outside
Android/Win32-only UI conditionals (Relief/FOV declarations moved accordingly).

Local host only: all 9 fp .cpp translation units and the first_person.cpp
object compiled with g++ C++23 against the verified 0.9.23 source kit and the
WIP source overlay. ld -r of those objects has no unresolved devilution::fp::
or BuildUpstreamKayo symbols (not a complete executable link).
PASS: upstream bridge synthetic fixture, WIP clean-grid test, linked provider
test. Current WIP mesh/scene tests could not complete against the old source
kit's assets: new FPT1 fixtures absent, retired local-models.arc still present
in that old kit; neither represents the WIP asset tree. No Android/Windows
package, CI dispatch, full native link, or device/Vulkan test.
No main/pin change; no verified owner-only Drive checkpoint.

## Actual upstream world source staging (WIP)

See vendor/kayo-world/README.md and MODIFICATION-NOTICE.txt. The actual
upstream source is present outside the production overlay; do not assume
CMake links it. Treat upstream structure quads as partial; separate base
surface and town paths must be adapted without replacing Helys gameplay,
weapon, HUD or sky. Do not copy stock placement data into source or fixtures.

## Generic Kayo geometry producer (WIP)

BuildKayoCleanGrid generates direct quads using the adapted generic
BuildCleanGeometry primitives. Register a callback returning an original
semantic grid and five indexed source materials with
FirstPersonSetKayoCleanGridProvider, only for matching authored scenes;
return false otherwise. Existing direct producer priority is unchanged.
The renderer validates generated geometry using BuildKayoDirectScene.
Native navigation is still authoritative; the input must agree with it.
Portable regression: g++ -std=c++17 -Wall -Wextra -Werror -ISource
test/first_person_kayo_clean_geometry_test.cpp -o /tmp/kayo-clean-test
then /tmp/kayo-clean-test. Run from prepared source. No stock source grid or
game-specific reconstruction is present; native integration remains unbuilt.

## Direct local source linking

`HELYS_LOCAL_WORLD_PROVIDER_SOURCES` (absolute file list) optionally links
reviewed producer sources at build time; a supplied include path list is
supported. The linked provider exports HelysProduceLocalWorld and is
selected automatically by ResolveKayoSceneProvider. See MODEL_IMPORT.md.
Provider returns only complete scenes; rejected data preserves native path.
`first_person_kayo_link_test.cpp` compiles both with and without
`HELYS_KAYO_LINKED_PROVIDER=1`; fixture only. No actual producer bundled.


## Kayo filtered terrain materials

`first_person_kayo_filter.hpp` adapts Kayo's generic ordered texture dither
and mip threshold. `FilterKayoSurfaceTiles` transforms the actual core
surface tiles at level load into a 256x508 vertically stacked opaque index
atlas. `SceneFrame::kayoFilteredMaterials` is preserved on retained terrain
and cleared at topology capture. Shared terrain and resident batches mark
flag 32768; the GLSL shader samples the correct mip via screen derivatives.
The CPU perspective scene computes the matching UV footprint. No new sky,
model data, slot IDs or lighting changes; other materials stay unfiltered.
The base is already palette-quantized, so reduced levels are not byte-exact
upstream RGB mips. The shader must be compiled and tested on the next
native build before claiming visual parity.

## Bundled Kayo generic surface/sky data

`first_person_kayo_surfaces.hpp` validates FPT1 and KHS1 assets.
`PrepareKayoBundledSurfaces` loads the material theme at native level
initialization and binds high-resolution periodic material tiles in
`FinishSceneCapture`; it never overwrites original 2D assets or reconstructs
native levels. The portable CPU scene path and direct Vulkan consume the
same surfaces. Hell KHS1 uses a sky panorama sampled from view direction;
no source-game palette or BTSX sky ships. See KAYO-SURFACE-ASSETS.txt and
`tools/architecture/import_kayo_surface_pack.py` for provenance and exact
reproduction. Geometry provider and native/device validation still required.

## Direct provider contract

`first_person_kayo_direct.hpp` accepts producer-owned world-space quads and
indexed textures, converts to shared bounded spatial render batches without
shape generation. `FirstPersonSetKayoSceneProvider` registers the callback
on the game thread. The upstream generic CleanQuad and CleanSampler data
interfaces are supported via templates; no stock producer is bundled.
The callback must publish a complete authorized scene at level load or
report false. Incomplete scene coverage is not automatically inferable.
No sky mesh or sky-only material participates. Native fallback and gameplay
remain. Direct path uses existing face lighting and base-level sampling,
not Kayo's full per-pixel software lighting.

## Kayo-compatible material and scene integration

`first_person_kayo_mesh.hpp` validates FPL tables once, quantizes RGB with
Kayo's generic palette algorithm and tracks texture references independently
of legacy face shade. Shared texture storage survives mesh transforms;
`MaterialForFace` exposes it to the existing CPU/Vulkan scene. KWP2 and
KWK1 whole-scene paths bypass native static terrain while retaining native
gameplay; partial KWP1 is static-town-only. Invalid or missing input must
never disable native fallback. See MODEL_IMPORT.md for the author contract.
Do not bundle unknown external pack or hardcoded stock level bindings.

## Current 3D routing

`HelysLegacyWorldUnlocked=false` gates all legacy automatic prop volumes,
Clay loading and recipe controls. The KWP1 local package is validated by
`first_person_kayo_world.hpp` and submitted via the existing
`BuildTerrainProps`/shared render path. No new native scene data is embedded.
The package format and current material limitation are in MODEL_IMPORT.md.
Do not label the checkpoint a complete Kayo renderer or trigger CI until
the remaining integration and handset verification are ready.

# Development and release workflow
 
### Runtime generator and camera WIP
Live generator switch is compact DEV slot 14; slot 13 stays preview. Shared
SceneView perspectivePitch flag controls actual pitch basis; Pitch remains
center ray slope for native traces. WorldCameraPush adds pitchCos/pitchSin.
Run the geometry recipe, world probe, scene and Horizon portable tests.
The indexed Vulkan energy field uses coverage dithering, not true alpha
compositing. The approved original Helys guard replaces the attack-pose fallback.
HorizonGuardRig/EmitHorizonGuard provide original articulated alloy geometry,
shared wrist attachment and nine pose phases; DrawHorizonGuard2D projects it
and VisitSceneObjects submits it to the shared world. Native combat clock
and shieldless stand body retained. No native guard artwork is reconstructed.


This is the maintainers' repeatable workflow for the current DevX – Helys Engine
public line. See [AGENTS.md](AGENTS.md) for mandatory continuity and signing
rules, [PROJECT_STATE.md](PROJECT_STATE.md) for the current handoff and
[BUILD.md](BUILD.md) for local commands and toolchain details.

## 1. Prepare and review

- Read the current project documents, inspect main HEAD and identify the
  exact code commit used by the latest Android build. Keep successful release
  refs immutable; do not confuse a docs-only HEAD with the built source.
- Create a fresh source tree from the SHA-256-verified upstream archive using
  `prepare.py` and apply the public `overlay/`. Review the affected files and
  retain source/asset notices. Do not copy private reference data, game archives,
  signing material or whole original scene placements into the public overlay.
- Modify the authoritative overlay, not only a transient prepared directory.
  Re-materialize or synchronize the changed files into the clean test tree.
  Preserve versioned file formats, catalog IDs, native simulation and separate
  release/debug export locations.
- Review technical changes against the shared renderer and world contracts
  below. Add tests for changed logic, including type, bounds and edge cases.

## 2. Current technical contracts and source map

| Area | Source / contract |
| --- | --- |
| Scene, world and rendering | `overlay/Source/engine/render/first_person.cpp`, `first_person_scene_world.hpp`, `first_person_world.hpp`; one scene/geometry/material representation; Vulkan direct with CPU/native reference/fallback. |
| Isometric projection | `first_person_iso_projection.hpp`, `first_person_world_probe.hpp`, `shaders/fp_world.vert`; shared orthographic projection and inverse ground picking; native tile-based navigation in ISO 3D, free continuous movement in FPS. |
| Architecture | `first_person_architecture_catalog.hpp`, `first_person_architecture.hpp`, `first_person_architecture_editor.hpp`; stable independent catalog IDs, common placement/scale/rotation and persistent authoring state. |
| Collision | `first_person_architecture_collision.hpp`; transform model faces and rasterize navigation occupancy within actor height; use shared generated source ownership and convex footprint overlap to suppress conflicting procedural scenery and clip mixed native fallback contributors; preserve visible fallback and protected native cells. Detached Blank Canvas remains bounds-only. |
| Architecture packing | `overlay/tools/architecture/pack_local_architecture.py`; verify standalone asset provenance, catalog metadata, dimensions, stable IDs, attribution and output hashes. |
| Android exports | `ExportIdentity.java` and `tests/ExportIdentityTest.java`; separate public/debug paths, preserve package ID and saves. |

All renderer header and shader filenames in the table are relative to
`overlay/Source/engine/render/` unless a different path is given.
Use a single source of truth for transforms, native navigation and scene
ownership; do not introduce backend-specific duplicated world construction.
ISO 3D V1 has a fixed orthographic view; exact roof occlusion and elevated
surface picking remain planned rather than asserted complete.

## 3. Host validation

With a C++17 compiler and assertions enabled, from the prepared source tree:

```sh
for t in first_person_world_core_test first_person_scene_test first_person_world_probe_test; do
  c++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource "test/$t.cpp" -o "/tmp/$t" &&
  "/tmp/$t" || exit 1
done
```

From the public overlay repository root, run the Java export test:

```sh
test_out="$(mktemp -d)"
javac -d "$test_out" \
  overlay/android-project/app/src/main/java/org/diasurgical/devilutionx/ExportIdentity.java \
  tests/ExportIdentityTest.java
java -cp "$test_out" org.diasurgical.devilutionx.ExportIdentityTest
```

Check changed shaders, actual Android compilation and package contents
separately. Host tests establish only their tested contracts.

## 4. Pin CI and produce the matching Android artifacts

1. Commit reviewed source changes to the public repository. Set the build
   versionName/versionCode and preserve the application ID. Record the full
   code commit SHA. Docs-only updates do not increment the version or move a
   pinned release build.
2. Refresh the maintainer's restricted release manifest for that exact public
   commit: hash every materialized base, overlay and notice file, check the
   prepared file count and compute the deterministic sorted path/SHA-256 map
   digest (compact canonical JSON). Update every pinned source reference in
   CI consistently; reject mismatches.
3. In the restricted release CI, checkout the pinned public commit, validate
   it and materialize the reviewed source against the manifest; run all host
   tests again and archive the exact prepared source. Install the pinned JDK,
   SDK, NDK, CMake and build tools described in BUILD.md.
4. Collect matching dependency source and notices with the actual native
   release build and redistribution packaging tool. Build the ARM64 release
   APK, sign it using the existing permanent public signing key and verify the
   finished APK. Never sign with a replacement or temporary key.
5. Verify the APK ZIP integrity, Android package/version, arm64-v8a native
   libraries, catalog bytes and attribution, dependency notices and engine
   notices. Reject bundled proprietary game archives, source-scene model
   archives, signing material or private artifacts. Review any added assets
   against their licenses. Produce checksums for the APK, exact source and
   redistribution kit.
6. In an independent CI job, rebuild the recipient kit offline against
   its packaged sources, modify the relevant statically linked LGPL libraries,
   and verify both relink markers in the rebuilt native library. A successful
   APK compilation alone is not the public redistribution gate.
7. If a step fails, inspect the first actual error, fix the authoritative
   source or release procedure, add regression coverage when feasible, and
   pin a fresh corrected CI input. Do not promote incomplete artifacts.

## 5. Signing and upgrade acceptance

**Always reuse the exact public signing key from 0.1.** Only the existing
maintainer-controlled release signing workflow can produce production updates.
The certificate is public, not a substitute for the private signing key.

```sh
openssl x509 -in signing/DevX-Helys-Engine-public-signing-cert.pem \
  -outform DER | sha256sum
"$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --verbose --print-certs \
  DevX-Helys-Engine-VERSION-ARM64.apk
"$ANDROID_HOME/build-tools/35.0.0/aapt" dump badging \
  DevX-Helys-Engine-VERSION-ARM64.apk
```

Require the expected SHA-256 certificate digest:
`ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a`.
Verify the candidate key matches before invoking the signer, and require the
same verified APK signer digest after signing. Also require application ID
`org.helys.engine`, the intended increasing versionCode and matching versionName.
If recovery or signing fails, stop and recover the original private key; do not
generate another. Never reveal a private signing key or its recovery secret.
The maintainer must test an in-place Android update from the previous release
and confirm saves/configuration survive; never ask testers to uninstall as
a workaround for an unexpected signature mismatch.

## 6. Archive, diagnostics and handoff

- Verify the signed APK and matching source ZIP, recipient kit,
  SHA-256 file and public certificate against the exact successful build job and code
  commit. Archive the independent relink report separately when it succeeds;
  it is required for public release, not private maintainer testing. Keep a restricted backup of the exact source overlay and current
  documentation plus the verified artifacts. Verify archive integrity and hashes
  after upload. Preserve existing backups and prior release pins.
- Provide the standalone APK directly to the tester, verified and unmodified;
  record exact build/run/artifact ID and source SHA. Do not substitute an older
  APK or present queued CI as a successful build.
- Test on Android ARM64: in-place update, startup, native gameplay,
  FPS/ISO/2D view switching, movement/collision, model placement and transform,
  save/reload/delete, public export and diagnostics, GPU and CPU reference
  paths. Record device and measured evidence rather than inferred runtime
  success.
- Update PROJECT_STATE.md now, including pending checks and next action.
  Keep BUILD.md, DEVELOPMENT.md and ROADMAP.md current as their contracts evolve.
  Public docs describe present implementation and agreed future work;
  do not bring in past private experiments.


Release catalog validation: the Android built-in ARC1 is loaded directly from the packaged asset manager (not generic asset search), checked against the expected byte length/fingerprint/model count, and reported by ARCH BUILTIN. The CI package check still validates the cryptographic catalog SHA-256. Custom import routing remains future work; do not silently substitute an old override.


0.4 runtime contracts: `first_person_view_controls.hpp` defines the isolated
3D perspective / legacy-mode state transitions and normalized UI cutout
conversion. Camera preference persists across visits to legacy reference.
The Android activity publishes the display's safe horizontal fractions;
World Editor drawing, map and hitboxes use identical logical bounds.
Authored architecture rasterization adds conservative projected-face / tile
intersection to the center-radius test; generic props retain the original
sampling, and native protected interactions are preserved. Regressions cover
shifted thin walls, reversed winding, door/interior clearance, diagonal
walls, elevated geometry, view transitions and safe-area scaling.

## 0.5 technical contract (candidate)

- `first_person_view_controls.hpp`: use world-space yaw and native direction
  mapping (SouthEast = +X, South = +X/+Y); normalize the eight sectors and snap
  on FPS -> ISO only. Defer standing animation change until current native
  action ends. Preserve the authoritative player tile and reset free-motion
  interpolation when leaving/entering FPS.
- `first_person_architecture_collision.hpp`: preserve original supercover
  for diagnostics, split generic prop tile occupancy from authored center
  occupancy and store actor-height projected polygons in local spatial
  buckets. FPS checks the continuous player circle; ISO/native pathfinding
  checks center-to-center edges (cached per rebuild). Native solid/interactive
  cells retain authority; do not artificially open a named door by coordinates.
- `first_person_glb.hpp`: strict bounded GLB parser, static active scene
  transforms, indexed triangles/UV0 and max five base-color materials;
  embedded PNG decoder callback uses existing SDL_image and palette.
  Custom models append into 32 reserved IDs after the verified built-in ARC1
  entries and never participate in automatic architecture fitting. Local
  immutable slot files and name markers preserve identity; missing slots
  render no mesh. Invalid inputs never modify an existing slot.
- Android `DevilutionXSDLActivity`: selected GLBs via ACTION_OPEN_DOCUMENT,
  private SHA-256 named inbox, bounded copies and REFRESH. Native code uses
  config-path cache; Windows resolves Documents and provides desktop editor
  F12. See MODEL_IMPORT.md. Do not bundle user GLBs in release artifacts.

## 0.6 surface technical contract

- `first_person_surface.hpp` owns the explicit grid, surface collision
  decision and atomic-read metadata contract. Legacy tile art is not enough
  to identify water. `first_person_scene.hpp` and the terrain cache consume
  the same surface type, with height in the terrain capture stamp.
- Ground/bridge at z=0, recessed water at z=-0.30; terrain side faces generated
  at height differences. Existing mesh collision still applies. Navigation
  remains 2D topology with surface properties, not stacked level physics.
- User paint actions on the town ISO editor save a separate config file;
  disallow protected/occupied tiles, keep original save identity. Native 2D
  collision and pixels remain reference. Native fallback collision applies
  only to represented fallback or protected gameplay. CPU depth remains flat.
- Inspect ARCH BLOCK QUERY reasons; near-player query logs are rate limited
  and do not alone prove a specific attempted move. Device test from both
  ends of an original bridge, water sides, repaint/deletion/reload and walls.

## CI handoff (maintainer preference)

Once an Android build is triggered, report the exact GitHub Actions run link and stop. No periodic CI polling or status checks. Resume checking, failure diagnosis, signing/relink verification and artifact delivery only at the maintainer's explicit request. The workflow continues independently; stopping monitoring does not cancel it.

When the maintainer explicitly requests the APK, a successful signed ARM64 build may be delivered privately for internal device testing before the independent LGPL relink finishes, provided package identity, permanent certificate, catalog/notices, exact corresponding source, recipient kit and all checksums are verified and the matching materials are retained in restricted backup. Mark it **internal test APK — relink pending**; do not publish or promote it to a verified release until the relink succeeds. Deliver the actual standalone `.apk` directly and persist it in the maintainer's Library. If the build itself has not succeeded or any required integrity check fails, provide status and Actions URL only. Never re-sign, substitute another build, or poll CI. Check the relink only on explicit request; archive its result and update the status separately.

## Helys attribution release gate

The approved project notice is `HELYS-NOTICE.txt`, with identical overlay
and Windows resource copies. The existing Show Credits view prepends the
project attribution while retaining all existing credits. The Android Gradle
notice task and the redistribution collector include the full notice.

Before building, run `python3 tools/verify_helys_notice.py` in the prepared
source tree. Add the post-package verification to the next pinned Android CI
workflow after package checks and before artifacts are uploaded:

```sh
python3 tools/verify_helys_notice.py --apk /path/to/signed.apk \
  --source-zip /path/to/exact-source.zip --kit /path/to/redistribution-kit.tar.gz
```

For a Windows ZIP distribution also pass `--windows-zip /path/to/package.zip`.
These checks compare the actual notice bytes to the prepared original. Do not
distribute if any checks fail. Preserve exact prior source and binary pins.

## 0.7 3D navigation ownership

Separate rendered reference imagery from actual generated geometry. In the
prepared single-player 3D town, the surface resolver does not fall back to
legacy static solidity merely for a visible reference contributor. Retain
mesh-derived blockers for generated procedural objects and authored models;
only actual transition guards can retain native static flags. Actors and
solid objects are checked independently and are not cached as static geometry.
ISO sweeps the same radius against scene base cells and authored geometry
between tile centers; continuous FPS checks its actual fractional trajectory.
Native corner vetoes are bypassed only in the active supported 3D scene.
Floor material selection is independent of movement policy. Native 2D and
unsupported levels remain untouched. Host tests establish generic behavior,
not the reported exact handset doorway or full native compilation.

## 0.8 bounded height-navigation contract (candidate)

`ArchitectureCollisionGrid` retains authored full faces in spatial buckets alongside the existing projected occupancy. Flat faces with positive support elevation no higher than `ArchitectureMaxStepHeight = .30` are considered for foot support within the actor circle. Body clearance uses the support-relative .06..1.1 interval; ceiling faces above the original interval can therefore block a raised actor. Generic non-authored props retain their original base occupancy. No arbitrary solid-face removal, location-specific exceptions, or stacking. Ground height returns to zero after leaving the low support. The same `Fits` query drives ISO centered destinations/edge sweeps and continuous FPS movement; native 2D, water and real actor occupancy are unchanged. The perspective eye is relative to the foot datum and the ISO actor billboard uses that datum. The current implementation is a bounded contact/snap approximation, not gravity, ramp interpolation, general stairs or full capsule physics. Validate render/collision parity and roof/actor clearance on real device. Full validation and source pin are required before the 0.8 release workflow.

Full prepared-source host evidence: all three C++17 contracts and Helys source attribution passed using verified 0.7 source and exact candidate blobs. Java export contract passed with local JDK 21; pinned CI JDK 17 and Android native compilation still pending.

### 0.8 visual step easing

The shared local-player presentation state uses a 130 ms cubic smoothstep from
its displayed value to the current authored support height, with elapsed SDL
milliseconds, retargeting from the displayed value and no overshoot. Collision
always uses the exact support/body interval; presentation is not an input to
movement or native occupancy. FPS uses the eased eye in CPU and GPU view data;
ISO uses the same eased local-player billboard elevation. First sample after
scene preparation, level change, legacy mode, stale gap (>250 ms), or teleport
(>2 tiles) resets immediately. Continuous 3D switch preserves the state.
This is not ramp physics or stacked floors; near ledges the visual feet can
briefly differ from the physical foot datum during the easing. Physical runtime
acceptance and route around the NPC remain pending. Host tests are not a native
Android build or handset test.

## Actor Workshop — deterministic recipe reconstruction (approved 2026-12-20)

Status: planned architecture, not implemented in 0.9.4. Carve once, save the recipe and local model, share only the recipe, reproduce locally on each user's installation.

- Author selects a native actor/action and calibrated sprite views from their own lawful local game data (or licensed external inputs). Workshop records ordered carving, volume edits, smoothing, remeshing, scale/anchor, texture projection and later rig/animation operations as a versioned declarative recipe. Preview and save the generated model locally; replay the recipe from clean inputs to verify it reproduces the authored result.
- Distribute only reviewed operation parameters, stable actor/action IDs, input fingerprints, generator/schema version and deterministic seed. No embedded sprites, textures, complete mesh/vertex dumps or encoded model payloads. Recipes require separate provenance/licensing review; this architecture is not a legal clearance.
- At first encounter in supported 3D presentation, resolve the matching recipe and input fingerprints, deduplicate a bounded asynchronous generation job, continue rendering the native sprite while processing, then publish the validated local mesh on a safe render boundary. Preserve native actor identity, simulation, collision, action/frame timing and legacy 2D. Missing, invalid or mismatched recipes/inputs, cancellation, budget exhaustion or generation failure retain sprite fallback.
- Persist generated models locally (GLB or validated internal cache); key by actor/action, input hash, recipe hash, generator version and output settings. Atomic writes, bounded storage, validation and targeted invalidation on recipe/input/version changes. No automatic upload of generated assets. Same inputs and version must reproduce canonical geometry; cross-platform determinism must be tested rather than assumed.
- Recipe parser uses allowlisted operations, strict schema and numeric/resource limits; no executable scripts or arbitrary file/network access. Keep GPU uploads on the render-safe path. Generic synthetic fixtures for public tests.
- Implementation order: actor catalog and calibrated pose extraction; operation recorder/replay and local model save; deterministic refinement and recipe validation; first-encounter asynchronous cache integration; texture projection; rigging/animation and native phase mapping. Test replay equivalence, cache hit/invalidation, corrupted inputs, concurrent encounters, fallback, frame pacing and both 3D views. Rigging and complete animation are later gates, not existing capabilities.

## 0.9.5 Actor Workshop — staged implementation and recovery checklist

Approved workflow: an author sculpts once in the Workshop with original or appropriately authorized input; the engine records the procedure automatically. The author and other players run the same generic generator. The recipe is the source of truth; preview meshes/caches are derivable and local only. Do not hand-author game-specific reconstruction recipes or bundle third-party models/sprites. Use synthetic fixtures for all public tests.

1. **Portable sculpt core:** bounded 3D scalar field, normalized stroke centers and radius, CARVE / ADD / SMOOTH, fine/medium/large reference radii 1/3/6 voxels at 64 cubed, strengths 25/50/100%. Start with 64 cubed; deterministic replay, undo/redo via the active stroke prefix, clear/reset, strict versioned declarative format. Fixed-point parameter quantization; resolution-specific output is allowed to differ. Check order, branch-after-undo, invalid inputs, deterministic output at the same profile and equivalent coarse shapes at different profiles.
2. **Workshop interface:** detached lab camera, select tool, size/strength, aim at a surface, apply one stroke at a time; update geometry on edits only. Undo/redo and reset. Save recipe to a local controlled path, reload and verify replay; preserve scene restoration. A synthetic calibration form is the first fixture; generic external asset import/calibration and texture/rigging have separate later gates. No edits to native actor state or assets.
3. **Runtime generation:** load validated recipe/input fingerprints, use one shared evaluator for preview and runtime, queue off render thread and deduplicate, keep native/original fallback until valid custom result; atomic versioned local cache keyed by input, recipe, generator and settings. Clamp memory/CPU work; no executable recipe operations. Test failures and cache invalidation before runtime bindings.
4. **Quality selector:** 32/64/128/256 cubed candidate presets, benchmark memory, build/remesh time and render budget, choose a bounded supported resolution automatically or allow manual override. 256 cubed is a later feasibility gate, not promised on Android. Output independent polygon/LOD budget. Same profile reproducibility, cross-platform tests; different profiles approximate the same authored proportions, not bit-identical meshes. No per-frame regeneration; no online download. Use conservative settings and background generation with fallback.
5. **Internal release:** test portable C++ and Java, exact source pin and notice verification, package identity / permanent signing, CI and restricted backups. VersionCode 14 only for actual 0.9.5 candidate. Send Actions link once and end turn; do not monitor. Independent relink before public promotion. Record completed phases, unfinished items and exact resume point in PROJECT_STATE.md after each checkpoint.

## 0.9.6 Actor Catalog procedure

Generate a single original abstract input using eight calibrated views, edit and SAVE RECIPE. GENERATE replays the matching per-input recipe, NEW starts fresh. Android SAF imports bounded AWINPUT1 masks; the native parser validates canonical fingerprint and all views. Portable tests cover seed identity, cross-resolution replay, wrong-seed rejection and AW1 compatibility. Three C++ portable tests, notice verifier and Java export identity checks passed; native Android compile/sign and handset interaction remain pending. Do not equate static hull generation with an animation working set or runtime actor binding.

## GitHub = Drive backup: repeatable recovery procedure (2026-12-26)

For every declared coherent GitHub checkpoint, mirror it into the maintainer's
restricted Google Drive backup directory. GitHub checkpoint = Drive backup.
Document progress continuously, but do not make a new Drive backup for every
intermediate edit or experimental commit. At the checkpoint record the exact
commit and verify its corresponding backup before closing the milestone. If
source, CI and release artifacts are unchanged, reference their exact hashes
and previously verified, immutable Drive files in the new checkpoint manifest;
archive the new Git history and documentation rather than duplicating bytes. Capture a full-history Git bundle (all heads and tags),
exact ref list, checked-out documentation, and the prepared source archive with
its canonical per-file SHA-256 manifest. Keep the corresponding private CI
workflow/materialization manifest as a separate owner-only recovery package;
exclude all credential values and private signing files. Store the encrypted
permanent signing key and its recovery material separately. Archive existing
release artifacts along with their checksums, and preserve the prior package.
Do not treat a partial, local or uncommitted source tree as a release: archive
WIP separately with its base SHA and a clear statement of which tests ran.

Before marking the backup complete, verify the Git bundle can restore refs,
extract the source to a clean directory, compare every file to the CI manifest,
check archive integrity and SHA-256, then confirm the uploaded bytes and
owner-only access using Drive metadata. Restore the signing key independently
and check the certificate and a test signature. If a backup is unavailable,
report it explicitly rather than assuming it exists, and withhold promotion.
Record source SHA, CI pin, relevant version/build and backup filenames in the
handoff. Never run CI just to synchronize documentation or backups.

## External-memory handoff and current gate (2026-12-26)

Before every handoff, reconcile main documentation and capture decisions,
implementation details and locations, reproducible commands, known failures,
separate host/CI/device verification with evidence, unfinished work, and the
next concrete action; identify ambiguities rather than guessing. Restore the
current state from these documents and exact source pins even in a fresh AI
session. Finish and validate Actor under the existing ROADMAP before applying
Two Fronts. Its archived WIP is not approved to merge or build. This gate
changes sequence only, not the existing Actor technical scope.

## 0.9.7 Actor generic conversion checkpoint

Files: first_person_workshop_cache.hpp (bounded private geometry cache and
worker benchmark), first_person_workshop_texture.hpp (local color sidecar
validation and static indexed cardinal UV projection), first_person_workshop_diagnostics.hpp
(cumulative operation/outcome totals), first_person.cpp (Android catalog queue
and render-thread result publication), ActorWorkshopInput.java and
DevilutionXSDLActivity.java (bounded SAF transport). Keep worker isolated from
native simulation, SDL/JNI and renderer; publish completed selected meshes only
on the main thread. All generated shapes stay local. Use the same input schema
and retain AW1/AW2 replay compatibility.

Animation follow-up: collect the entire set of authorized frame inputs before
generation, common calibration and anchor, stable action/frame mapping with
native timings, bounded queue and per-frame cache, validate correspondence or
shared topology before runtime playback; missing/failed sequence keeps native
billboards. Do not equate independent frame hulls with a coherent animation.
Do not start Two Fronts before accepted Actor milestone.

Tests: existing three C++17 host contracts with -O2 -Wall -Wextra -Werror,
including cache hit/miss/corruption/key/profile and color mask projection,
schema 10 aggregate/event checks; Java ExportIdentityTest and new
ActorWorkshopInputTest (calibrated row order, invalid views, RGBA sidecar).
CI also compiles actual Android Java/C++ and signs via permanent key.

Canvas test policy: preview geometry is temporary, separated from future gameplay cache. Retain the report for correction; reset preview cache on next Actor Lab entry after worker completion. Production first-encounter generation/replay and native Canvas spawned actor benchmark are not yet bound.

### Live native actor bench acceptance

0.9.8 candidate: the separate native QA bench links the Actor Workshop
catalog to actual sandbox spawn/playback and draws only tracked actors and
their native effects over a presentation-only grid. See ACTOR_WORKSHOP.md
for entry, controls, isolation, limits, and acceptance procedure. Source:
`overlay/Source/engine/render/first_person.cpp`, diagnostics schema 11 in
`first_person_auto_diagnostics.hpp` and `first_person_workshop_diagnostics.hpp`.
Native spawn identity uses active slot + drop seed + level type to avoid
showing unrelated recycled slots. Camera controls must not move the ordinary
player; existing QA isolation and native collision remain authoritative.
Monitor completed frame gap and native mode/frame, not just average FPS.
Regression contract in `overlay/test/first_person_world_probe_test.cpp`
checks isolated frame totals and native operation counters across event
rollover. Android compile and physical device acceptance remain separate gates.
