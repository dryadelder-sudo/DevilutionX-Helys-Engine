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

## Transitions, live lighting and liquid surfaces — WIP 2026-12-28

## 2026-12-29 — Win64 reference-test stack fix (WIP)

Windows CI run 52451601696 compiled the reference executables and passed all 19 math checks plus world core, but failed in `first_person_scene_test` with Windows exception `0xC00000FD` (stack overflow), before compiling the full engine. Split independent fixture groups into non-inlined functions; preserve every assertion and the live light/shore tests. Set the MSVC scene-test-only linker stack reserve to 8 MiB; game executable stack and CI gates are unchanged. Windows fork will pin this source, including fragment lighting, town probes and liquid changes; native acceptance still pending. No Android CI requested.


## 2026-12-29 — Vulkan source lighting and liquid integration (WIP, no release)

- Parent: `11e792800989362f0d7350c140273cd016dce403`. Windows fork pin intentionally unchanged; no new Android/Windows build dispatched.
- Fragment-level source light-grid sampling, palette-row selection, world position, ordered dithering and CPU reference path. Resident and nonresident geometry share the live field; light changes need not rebuild geometry.
- Town: bounded warm local light probes from admitted building geometry (inn, smithy, church), actual triangle opening checks, indexed nearby lamps and subtle flicker. This is an approximation, not complete Kayo interior visibility, glass/emissive masks or dynamic occlusion.
- Recessed liquid surfaces now animate UVs and bank wet bands, without changing collision. Generic downward spiral backing/shaft corrected; existing kit stair selection retained. Exact special-transition geometry/orientations and shoreline silhouettes remain to be verified across all themes.
- Verification: standalone C++23 first_person_scene_test passed, including live CPU raster, opaque black, resident/nonresident host material packing, field interpolation, opening probes and liquid phase cases. Both material shaders compiled to SPIR-V with shaderc. No full native build, real Vulkan frame, Windows/Android runtime or device memory/performance validation; full source dependencies unavailable in local overlay. Drive mirror not verified.
- Next: verify every theme/transition and town light against in-game reference, improve window-specific masks/interior occlusion, verify curved/agitated shore geometry; measure atlas and fragment cost on Windows and Android before release.


Parent `76b138214dcc637770414d94584aac0bcbbe6288`. Source stairwell mesh admission is independent of secondary pillar/prop admission; the primary terrain only opens non-native stair apertures after the stair transaction succeeds. Native-stair detection commits ownership only after a valid flight and avoids duplicate triggers. Existing community kit stairs take precedence, with a generic straight/spiral flight using source Stone/Wood/Wall mip and light rows for other valid native transitions, and old native visual fallback if admission fails. Trigger, collision, movement and native stair rails remain authoritative.

Source dungeon light now samples the same current interpolated light grid per face for terrain, static meshes, imported stairs and animated object replacements; source signed surface bias is applied and clamped once. Native sprites, town palette/presentation and gameplay lighting remain unchanged. Flat cave/crypt liquids are recessed visually, bounded by exposed banks (no internal banks or transition holes), maintain native live indexed surface material/palette identity, and cave pools receive the source glow bias and continuous world-space UV noise. Runtime material gaps use nearby opaque indexed texels first. A failed runtime material group falls back to source generic material without losing unrelated successful groups. Existing Hell floor/blood-top handling and town water/bridge path retained. Diagnostics add source stair admission result and runtime material fallback counts.

Host checks: freshly compiled fp_dungeon.cpp and fp_helys_bridge.cpp, linked and ran primary terrain and upstream bridge regressions (all active CHECKs): two connected recessed liquid tiles, no internal bank, shared warped UVs, protected floor opening, signed bias bounds and per-face light selection, straight up/down both axes and orientations, spiral bounds, full source-mip/direct-scene admission, plus previous primary terrain and runtime material batching checks. first_person.cpp C++23 syntax passed. No platform CI/build dispatched; Windows pin and release/signing unchanged. No real-level runtime, shader rendering, or performance validation, and no verified Drive backup for this intermediate WIP. Remaining parity gaps: authored town interior/lamp/window-light pipeline, large-triangle per-pixel source lighting/shadows, exact source stair model/visual coverage and continuous animated/ragged pool shoreline fidelity; verify real levels and then Windows/Android acceptance after explicit build request.

## Town building and decoration composition — WIP 2026-12-28

Parent `1da72070eb947c44abbd3a0995b328b8b144af55`. In `overlay/Source/fp/fp_helys_bridge.hpp` and `overlay/Source/engine/render/first_person.cpp`, town composition now retains authored placements, admits unrelated imported landmark/decoration models against existing claims, then detects house footprints once and tries actual house models first. Rejected footprints reach Kayo's generic convex geometry producer; if its material admission fails, accepted model houses remain and uncovered cells keep native presentation. Duplicate and protected claims are rejected; native gameplay/collision, water/bridge exclusions, native foliage, old-generator lock, whole-world precedence and shared Vulkan scene are retained. Diagnostics separately count landmark models, fountain/cauldron decorations, imported houses, procedural houses and uncovered foundations. Other scenery (trees, rocks, barriers) remains native, not full Kayo parity.

Host checks: freshly compiled fp_buildings.cpp and linked automatic town regression (active CHECKs; empty catalog, mixed budget admission, fallback failure retention, unique claims); actual four-pack test passed (13 landmarks including two decorations; conflicting prior ownership rejected, other models retained); first_person.cpp syntax passed. No full engine, native level or device verification. Windows source pin unchanged, no Android/Windows build dispatched, no release/signing changes. Drive checkpoint backup remains unverified; this is an intermediate WIP. Next: independent generalized scenery/decor production, actual-level ownership/visibility checks and dungeon secondary geometry, then native acceptance.

## Dungeon primary terrain decoupling — WIP 2026-12-28

Primary terrain now admits independently of rejected secondary source structure batches; native transition ownership and non-native stair backing protected. Native acceptance on actual levels remains open; remaining geometry placement, stairs, materials and lighting are independent tasks. No build dispatched.

## Current WIP terrain checkpoint — 2026-12-28

Primary terrain: independent town-ground admission, protected transition holes, corrected chamfer-edge culling and material propagation, expanded bounded whole-level batching with active synthetic contract tests. Source dungeon/architecture admission and native Windows/Android runtime acceptance remain open. Next test level/theme coverage; subsequent prop placement, specialized transitions, lighting and liquid fidelity are separate work. No new build requested.

## FPS ranged locomotion and Windows Vulkan candidate — WIP 2026-12-28

Parent 61d23f0760d15172853a514a34034642fc728607. Local, single-player FPS only: bow and firearm movement now commits collision-checked native tiles during PM_RATTACK without restarting the attack or changing its facing/target; movement plus held attack requests the normal attack at the permitted native animation boundary. ISO/2D, multiplayer, melee, spells, native clocks, weapon costs and damage remain unchanged. No altered game assets or gameplay maps. Community FPL model textures now use RGB-average packed mip chains through the existing CPU/Vulkan per-face filter flag (normalized square base capped at 256); the FPT source-terrain path retains original dimensions. All native door types now eligible for source door mesh, cave gates use an original generic lattice; crypt sarcophagi use the existing split mesh path. Imported Hell rib cages now render at upward stairs and the descending full mesh is vertically aligned using the cage's original floor datum. Admitted non-protected torch stands use the supplied kit. Source stair admission already excludes native ownership; no broad legacy generator unlock. Remaining differences: exact town prop/room lighting pipeline, full source stair geometry and model dimensional/lighting parity; real device acceptance pending. Host movement policy and Kayo binary/material contracts passed, including 38,267 filtered landmark faces and 13 synthetic landmark instances. C++23 syntax checks on changed runtime modules passed. BUILD-WINDOWS.ps1 now includes portable Kayo/model and motion policy tests, forced copied assets, exact six-pack hash verification and Helys attribution; no Android workflow or release pin change. A separate restricted Windows x64 Vulkan development CI candidate is authorized, not a public release; build and real game evidence pending. Independent Drive checkpoint backup still pending.\n\n## Kayo kit runtime placements and interactions — WIP 2026-12-28

Parent 16ad93eb0f85b3a741510d8d6504fbe9b76be8de. All four original community model packs remain packaged unchanged. FPH voxel conversion now coalesces shade steps only if the triangle budget requires it; a valid FPM catalog survives a malformed optional voxel fallback. The runtime binds named community landmark transforms to witnessed live-map cells, preserving raw model bounds and UVs, with generic remainder fallback. Cathedral kit doors follow the native door swing; sarcophagus body/lid follow the native object animation frame. Imported straight cathedral up and Hell down stair meshes are fitted to live stair spans; other stair variants retain the existing fallback. No gameplay map, triggers, inventory, collision policy, weapons, HUD or town sky replaced. Host regression with actual packs passed: six FPH models, six FPM models, 13 landmarks, 12 geometry kit records; all 13 landmark transforms accepted on a synthetic 112x112 grid (724 claimed cells). C++23 syntax check of first_person.cpp, fp_helys_bridge.cpp and fp_dungeon.cpp passed. No Windows native compilation, shader/game/device test or CI dispatch performed; actual alignment, collision, interactive visual behavior, other kit geometry and complete parity remain unverified. Windows x64 Vulkan next; Android paused. Do not promote WIP as a release; independent backup pending.

## Community model packs — WIP 2026-12-28

Base source c7737e1c282653817d790f38e844f071635133e7. Four upstream model files are now included under overlay/assets/kayo/ as exact Git blobs; independent SHA-256 and source revision in MODEL_PACKS.md. All four binary formats inspected to EOF. Required CMake package entries on supported platforms, original CREDITS retained. FPL2 material-only record handled separately, runtime town uses house catalog and textured landmark candidates, cathedral pillar path uses dungeon kit; no claim of authentic per-landmark selection, door/stair/sarcophagus animation, fountain/cauldron placement or complete dungeon parity. Editor slot capacity expanded without renumbering existing slots. Vulkan direct, native gameplay authority, existing weapons, Horizon/HUD and town sky maintained; legacy generators remain locked. No native compile, shader compile, runtime/device test, build or CI dispatch. Windows Vulkan build is next requested; Android paused. Do not promote or archive this WIP as a release; independent backup remains pending.

## Source material filtering and bundled scene admission (WIP)

Dynamic source mip chains and per-triangle filter flags for direct structures; optional independently authored per-type world packs automatically load with layout/ownership validation. Remaining: real asset inputs and specialized model placements, stair-overlap handling, per-pixel source lighting, GLSL compile/game/device evidence, verified backup. No CI.

## Optional model-format integration (WIP)

FPH1 and FPM1 readers, shared editor/scene input, optional packaging, FPH/FPM proportion-fit on detected generic footprints; FPL1/FPL2 placement via KWP/KWK. Independent model data and authored placement rules not included. Native game build and device validation pending.

## Native binary input (WIP)

Original 33-material FPT1 dungeontex.bin active; palette-free full-index Hell sky KSC1 bin active; legacy split-pack reading retained. Local authorized FPL imports supported. Remaining source specialized stairs/overlapping transitions, runtime/device acceptance and verified backup; no game build/CI.

## Source admission hardening (WIP)

Added source procedural Hell spine columns, catacomb scaffolds, cave shoring and selected stair frames; protected native interactions filtered before claim, bounded batch splitting and detailed source admission diagnostics. Host synthetic contracts pass. Remaining: source specialized catacomb stairs/model-based transitions, exact special-surface/light fidelity, runtime/device tests and verified backup. No game build/CI.

## Source ground / transitions / special material progress (WIP)

Generic source stairwells for non-overlapping native transitions, town source ground with editor banks, and source-selected runtime special floor materials are wired. Two isolated synthetic host contracts passed. Remaining: specialized transition meshes (including overlapping native transitions), source liquid/per-pixel lighting fidelity, runtime coverage, device tests and verified backup. No game build/CI before explicit authorization.

## Runtime source snapshot and lighting (WIP)

Source light interpolation now feeds indexed rows per triangle and source attempts regenerate on world edits. Remaining: full transitions, liquids/special surfaces, town and runtime/platform validation, upstream per-pixel lighting. No build/CI.

## Cave corner / wall material progress (WIP)

Source cave diagonal corners, crest alignment and wall material bands now wired. Remaining: stairs, liquid/special surfaces, lighting parity, town terrain and runtime/device acceptance. No build/CI.

## Primary dungeon terrain ownership (WIP)

- Source-classified generic floors, ceilings, walls, low tops and door apertures now enter the same shared scene as source structures; validated source admission bypasses native terrain casting.
- Remaining: transition meshes and floor holes, liquid/special surfaces, cave chamfers, wall bands, per-surface lighting, town terrain, runtime admission and device tests. Full parity not established. No build/CI until authorized.

## Automatic town source integration (WIP)

- Source footprint detection and original wall/roof generator connected to
  runtime semantic collision input. Local KBT1 now optional, not required.
- Remaining: real map admission/coverage, asset validation, platform build
  and visual/device tests; exact stock art/placement parity not provided.
- No CI or release pin change until explicitly authorized.

## Expanded upstream source paths (WIP)

- Five dungeon themes have active generic source structure paths; common
  renderer and native gameplay preserved. Optional local authored town recipe
  has a direct Kayo wall/roof generator with a tested parser.
- Remaining: real prepared asset inventory/full-renderer/device evidence,
  complete surface/transition fidelity and an authored town layout if needed.
  No exact stock scene or original asset reconstruction; legacy locked.
- No Android/Windows package or CI until maintainer explicitly authorizes.

## Active upstream source integration (WIP)

- Actual Kayo source modules integrated in CMake; original cathedral/crypt
  arch/pillar producer feeds Helys shared CPU/Vulkan scene with baked light rows.
- Remaining: full generic surface and geometry contracts for other themes and
  town, current asset tree verification, full platform compile and device test.
- No extra external game material, no release build or pin change; legacy locked.

## Actual upstream world modules staged (WIP)

- Original permitted world source transferred to vendor/kayo-world.
- Native dependency adaptation and complete scene emission remain open;
  source staging is not a new game build or a full-world renderer.

## Kayo generic geometry source port (WIP)

- Generic source geometry port: walls, floors, ceilings, pillars, flares,
  segmented arches; existing direct material/mesh converter and register
  callback wired. Portable regression passed.
- Not yet complete: authorized concrete scene source, specialized
  structures, town mesh composition and Android/Vulkan device evidence.
  Do not call this full Kayo world parity or increment the release pin.

## Linked world producer hook

- Automatic compile-time provider selection implemented and fixture-tested.
- Concrete full-world source producer and Android/Vulkan integration test
  still required. No sky/weapon/HUD changes or new release build.


## Kayo sampler improvement

- Core authored terrain: seven mip levels and ordered dithering connected
  to shared CPU/Vulkan material submission. Native shader/device test pending.
- Town and Hell sky unchanged; no BTSX or Daggerfall. Preserve Helys HUD,
  weapon/shield presentation and locked legacy generators.
- Full authored mesh scene input remains a separate outstanding task; do
  not report pixel-perfect or complete world equivalence.

## Real Kayo surface material and sky update

- Actual generic FPT1 material records now bundled for the 3D terrain
  source; CPU/Vulkan common scene consumes cathedral/caves/crypt core
  surfaces. More decorative materials await a complete authorized
  geometry provider. No copied exact game model or stock scene bundled.
- Kayo's original procedural Hell sky enabled; BTSX sky excluded.
  Existing Helys town sky and gameplay overlays retained.
- Real-world geometry and side-by-side renderer/device parity remain a
  separate unfinished gate. Keep Helys legacy generators locked.

## Direct world priority

Use authorized local Kayo-compatible world producer geometry directly under
Helys Vulkan. Generic direct quad and indexed prelit sampler bridge exists;
link a complete actual local producer and validate full coverage. Helys sky,
HUD, weapons and simulation stay. Do not label the direct interface as the
completed Kayo renderer or publish a parity build without real visual tests.

## Active world integration update

- Generic Kayo FPL2 texture path and complete local world route implemented:
  shared indexed materials, exact grid-bound scene and reusable
  tile-to-FPL mesh kit. Actual author-supplied scene/kit inputs, full visual
  parity and native device validation remain. No procedural substitute.
- Preserve native gameplay and Helys FPS weapon/actor overlays, lock
  Helys automatic mesh generation, remove Clay. Keep native fallback
  if no verified local world input is present.

## Active world direction — 2026-12-28

- Main 3D route: local Kayo-compatible world scene, shared CPU/Vulkan FPS and
  ISO3D; native fallback until authorized meshes, placements and textures
  are available. Full Kayo renderer/visual parity remains a gate.
- Helys recipe/math generator and old automatic mesh generation locked;
  retain source for later research, no player switch. Clay removed from
  active package, previous slots reserved; original editor data preserved.
- Finish Horizon FPS presence and verify eight-direction/tier hand anchors
  on device, prior to new signed CI build.

# Roadmap
 
## Next candidate — required before CI
- [x] Live town DEV generator toggle separate from preview.
- [x] Shared mathematical pitch projection and vertical look inputs.
- [x] Shared Horizon attachment and tier-independent expansion.
- [x] T3-only Event and Guardian uniques; ordinary/enchantable T1–T3.
- [x] Consistent FPS RGBA/indexed nine-phase scaling, no double enlargement.
- [x] Maintainer-approved original articulated Horizon guard in all classes and directions, using stand body rather than baked buckler.
- [ ] Native compile and shader integration verification; signed 0.9.23 candidate and device QA of FPS/ISO3D/2D.


## Current priority — maintainer decision 2026-12-26

Actor first. Resume the 0.9 Actor roadmap at the exact 0.9.6 Actor Catalog
candidate: validate the handset workflow, then address the remaining Actor
presentation, recipe workflow/runtime/cache and quality gates in the existing
roadmap; check idle/walk and native gameplay preservation, and record actual
acceptance. Do not conflate an implemented static preview with a finished
runtime actor. Two Fronts is blocked until the Actor milestone is complete
and accepted by the maintainer. Its separate integration roadmap and archived
WIP are preserved; no integration, code changes or build is approved by
this documentation checkpoint. Existing later roadmap items remain intact.

Each completed GitHub checkpoint = verified Drive backup. Document progress,
decisions, tests, known problems and the next action continuously.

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
## 0.3 — Build #3 candidate

- [x] Generated props own and release source collision cells; visible generated
  meshes contribute the shared FPS/ISO town navigation grid.
- [x] Transformed authored footprint masks conflicting procedural rocks and
  vegetation; mixed native fallback art groups are clipped by contributor.
- [x] Release otherwise invisible native static collision; protect native
  interactions, unknown specials, bounds and visible fallback blockers.
- [x] Direct Android built-in catalog loading and byte/count validation; log
  exact runtime source. Stable catalog IDs, no save or override-file deletion.
- [x] Host C++ regression tests for footprint overlap, vertical separation,
  model occupancy, foliage and stale catalog bytes.
- [x] Android ARM64 compilation/signing, package checks and independent relink.
- [x] Initial handset evidence: packaged catalog 14 confirmed; both 3D views run.
- [ ] Full device acceptance: a rear-wall collision gap remains in both 3D views.

## 0.4 — Build #4 (verified CI, handset QA)

- [x] Conservative two-sided authored wall rasterization between tile centers;
  existing generic props, protected native interactions and open interiors retained.
- [x] Independent FPS/ISO 3D perspective and 2D/3D mode controls.
- [x] World Editor display-cutout safe layout, with matching map and hitboxes.
- [x] Android ARM64 compilation, original signing key, package and independent relink.
- [x] Handset: rear-wall traversal blocked; separate FPS/ISO 3D/ISO 2D controls
  observed; 61,453 Vulkan Direct frames, no CPU fallback or Vulkan retries.
- [x] Xiaomi 15T reports a 58-logical-pixel left display-cutout safe inset.
- [ ] Doorway clearance: tester cannot enter Pepin's interior through the
  intended door. Confirm native and authored collision contributions.
- [ ] Remaining acceptance: both landscape orientations, other walls/doors,
  editor persistence, CPU fallback, in-place update with saves retained.

## 0.5 — Build #5 (verified Android CI, device acceptance pending)

- [x] One shared horizontal facing direction between FPS, ISO 3D and ISO 2D.
  FPS yaw is continuous (360 degrees); both isometric modes use the native
  eight directions. FPS -> either ISO mode snaps to the nearest 45 degrees
  in world coordinates, including wraparound at 360 degrees (e.g. 359 -> 0,
  23 -> 45, 70 -> 90). Use a deterministic midpoint rule. ISO -> FPS initializes
  camera yaw from the actor's current facing; ISO 2D <-> ISO 3D keeps that
  facing unchanged. FPS pitch is independent; strafing must not substitute
  movement direction for facing. Preserve player position and gameplay state.
- [x] Implement doorway/interior geometry-aware navigation: retain two-sided
  actor-height surfaces, check continuous FPS circle and ISO movement edges.
  Host shifted-wall, narrow-door and winding tests pass. Pepin's actual
  doorway is still a handset acceptance case.
- [x] World Editor custom model import: keep the bundled catalog immutable
  and discover/import user-owned models into a separate custom catalog.
  Android target folder: shared `Download/Models/` (Downloads/Models in
  the file manager). Use the system document picker / scoped storage and private immutable copies;
  allow choosing another folder or files
  rather than requiring broad storage permissions.
  Windows target: the user's actual Documents known folder,
  `Documents/DevX-Helys-Engine/Models/`, using the OS Documents known folder; Android picker can choose other folders.
- [x] Provide Import/Refresh in the catalog: validate supported mesh format,
  geometry bounds/counts, scale/origin, materials/textures and safe asset
  references; show errors without crashing. Initial format: static GLB 2.0 with embedded PNGs (see MODEL_IMPORT.md);
  OBJ/MTL and glTF with external textures to be evaluated.
  Imported geometry uses the existing common scene/render/collision/transform
  pipeline, appears in World Editor and Blank Canvas, can be placed, rotated,
  scaled and removed. Keep stable custom IDs, do not shadow built-in IDs,
  retain instances across reload, handle missing/replaced source files
  safely, and support local import on both platforms. Keep custom content
  out of release APKs/public repo unless explicitly authorized and licensed.
- [x] Portable C++ host tests: yaw quantization, GLB bounds and malformed input,
  narrow door, rear wall and existing geometry/material contracts.
- [x] Android CI, original signing certificate, package verification and independent LGPL relink.
- [x] Initial physical Android report: all three views run, 28,246 Vulkan Direct frames, no drops/retries/fallback. Remaining legacy-collision suspicion and water/bridge requirements recorded.
- [ ] Physical Android device: heading transitions, real doorway traversal,
  import/refresh/reload/deletion, malformed assets, and unchanged built-in
  catalog; in-place update with saves retained.
- [ ] Windows build and runtime tests (source implementation only so far).

## 0.6 — Build #6 verified Android CI: 3D surface and collision authority

- [x] Separate legacy 2D static art collision from 3D scene collision; do not
  unconditionally disable native gameplay guards. Explicitly classify
  rendered fallback geometry, authored/generated mesh blockers, ground,
  void, actors, interactive objects and triggers. Keep legacy 2D reference
  behavior unchanged. Preserve free FPS movement and tile-based ISO 3D.
- [x] Add targeted collision-reason diagnostics for rejected moves (native
  static fallback, protected interaction, solid mesh, terrain/water or
  invalid/bounds); identify residual invisible blockers before removing
  their ownership. Test entry, exit, rear/oblique walls and moving/removing
  editor objects with original generic test fixtures.
- [x] Add shared height-aware terrain/surface representation and visibly
  recessed water with banks; water impassable by default, based on a terrain
  property rather than its texture. Both 3D views use the same scene.
- [x] Bridges supply a walkable deck at terrain datum and connected endpoints over
  non-walkable water. Retain bank/water collision outside deck width;
  bank/deck-side faces rendered across the height difference. Tile-aligned
  decks can be repainted or removed and persisted independent of models;
  no hardcoded map coordinates. Generic navigation/terrain fixtures pass.
- [x] ISO World Editor pin paint tools plus bounded, atomic persistence.
  Existing art is not auto-tagged, deck remains at z=0, water at z=-0.30;
  ramps/stacked floors and exact CPU depth remain later work.
- [ ] Verify backward-compatible world editor persistence, legacy 2D fallback,
  facing, model import, and navigation; no change to package/save identity.
- [x] Host C++ tests (3/3).
- [x] Signed ARM64 CI, permanent signing key, matching source, package checks and independent LGPL relink.
- [ ] Handset QA and separate Windows gate.
- [ ] Next version: include Helys notices and credits already staged after the pinned 0.6 source.

## 0.7 — source candidate: shared 3D collision authority

- [x] Decouple retained reference art from legacy static collision in both
  3D views; reference rendering and collision are independent.
- [x] Audit and update ISO 3D pathfinding, destination and movement-edge vetoes against
  the FPS scene queries; preserve real NPC/actor collision, dynamic doors,
  triggers, bounds and surface rules. Keep native ISO 2D untouched.
- [ ] Physically test equivalent valid routes around NPCs, open doorways, rear walls,
  removal/placement of original models, water and bridge traversal. Preserve
  tile-based ISO movement and continuous FPS movement; distinguish genuine
  clearance limitations from stale legacy blockers.
- [x] Keep collision of real generated 3D props and authored models; existing
  generic mesh occupancy approximation remains, precise authored mesh edges
  stay enabled. Regression tests cover reference-only cells, actual geometry,
  live actor clearance, transition guards, water and bridge traversal.
- [x] Include staged Helys notices/credits; host C++ tests and notice source check.
- [ ] Signed CI and independent LGPL relink, then device acceptance.

## 0.8 — public WIP: bounded step-up/down and shared character elevation

- [x] Record 0.7 handset observation: a low visible threshold blocks FPS entry; ISO 3D cannot route behind the nearby NPC. The precise model/actor contribution is still unverified.
- [x] Implement generic authored mesh foot support for flat triangles above the base plane up to 0.30 world tiles; no named-location exceptions. Raise/lower the foot datum on contact and re-check body clearance against the original mesh at that elevation. Keep generated non-authored props, water, bounds, real actors and transition guards solid.
- [x] Share the same geometry solver between continuous FPS circle queries and tile-centered ISO destinations/edge sweeps. Ground the FPS eye and ISO player billboard on this datum; native 2D and save formats remain unchanged.
- [x] All three full C++17 contract tests passed with -O2 -Wall -Wextra -Werror using recovered verified 0.7 prepared tree plus the exact candidate changes; existing wall/opening and new threshold/ceiling cases passed.
- [x] Recover exact prepared source/catalog and verify baseline and candidate blob identities; all three C++ tests, Java export contract (local JDK 21) and source attribution passed.
- [x] Add 130 ms elapsed-time smooth height presentation for FPS eye and ISO player, preserving exact physical support/collision. Prepare first scene sample, reset on discontinuities, request redraws while easing and preserve state when switching directly between 3D views. Host rise/fall, time partition, reversal and reset tests pass.
- [x] Native Android compile/package passed.
- [ ] Runtime performance, render/collision parity and handset acceptance still pending.
- [ ] Verify on the actual handset whether the threshold is within the step height and whether its top geometry is flat. Observe step up/down, head clearance, diagonal traversal, rear walls and the route around the NPC. If ISO has a remaining actor/edge constraint, log the actual rejection cause and adjust routing without allowing movement through actors or reverting to continuous ISO movement.
- [ ] Add ramps, larger elevation differences, explicit walkable surface tags, per-floor connectivity and general stacked surfaces only after bounded thresholds are accepted. Avoid automatically inheriting legacy art collision.
- [x] Set 0.8/versionCode 8 for release candidate.
- [x] Restricted CI manifest pinned to merged code; permanent signing identity retained; Android build and independent relink passed.
- [x] Publish [0.8 WIP pre-release](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/releases/tag/v0.8) with APK, exact source, redistribution kit, checksums, certificate, relink evidence and GLB model guide.
- [ ] Physical threshold/NPC routing acceptance and Windows runtime verification.


## 0.9 — 3D actor / sprite presentation (first priority)

### Resumable implementation plan (0.9 A–E)

- A: portable presentation contract: actor identity/state stays native, renderer selects validated custom animated mesh > generated volumetric sprite > legacy billboard. Use generic test fixtures; no game-specific asset creation or distribution.
- B: generic indexed-image relief mesh helper with bounded grid, alpha-aware silhouette, stable foot anchor and finite UV/position; wrap-safe eight-direction neighbor selection. Cache only bounded geometry by silhouette/frame identity; preserve native animation timing. Test absent/invalid/empty assets, wrap, alpha, grid budget and stable anchors.
- C: integrate in shared SceneFrame for NPC/enemy presentation only, with depth and transparent texels correctly handled in Vulkan and CPU fallback. Start with a conservative relief approximation; correspondence warp and smooth two-frame blend are a later gated refinement, not assumed complete. Fixed-point legacy ISO 2D and native actor collision untouched. An explicit development toggle must permit direct billboard comparison. No duplicated scene construction.
- D: define optional user-owned actor pack mapping (stable actor type, animation state, direction, frame or validated animated GLB, scale/ground anchor, provenance); actual skeletal GLB decoder, animation and replacement import are separate work after the sprite path and no unimplemented custom mesh is advertised as usable. Missing/invalid replacements fall back safely. Never distribute extracted game content.
- E: portable tests, source notice, Java contract, visual/depth/occlusion/animation and performance QA, Android version bump and signature/relink gates. 0.8 remains the published release until verified; no polling CI. Record each checkpoint and a specific continuation in PROJECT_STATE.md; keep recoverable exact source and documentation backups.

- [ ] Build a shared 3D actor presentation for NPCs and enemies first: world-space sprite rendering, depth/occlusion, ground height, facing and existing animation states in both FPS and ISO 3D. Preserve native gameplay, actor occupancy and legacy ISO 2D.
- [ ] Support original game sprite textures at runtime only from the user's own lawfully obtained local game data; do not distribute proprietary textures or characters; local reconstruction from lawful user inputs is planned under the recipe contract in DEVELOPMENT.md. Provide original or appropriately licensed replacement meshes, materials and test fixtures through a generic actor asset interface. Keep game archives and extracted textures out of public releases.
- [ ] Validate idle, walk, attack, hit and death states, scale, directional changes, depth against walls and terrain, missing-asset fallback and performance on Android. Extend to player/equipment presentation after NPC/enemy baseline is stable.
- [ ] Keep NPC/enemy collision consistent in FPS and tile-based ISO 3D; finish 0.8 threshold/routing acceptance and distinguish presentation from collision.
- [ ] Host regression tests, updated asset documentation, signed Android ARM64 test build and independent LGPL relink before public promotion.

### Actor Workshop — approved recipe-first direction

- [x] 0.9.5 A: generic normalized sculpt operations, bounded deterministic field, undo/redo and recipe round-trip tests.
- [x] 0.9.5 B implementation: Android detached workshop tools, local save/load and editable synthetic fixture.
- [ ] 0.9.5 B validation: compile/sign, handset edits/replay and exit restoration. Windows controls and generic author input remain pending.
- [ ] C: shared replay in runtime, async validated cache and fallback.
- [ ] D: benchmark-based 32/64/128/256 quality tiers (subject to resource ceilings), independent mesh LOD and manual override.

- [ ] Record and replay deterministic carving/refinement recipes; save generated models locally and distribute reviewed recipes only.
- [ ] First-encounter asynchronous generation, persistent versioned cache, native sprite fallback, targeted invalidation and resource limits.
- [ ] Validate replay, provenance, texture projection and later rig/animation mapping; see DEVELOPMENT.md for the full contract.

## 0.10 — Vertical Movement (after 0.9 actor presentation)

- [ ] Shared vertical movement controller with actual foot height and velocity, time-step-independent gravity, support/ground detection, landing and ceiling collision; preserve 0.8 bounded step-up/down and smooth camera/actor presentation.
- [ ] Jump: manual FPS input, bounded automatic ISO 3D traversal only where allowed; jump clearance, landing and collision sweeps. Retain protected gameplay barriers, water/bounds and actor occupancy.
- [ ] Crouch: manual FPS input, automatic ISO 3D clearance only where allowed; reduce real collision height, smooth camera/actor height, prevent standing up under obstructions.
- [ ] World Editor: evaluate explicit solid, walkable, jumpable, crouchable, decorative and protected barrier properties, stable persistence and generic fixtures. Do not change legacy 2D or save identity. Keep FPS continuous and ISO 3D tile-based.
- [ ] Proposed start values to tune against actual scale: standing height 1.10, crouch 0.60, jump apex 0.55, max step 0.30 world tiles; gravity 6 tiles/s². PC Space/Ctrl and Android dedicated jump/crouch controls, subject to input conflict and device validation.
- [ ] Test step-up without jumping, overhead collision, low passages, forbidden stand-up, landing on elevated supports, no tunneling, no bypass of protected barriers, both 3D routes, frame-rate independence and legacy 2D regressions. Document limits; signed build and independent relink.

## Later

- Extend the original/licensed 3D actor pipeline with skeletal motion and
  attachment slots for original weapons, shields and armor.
- Original dungeon material/texture, lighting, surface and shadow pipeline.

- Improve roof/wall occlusion, elevated-surface picking and actor presentation.
- Refine collision/protected cell handling and editor snap behavior.
- Improve Vulkan throughput, persistent GPU scene uploads and CPU fallback.
- Extend ground painting, advanced import formats, asset categories and persistence.
- Expand regression tests and device coverage; publish only verified binary builds
  with matching notices and corresponding source/relink materials.

The long-term goal is an extensible, reusable world editor and rendering backend.

## 0.9.6 Actor Catalog checkpoint

Implemented for candidate: original test inputs, authorized custom eight-view mask import, single-input GENERATE, NEW and SAVE RECIPE, stable AW2 identity with AW1 compatibility. Next: handset test, recipe export/import UX, queue/batch and adaptive quality/cache, animation support for original/authorized actors. No runtime actor replacement yet.

## 0.9.7 — Actor generic local converter candidate (not final Actor acceptance)
- [x] PNG input transport, local RGBA sidecar, static indexed cardinal projection.
- [x] Recipe-only SAF import/export and explicit identity-checked replay.
- [x] One-worker generic catalog queue, generate-all, cancellation, AUTO 32/64/128, bounded validated local geometry cache.
- [x] Schema 10 passive diagnostic operation totals, worker cache/benchmark and SAF IO reports; portable tests.
- [ ] Signed Android CI and physical device acceptance (see ACTOR_WORKSHOP.md).
- [ ] Complete generic animation set import/preload, consistent temporal geometry,
      anchor/scale, native action/frame timing, and runtime binding with fallback.
- [ ] Runtime on-demand queue for supported local actor inputs, texture visibility
      and blending, animation/LOD and 256 feasibility.
- [ ] Maintainer acceptance of Actor before Two Fronts.

- [x] Isolated temporary Actor Lab preview cache reset on next entry.
- [ ] Native Canvas spawned actor bench and isolated production gameplay cache/acceptance.

### Live test bench gate before Two Fronts

Maintainer clarification for 0.9.8: Actor Lab / Blank Canvas must be usable as
a live test bench, including a real spawn catalog, real-time native
animation/AI, free camera, actor-only freeze/step/resume, and automatic
performance/phase evidence. Candidate uses the existing isolated native QA
runtime, current-level loaded types, and a presentation-only grid. Full
cross-level catalog, flat simulation arena, and generic custom asset animation
playback remain follow-up work. Do not treat static authoring/import results or
successful signing as live Actor acceptance. No Two Fronts integration yet.
