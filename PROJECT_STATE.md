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

Parent 61d23f0760d15172853a514a34034642fc728607. Local, single-player FPS only: bow and firearm movement now commits collision-checked native tiles during PM_RATTACK without restarting the attack or changing its facing/target; movement plus held attack requests the normal attack at the permitted native animation boundary. ISO/2D, multiplayer, melee, spells, native clocks, weapon costs and damage remain unchanged. No altered game assets or gameplay maps. Community FPL model textures now use RGB-average packed mip chains through the existing CPU/Vulkan per-face filter flag (normalized square base capped at 256); the FPT source-terrain path retains original dimensions. All native door types now eligible for source door mesh, cave gates use an original generic lattice; crypt sarcophagi use the existing split mesh path. Imported Hell rib cages now render at upward stairs and the descending full mesh is vertically aligned using the cage's original floor datum. Admitted non-protected torch stands use the supplied kit. Source stair admission already excludes native ownership; no broad legacy generator unlock. Remaining differences: exact town prop/room lighting pipeline, full source stair geometry and model dimensional/lighting parity; real device acceptance pending. Host movement policy and Kayo binary/material contracts passed, including 38,267 filtered landmark faces and 13 synthetic landmark instances. C++23 syntax checks on changed runtime modules passed. BUILD-WINDOWS.ps1 now includes portable Kayo/model and motion policy tests, forced copied assets, exact six-pack hash verification and Helys attribution; no Android workflow or release pin change. A separate restricted Windows x64 Vulkan development CI candidate is authorized, not a public release; build and real game evidence pending. Independent Drive checkpoint backup still pending.\n\n## Kayo kit runtime placements and interactions — WIP 2026-12-28

Parent 16ad93eb0f85b3a741510d8d6504fbe9b76be8de. All four original community model packs remain packaged unchanged. FPH voxel conversion now coalesces shade steps only if the triangle budget requires it; a valid FPM catalog survives a malformed optional voxel fallback. The runtime binds named community landmark transforms to witnessed live-map cells, preserving raw model bounds and UVs, with generic remainder fallback. Cathedral kit doors follow the native door swing; sarcophagus body/lid follow the native object animation frame. Imported straight cathedral up and Hell down stair meshes are fitted to live stair spans; other stair variants retain the existing fallback. No gameplay map, triggers, inventory, collision policy, weapons, HUD or town sky replaced. Host regression with actual packs passed: six FPH models, six FPM models, 13 landmarks, 12 geometry kit records; all 13 landmark transforms accepted on a synthetic 112x112 grid (724 claimed cells). C++23 syntax check of first_person.cpp, fp_helys_bridge.cpp and fp_dungeon.cpp passed. No Windows native compilation, shader/game/device test or CI dispatch performed; actual alignment, collision, interactive visual behavior, other kit geometry and complete parity remain unverified. Windows x64 Vulkan next; Android paused. Do not promote WIP as a release; independent backup pending.

## Community model packs — WIP 2026-12-28

Base source c7737e1c282653817d790f38e844f071635133e7. Four upstream model files are now included under overlay/assets/kayo/ as exact Git blobs; independent SHA-256 and source revision in MODEL_PACKS.md. All four binary formats inspected to EOF. Required CMake package entries on supported platforms, original CREDITS retained. FPL2 material-only record handled separately, runtime town uses house catalog and textured landmark candidates, cathedral pillar path uses dungeon kit; no claim of authentic per-landmark selection, door/stair/sarcophagus animation, fountain/cauldron placement or complete dungeon parity. Editor slot capacity expanded without renumbering existing slots. Vulkan direct, native gameplay authority, existing weapons, Horizon/HUD and town sky maintained; legacy generators remain locked. No native compile, shader compile, runtime/device test, build or CI dispatch. Windows Vulkan build is next requested; Android paused. Do not promote or archive this WIP as a release; independent backup remains pending.

# Source dynamic mip chain and optional packaged world admission — WIP, no game build

Parent `acd3fe0d74b8e935db7f4712b5ac15f483543a0d`. Direct source terrain/structure adapter now packs original prelit mip rows in a bounded variable-size indexed atlas (base 4–256; 8 MiB per geometry batch). Normalized repeat periods preserved, rectangular source levels resampled to square, source sample chosen by footprint; CPU and Vulkan shader source select mip dynamically and apply ordered sample dither. Per-triangle filter flag survives shared scene without contaminating unfiltered materials that deduplicate to the same image. Optional independently authored `assets/kayo/world-0.bin` through `world-6.bin` loaded automatically by level type with existing layout/ownership validation and local precedence at equal priority. Existing FPH/FPM/FPL readers unchanged; no new model payloads or placement rules supplied. Isolated mesh, automatic town and source bridge contracts passed; syntax-only verification passed after final filter changes. GLSL compiler unavailable locally; shader compilation and real runtime remain unverified. Specialized source stair overlaps and per-pixel source lighting remain pending. No game build/CI, device test, release pin update or verified backup.

# Optional community model formats — WIP, no game build

Parent `64f86b40f46452f22c9e36ad346b046e3aad1530`. Generic FPH1 voxel and FPM1 mesh adapters alongside FPL1/FPL2 use the shared renderer. FPH1 culls interior faces, greedily merges same-class/shade rectangles and uses independent neutral 16-level shade swatches per class; FPM1 preserves triangle geometry/classes and uses generic materials. Whole FPH/FPM read validates names, finite floats, dimensions, duplicates, bounds and triangle budgets. Optional independent model files in `assets/kayo/` are packaged when present and are available in the existing editor. Source town semantic footprints prefer a valid combined FPH/FPM catalog, matching by name for FPM override and fitting by proportions, with no stock placement tables. KWP/KWK accept all four wire formats and use explicitly authored rules for arbitrary catalogs, not fixed level mapping. No model files added, no original game art or stock geometry copied. Isolated Kayo mesh/surface test and automatic town model fit test passed (synthetic independent geometry, malformed data, native FPT1/Sky); changed module syntax-only checks passed. No native game build, CI, device verification, release pin update or verified backup. Specialized model placement and exact source lighting/render fidelity remain pending.

# Native Kayo binary material inputs — WIP, no game build

Parent `0c3cf626bf41cdf7746309ab229d584f6df773c2`. Package original byte-identical FPT1 `kayo/dungeontex.bin` (33 materials; upstream Git blob `740bb39cb1df17005f8603c0e03ce916b30908b3`). Both source material loader and Helys shared-surface adaptors prioritize it; the latter validates the full pack and quantizes only the current theme. Legacy split packs remain readable for old installations, not in the active package list. The palette-free `kayo/hellsky.bin` KSC1 retains all 851,968 procedural cubemap indices from upstream FPS1; runtime projects the original faces to the existing panorama using the loaded palette. Original FPS1 embedded game palette, stock model/placement binaries, BTSX and Daggerfall are not bundled. Local authorized FPL1/FPL2 `.bin` imports are unchanged. Syntax-only checks passed for fp_dungeon.cpp, fp_helys_bridge.cpp and first_person.cpp; isolated C++ Kayo mesh/surface test passed using both real BINs, theme filtering, truncated-data rejection, mip and sky shared renderer contracts. No game build/CI, release pin or device validation; WIP backup remains pending. Specialized stairs/overlapping transitions, exact special-surface/light fidelity remain open.

# Source structure admission and detailed source geometry — WIP, no game build

Parent `cfe830e31baf01765a2515eb349cf062c322697c`. Source generic structure output now includes original procedural Hell spine supports/columns (without art-derived crowns or traced horns), catacomb scaffold beam/deck structures, cave shoring and source-owned timber stair frames. Native interaction/transition flags are passed to source structure producers so protected cells are not erroneously claimed and a single protected pillar does not reject the entire scene. Large source quad output splits into bounded direct batches; source admission diagnostics record stage/reason and terrain, structure, runtime material, source stair and claim counts. Rejected scenes fall back explicitly. Source generic ground, dungeon terrain, source structures and special runtime materials continue sharing Helys scene and Vulkan renderer.

Verification: syntax-only checks passed for changed dungeon, bridge, Hell, catacomb and renderer modules; isolated host primary terrain and bridge contracts passed again, including a 32,001-quad multi-batch test (64,002 triangles retained). No Android/Windows game build, CI dispatch, device test, release pin update or verified Drive backup. WIP is not a closed checkpoint. Remaining: original source catacomb specialized stairs and model-based/overlapping transitions, art-dependent props are not recreated, exact upstream liquid/per-pixel lighting fidelity and real runtime admission/device verification. Main/release pin unchanged.

# Source stairs, open-air ground and runtime surface materials — WIP, no game build

Parent `ff3bced9d92db23439e6583c1ca209d11d42b6d8`. Source `BuildCleanGeometry` now emits its original generic stairwell steps/pits where neither backing tile nor trigger is owned by native transitions; source opening enclosure and partial floor strips are emitted in world space. Overlapping native transitions remain native (no duplicate stairs). Catacomb specialized tower/trench and model-based stairs are not migrated yet. Source open-air ground producer emits explicit floor heights and bank sides; town admits ground together with accepted source building batches, retaining runtime material and surface editor semantics/sky. Ground batches are separate from physical prop footprints; map/surface edits regenerate. Clean Flat and Hell floor selection use source runtime material handles; the existing renderer supplies indexed materials in memory with bounded atomic batches. Hell blood top uses current runtime material, not exact upstream blood sampler. No stock assets or layouts exported.

Verification: standalone host synthetic primary terrain contract and upstream bridge contract both ran and passed; syntax-only verification for fp_dungeon.cpp, fp_helys_bridge.cpp, fp_hell.cpp, fp_buildings.cpp and first_person.cpp. No engine/APK/Windows build, CI dispatch, device test or release pin change. Remaining: full source specialized models/transition replacement, exact source liquid and lighting fidelity, runtime admission/render validation and independent backup. WIP is not a closed release or Drive-archived checkpoint.

# Source lighting and runtime snapshot invalidation — WIP, no build

Parent `f06b55ab76387321c49c10c0eff672d3e31174c5`. Source dungeon direct-world triangles now use `CleanLightAt` with per-capture cache reset, quantized at triangle centroids to existing Helys indexed light rows (not upstream per-pixel dithering). Source attempts snapshot map pieces, specials and objects; on change the next capture rebuilds successful or rejected terrain attempts before selecting base ownership. Geometry-only source classification hash includes object cells. Syntax-only checks passed for all three changed translation units, no executable/platform build, no CI, no device tests. Main/release pin unchanged. Remaining: source transition geometry, town terrain, liquid/special surfaces, source per-pixel lighting fidelity and runtime admission/device verification. WIP checkpoint not closed or Drive archived.

# Cave corners and wall bands — WIP, no build

Parent `3c10e1bedae52706795d8cbccc2691f2a47b95c9`. Source terrain now consumes the actual source cave corner-cut directions: diagonal wall face, triangular exposed floor and remaining wall top; cave crest uses the same corner and native wall height. Wall sides emit the source texture set's Base/Wall/Top intervals, avoiding hidden adjacent wall portions. Added synthetic regression cases for diagonals and bands. Syntax-only checks passed for the three affected translation units and the new test; no executable/runtime verification or build. Remaining (supersedes prior list): stair/transition meshes and floor holes, liquid/special surfaces, source lighting parity, town primary terrain, scene admission and device tests. Main/release pin unchanged. WIP is not a completed/Drive-archived checkpoint.

# Primary Kayo semantic terrain ownership — WIP, no build

Parent `e9daf3df8cf5e54516994a1c4bd1520d1fafffe9`; upstream `d626d1563d1d8b2e28f81511e1b701db52bab89b`. Source changes recorded in this commit. Main/release pin unchanged.

Dungeon source path now publishes generic floor, ceiling, exposed wall sides, low-wall tops, segmented doorway apertures and the existing actual source architecture as one staged transaction, preserving source height units. Runtime classification and source door axis are consumed directly. Caves use the upstream generic gate-frame path, no ceiling; Hell uses its native wall datum and no ceiling. A separate ownership flag suppresses the legacy terrain passes in FPS/ISO scene capture and CPU fallback without suppressing native stairs, doors or actors. Invalid source data logs a diagnostic and leaves native fallback. No stock art or placement export added.

Verification: `g++ -std=c++23 -fsyntax-only` passed for fp_dungeon.cpp, fp_helys_bridge.cpp, first_person.cpp and the new synthetic primary terrain test source. The regression executable was not run. No project build, APK, Windows package, CI dispatch, handset test or release promotion. Not a completed or Drive-archived checkpoint. Remaining: stairs and hole geometry fidelity, cave chamfers, liquid and special surfaces, per-surface lighting/bands, town primary terrain ownership, admission on actual runtime levels and platform render verification. Do not describe partial source adaptation as full upstream parity.

# Automatic Kayo town foundation source — WIP, no build

Parent d2176b253a411f97b41c3fa96122d19ee25e6688; upstream d626d1563d1d8b2e28f81511e1b701db52bab89b.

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

Next: verify exact prepared WIP assets and on-device automatic diagnostic
coverage when a build is explicitly authorized. Preserve native fallback
for unsupported cells; do not claim full town art/model parity.

# Expanded upstream generic world integration — WIP, no build

Parent 02939bcf64374f73417169e6a6a7af5f077d49a9; upstream d626d1563d1d8b2e28f81511e1b701db52bab89b.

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

Next: verify exact prepared WIP asset tree, supply an original local town
recipe if desired, test all themes in a full platform build only when
maintainer authorizes it. No full stock scene parity claim.

# Active upstream architecture integration — WIP, no build

Parent 58ae82da5d79772369ca4515859fb621b9892c5d; upstream d626d1563d1d8b2e28f81511e1b701db52bab89b.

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

Next: complete the reusable surface/structure scene contracts, validate the
current WIP asset tree and then (only on explicit authorization) perform
full native/device verification and verified owner-only backup. Historical
source-stage evidence follows.

# Kayo actual producer source import — WIP

Pinned upstream d626d1563d1d8b2e28f81511e1b701db52bab89b. Actual source
modules staged in vendor/kayo-world/Source/fp with original license.
The game-specific landmark/room/tree/cave-entrance placement recipes and
external-game-derived door palette ramp are omitted in the modified
building module. All other staged source modules retain identical upstream
Git blob hashes. This is source transfer only, outside production overlay
and CMake. No game assets or exact game level placements added.
The upstream dungeon, catacombs, hell, generic buildings, materials,
doors and ray/world code is now present rather than only Helys substitutes
or a quad interface. Native dependency adaptation, complete static-scene
submission (including floor/ceiling/wall and town paths), CPU/Vulkan
runtime parity and device tests are not done. Existing Helys C++ portable
test remains the prior evidence only; no new native compile/CI dispatch,
main or source-pin change. No verified restricted Drive backup yet.

# Current WIP — generic Kayo geometry source port (unbuilt)

Parent 045e9591da2b1d7d095eb51246df225d7160efa2. Ported generic wall, flat, box, flare and segmented
arch geometry equations from Kayo-b/DevilutionX1p, fp_dungeon.cpp,
d626d1563d1d8b2e28f81511e1b701db52bab89b (SUL 1.0); integrated semantic
grid-to-quad generation into the existing direct scene path via game-thread
FirstPersonSetKayoCleanGridProvider. Direct registered / linked providers
retain priority. Only a fully validated scene replaces existing static
props; no legacy geometry overlay. No stock grid or reconstructed art
bundled. This is actual generic geometry generation, not merely a quad
fixture, but not a full port of Kayo's game-specific world producer.
Upstream DrawCleanFloorAndCeiling and DrawCleanWalls are separate
software passes; BuildCleanGeometry alone is not the complete world.
Town models, specific dungeon structures, stair holes, dynamic doors,
upstream lighting and visual parity are not delivered by this generic
grid port. Existing native collision and FPS/HUD/sky stay unchanged.
Strict C++17 portable generator/direct-batch test PASS on an original
synthetic authored grid (pillars, arch, floor/wall/ceiling, open roof,
invalid support and invalid height rejection). Full native compile,
shader testing, real input and device validation pending. WIP branch only;
main, release pin, version and prior successful build #21 unchanged.
No CI dispatch, no verified Drive milestone backup or release promotion.

# Current project state — DevX – Helys Engine

## 2026-12-28 — linked local world producer entrypoint (unbuilt)

Parent source 2b3e75d06273d6a96d9d080172322291854a96d5. CMake has an
explicit source-provider option; BuildTerrainProps resolves the registered
callback or a compiled HelysProduceLocalWorld automatically, ahead of
local packs and native fallback. The output is validated by the existing
world-quad material bridge, with no change to weapons, Horizon or sky.
Two strict C++ fixture modes passed (unlinked and linked), including
correct layout rejection, quad conversion and override selection. CMake
executable is unavailable in this container; native configuration and
Android compile not run. The actual complete upstream geometry source is
not linked in the default build. This is a connection mechanism, not the
requested equivalent world. No new release pin or APK build.


## 2026-12-28 — Kayo texture sampling (unbuilt)

Parent tree from source 84c139400d836687285f7ddb3ba479a963c502df. Maintainer
restated BTSX/Daggerfall exclusions and instructed leaving the town sky
alone. No change to either sky, Horizon, weapons/HUD or native collision.
Generic Kayo CleanBayer/PrepareSampler detail and dither rules adapted to
Helys shared CPU and Vulkan terrain paths. The actual bundled FPT core
surfaces now use seven mip levels (256,128,64,32,16,8,4), packed into a
256x508 atlas with base pixels unchanged. Reduced levels average the
runtime palette RGB and re-quantize; native lighting remains in place.
Dedicated flag 32768 activates only the authored terrain materials;
legacy textures, HUD, sprite cutouts and the sky are unaffected.
CPU perspective UV footprint and Vulkan fragment derivatives select detail.
Five strict portable C++ tests passed: Kayo mesh/material, scene, core,
Horizon and world-probe (prepared source tree). Native
shader/Android compile and device comparison not performed. No full
Kayo world geometry provider introduced; existing authored direct input
and native fallback remain. No release pin or APK build in this checkpoint.


## 2026-12-28 — actual Kayo surface textures and procedural Hell sky (unbuilt)

Maintainer requested the permitted real data under Helys Vulkan and clarified
BTSX sky must be excluded, Kayo's original non-BTSX Hell sky included.
Parent source a4bd653e65a6f2022406f292ee127c8c01c84149. Reviewed upstream
d626d1563d1d8b2e28f81511e1b701db52bab89b. Actual generic surface texture
records (33 entries, source dungeontex.bin blob
740bb39cb1df17005f8603c0e03ce916b30908b3) imported byte-for-byte, split
into ten bounded FPT1 theme files. Kayo's procedural hellsky.bin blob
bc149616fe61d916cfb8268a91078cfb28a02686 converted to 1024x256 indexed
panorama without embedded original-game palette. Runtime uses local native
palette and camera yaw/pitch. No BTSX sky.bin, Clay, protected recreated
model pack or original level layouts included.

The actual Kayo wall/floor/ceiling materials now feed the common CPU/Vulkan
scene for cathedral, caves and crypt, using source repeat sizes and phase
tiles while retaining native geometry, mask/sprite layers, input and
collision. Decorative FPT materials remain in the asset catalog for an
authorized geometry provider; not all are bound in the current native
terrain route. Hell panorama renders as background with no native ceiling;
existing Helys town sky is unchanged. Actual Hell bone material records
are included in the FPT catalog but not used as a replacement floor/wall.
The sky uses base-level indexed sampling and the loaded game palette,
so exact per-pixel Kayo parity is unverified. No new model generators.

Verified source byte hashes, 33 FPT records, 11 CMake assets, exact asset
reproduction with the import tool, strict Kayo/scene/world-core/Horizon
C++ tests. No native compile, Android installation or side-by-side device
test yet. Full Kayo Tristram / dungeon geometry provider not linked and
no claim of identical visual reconstruction. No new CI pin or release
build because the previously requested whole-world parity gate remains
incomplete. Next: attach a complete authorized local world geometry
producer and device-test actual sky/materials plus Horizon.


## 2026-12-28 — direct Kayo-compatible Vulkan interface (unbuilt)

Maintainer clarified: use Kayo world geometry under Helys Vulkan, keep Helys
sky, weapons, HUD and gameplay. Do not add a competing generator or require
per-level hand placement. Source parent 26efb9dbddfb1351a6fa2fcb8b8058b069ce28a1.

Reviewed upstream d626d1563d1d8b2e28f81511e1b701db52bab89b:
`BuildCleanGeometry` in fp_dungeon.cpp emits world-space CleanQuad data;
`PrepareCleanSampler` exposes the indexed light rows and world repeat.
Tristram's `DrawBuildings` is a different software path; it is not a
general quad provider. Implemented generic in-memory direct producer
contract `FirstPersonSetKayoSceneProvider`, `AdaptKayoQuad`,
`AdaptKayoSampler` and direct batch validation. Already-produced authorized
geometry goes to the existing common Vulkan/CPU mesh stream without
normalization, manual placements, pack conversion or new primitives.
World UV repeats, extra darkness and producer-provided prelit rows survive.
Sky-marked quads and sky-only material bytes are excluded. Prior local
FPL routes and native fallback remain when no valid producer is registered.
Native simulation, player overlay and HUD remain unchanged.

Important: no actual upstream Kayo producer is linked in this checkpoint,
and no existing game world mesh/level data or protected scene reconstruction
has been bundled. Exact Kayo Tristram visual parity is not achieved; full
clean-dungeon floor/wall/ceiling coverage, real scene inputs, per-pixel
lighting/mip parity, native compile and on-device side-by-side comparison
remain unverified. No new build requested/dispatched. Direct synthetic
quad/material tests and scene tests passed. Next action: link an authorized
local complete world geometry producer and validate actual scene output
through the direct interface before pinning CI.


## 2026-12-28 — textured Kayo-compatible whole-world / tile-kit checkpoint (unbuilt)

Source parent 13f74757da0cd2735dda95e55292e593f80826b0. Adapted generic Kayo
FPL2 RGB texture tables, signed per-face references, art-colour flags,
V origin, dusk palette quantization and exclusion of the red-sensitive
near-black palette range from reviewed source d626d1563d1d8b2e28f81511e1b701db52bab89b.
A shared immutable indexed texture table feeds the common CPU and Vulkan
material stream. Editor cache split retains only referenced textures with
remapped IDs. No Kayo scene art downloaded or bundled. FPL2 mip selection
and the entire separate Kayo software renderer are not ported.

KWP2 whole-scene package is bound to the exact live grid fingerprint and
removes native floor/wall/ceiling/panels/static props/stairs/scenery overlays
from the 3D render path; native gameplay collision, interactive object and
actor sprites, equipment and FPS overlays remain. KWK1 reusable tile kits
instantiate actual supplied FPL models per input tile using explicit
author-supplied rules, including intentionally empty tiles. They do not
generate cubes or require per-level placement. Missing rules, wrong layout,
invalid data or budgets reject the whole input, and native terrain remains.
Prioritize exact whole scene, then full tile kit, then town-only partial
KWP1. Legacy Helys generation remains locked, Clay absent. No stock tile
IDs, map placements, Kayo scene files or asset data shipped.

Verified: strict C++ Kayo mesh/world/kit tests with synthetic authored
textures and grids; geometry recipe, scene, world core, world probe
(prepared tree with PicoSHA2) and Horizon tests passed. CI materialization
verified 1,879 files and confirmed lack of Clay; no main CI pin update or
native Android/device test. Current version remains 0.9.23 WIP. User's next
goal is a genuine Kayo-style textured world; provide authorized local FPL
scene/kit and authored binding rules to exercise the new data path, then
verify world visuals, collisions, FPS and iso Horizon anchors on handset.
Do not claim Kayo renderer parity or start CI before valid scene input.


## 2026-12-28 — Kayo world route checkpoint (unbuilt)

Maintainer requested Kayo as main world in FPS/ISO3D, no Helys mathematical
reconstruction, retain but lock the Helys mesh generator, remove Clay. This
checkpoint locks all legacy prop/recipe generators and UI toggles, retires
the Clay APK catalog while reserving its previous IDs, and loads a validated
local KWP1 scene (FPL1/FPL2 mesh pack + explicit author-supplied transforms)
ahead of native fallback through the common CPU/Vulkan scene stream. No
Kayo level data or unavailable third-party world asset is bundled. Kayo's
complete renderer, real textured world packs, world-specific placement and
full dungeon parity are NOT implemented; no input means native fallback.
The local FPL decoder still uses the original Helys palette materials, not
FPL2 embedded textures. Existing custom editor/cache and save formats remain.

Horizon FPS no longer requires mouse-look capture or a dungeon; the rest
anchor is moved above the viewport bottom. Existing firearm overlays retained.
The previous 0.9.23 source was not dispatched; neither is this checkpoint.
ISO offset requires a new device screenshot, not a guessed displacement.
Strict standalone Kayo pack, scene, Horizon C++ tests passed. CI materializer
locally verified 1,879 files and confirmed the Clay directory is absent; the
main CI manifest was not updated (the older standalone prepare.py expects a
different upstream archive). Native Android
compile, actual Kayo visual parity and device play remain unverified. Next:
load a permitted textured scene pack, validate texture/scene parity and
Horizon anchors, then pin and dispatch a new signed build. No CI requested
for this incomplete checkpoint. Base source f4cacb5d1d7bf1ff0d6190d4d664f7b09b3e5e6c.

## 0.9.23 candidate — original Horizon guard / live recipes / perspective camera

Maintainer explicitly accepted an original Helys arm animation instead of
the native baked-buckler block art. Native combat timing remains authoritative;
all Horizon-equipped classes (including Marine) use shield-free stand body
during block plus a new articulated alloy shoulder, elbow and emitter cuff.
Analytic rig, 96 triangles, nine synchronized phases, shared wrist/field
attachment; 2D projected mesh and actual world mesh for ISO3D/remote FPS.
Self-FPS retains existing weapon overlay and shared shield extension. No
native artwork reconstructed, no new external assets; all arm geometry is
original. No gameplay timing or tier art changes. T3-only unique catalog and
fixed FPS frame envelope from previous WIP retained.

20 strict standalone C++ tests (including native missile parser), 11 catalog
Python checks, 10 CI Python checks, both Java transport contracts, attribution
and 201-file asset inventory passed. Prior #20 confirmed cancelled. Prepare
0.9.23 code 32 once, same permanent key and application ID. Native compilation,
shader execution, physical hand placement and performance on device remain
unverified; candidate is for internal handset verification, not promotion.


### 2026-12-28 — Horizon completion gate

Maintainer explicitly requires 100% Horizon completion before new CI. Removed
four lower-tier unique rows; only T3 Event and Guardian remain. Base T1/T2/T3
normal and enchanted variants stay, original unrelated mapping ranges reserved.
Unique generation, loader validation, item picker (catalog-derived) and
classification use only T3 unique identity. FPS RGBA and indexed paths now
use the same nine-frame geometry and a constant full-size envelope, instead
of independently scaling each frame to fit. Targeted C++ contract and ten
Python catalog tests passed. No APK or CI dispatch.

Remaining gate: native block sprite contains the buckler as baked artwork.
The shieldless attack/stand presentation is not the original block wrist
motion; requires authorized shieldless guard poses or user-supplied masks
with complete class/tier/direction/frame coverage and device validation.
Do not declare Horizon complete, merge as a release or dispatch CI yet.

 
## 2026-12-28 — Runtime generator / perspective camera / Horizon WIP

Base source dc53b9ef94e0db83b9fb297b87a4ed92ac8c25b4; owner requested
cancellation of CI run 52187942406 (#20), GitHub accepted cancellation request.
Do not start a new APK until the three items below are complete.

- DEV WORLD MAIN / WORLD RECIPE toggles live single-player town geometry in
  FPS and ISO3D, invalidating terrain and Vulkan scene. Existing GEN RECIPE
  remains a separate primitive preview. Generic runtime structural footprints
  build box + wedge shells and eligible props use box/cylinder, local runtime
  material mapping, native fallback and existing ownership.
- Camera uses actual perspective yaw/pitch rotation over the shared scene
  (up/down 85 degrees), updated mouse/touch/controller input and Vulkan
  projection. CPU pitched geometry fallback uses the same scene.
- Horizon shares its tier-independent nine-frame expansion, actor-local left
  attachment, gold Event variant and indexed transparency. Native block
  timing stays authoritative; render-only shield-free stand/attack
  approximation avoids baked buckler but is NOT the original wrist/block
  animation. Exact hand pose across six native classes and all directions
  remains open; no device screenshot or native compile evidence.
- Portable C++ standalone regression tests: 20 passed (including native
  missile tokenizer linked with parser.cpp). Nine Python catalog tests passed.
  Native Android/Vulkan shader compile, signed APK, device and complete runtime
  geometry appearance not verified.
- Keep existing main CI pin unchanged. Next: finish true shieldless guard
  pose, verify complete native build readiness, then one signed test build.


Last reviewed: 2026-12-26.

## 0.9.8 candidate — live native actor bench

Maintainer reports empty native catalog and clarifies live animation and
performance testing are required. Added LIVE BENCH in Actor Lab catalog and
compact DEV menu; existing isolated QA native level spawn, loaded-level
catalog, detached grid presentation, native actor-only freeze/step/run,
mode/frame and frame-gap HUD, schema 11 native operation and frame diagnostics.
No asset generation/export for native actors, no ordinary save mutation,
no Two Fronts changes. Three portable contracts passed after updating the
schema regression test; Android compile and real-device acceptance unverified.
Candidate uses native loaded types per level, not whole database. Invisible
native dungeon geometry still controls AI/collision. See ACTOR_WORKSHOP.md.

## 0.9.7 — generic Actor candidate; CI launch planned

- Based on exact 0.9.6 source cda7119f75ede640259eb8d5e97cb0c7038df9f2.
- Implemented original/authorized eight-PNG import with local RGBA sidecar,
  static cardinal color projection, recipe-only SAF in/out, generic catalog
  background generation and Generate All, bounded geometry cache, AUTO
  benchmark/pressure profiles 32/64/128, schema 10 diagnostics. No native
  game actor asset reconstruction, no runtime actor replacement or animation
  set playback, no distribution of actual input or generated model data.
- Three portable C++ contracts, attribution and both Java transport tests passed.
  Android compile/sign and handset tests pending. See ACTOR_WORKSHOP.md for exact
  QA, DEVELOPMENT.md for implementation map. Preserve public 0.8.
- Next: build signed 0.9.7/versionCode 16 on restricted CI, send Actions link
  and check once after an hour as requested; diagnose actual errors only.
  Continue generic animation set/temporal consistency and runtime binding after
  candidate handset feedback. Two Fronts remains blocked. Checkpoint requires
  exact Git refs and matching verified Drive backup.


## 2026-12-26 — maintainer priority and checkpoint clarification

- Active development priority is **Actor first**, following the original 0.9 roadmap. The precise resume point is the 0.9.6 Actor Catalog candidate below (not a completed or handset-verified runtime Actor). Finish applicable Actor roadmap/acceptance gates; require maintainer acceptance before Two Fronts integration.
- Two Fronts WIP remains preserved and blocked: do not merge, activate, build or resume it yet. No source or CI change in this documentation checkpoint.
- External AI memory is canonical main documentation: record every substantive decision, change, actual result, open failure, reproducible procedure, source/CI pin and next action as work progresses. Reconcile at each coherent checkpoint. GitHub checkpoint = verified Drive backup; no separate backup per intermediate edit. Reference unchanged verified recovery artifacts by exact hash and location.
- Previous full recovery checkpoint `bb90587227c9a9cdf5e2da770944897391da3a56`: [restricted Drive backup](https://drive.google.com/drive/folders/1ZWvMnUBBoBO_E_yxoM74WJd-vVNifc5h), 13 files verified by Drive SHA-256, full Git restore and fsck passed. New docs-only checkpoint records its own Git bundle and documentation against the same immutable source/release backup.
## 2026-12-26 — independent recovery / paused Two Fronts port

- Helys is public; private CI remains in `Diablo-fps-android`. Standalone DevX repositories were retired after verified independent source/migration backups. The original Helys certificate was recovered, a real signing operation was verified, and its Actions secret was restored privately. No new APK or CI run was performed.
- The 0.9.6 code pin is `cda7119f75ede640259eb8d5e97cb0c7038df9f2`; its private CI pin is `4453f67bc1e1331775030358191cc3aca092936e`. Reconstructed prepared tree: 1,605 files, canonical SHA-256 `70064f71c7c89738c18304400325eeb38b26ef7bcdb417c309bbcaa54cdb6ccd`, exactly matches the CI manifest. Keep current 0.8 release and prior source refs unchanged.
- The uncommitted Two Fronts phase A (portable class/weapon/motion data, 53 original asset files, tools and tests, Helys asset path and CMake list) passed 3 standalone C++ and 11 Python tests; native class selection and Android movement are not integrated or validated. Development is paused. Archive WIP under its own base SHA; do not promote or build it. See [TWO_FRONTS.md](TWO_FRONTS.md).
- Mandatory continuity rule: **GitHub = Drive backup**. This docs-only checkpoint belongs to a verified Drive mirror with the full Git repo bundle and exact prepared source, separate paused WIP/CI recovery, and restricted signing recovery. No CI trigger. The backup must be validated and its outcome reported before calling the checkpoint complete. See [AGENTS.md](AGENTS.md) and [DEVELOPMENT.md](DEVELOPMENT.md).



## 0.9.6 — Actor Catalog plan / resume

- Base: verified 0.9.5 source `dffc964385e40b182663714e1256c6498c67aa84`, handset edit/save/load visually accepted. Implement selectable original abstract seeds plus user-authored/authorized calibrated eight-view binary silhouette input; do not generate or distribute specific existing game assets. Add catalog screen with GENERATE (initial volume or matching saved recipe replay) and SAVE RECIPE, stable per-input identity, original AW1 compatibility and per-input AW2 recipes. Android file picker should stage bounded inputs in private inbox, refresh explicitly; validate independently native-side. Match content hash, never overwrite another actor recipe. Test mismatches, replay and missing/corrupt input; then 0.9.6/versionCode 15 if build staged. Adaptive quality, textures, animation, background runtime generation remain later. Keep 0.8 public and do not monitor CI.


## 0.9.5 — signed internal APK, handset QA pending

- CI run [50690800944](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50690800944), build job 156417407330 successfully compiled ARM64, permanent signing and package identity/ABI/catalog/notices checks. Relink job 156421946586 was in progress at maintainer-requested check; no further monitoring. Source pin `dffc964385e40b182663714e1256c6498c67aa84`, CI pin `0a7e1ea534833fe5c6eda94dee65739a4d54572a`. Android 0.9.5/versionCode 14, permanent signing certificate matched locally.
- APK artifact 17393016820, redistribution artifact 17393006863. Archive hashes and APK/source/kit checksums match, all 1605 source members identical to reviewed backup, prepared tree SHA-256 `59a664c13d8f8c0ceefa7f4181227170a1efcd2bfa0d6ef583597aacec8a7c86`. Helys attribution checks passed across APK/source/kit; kit dependency report has exact source pin and SHA. APK SHA-256 `45bbab09133560af2b37e8569ca4bf0610d06443c774c5c72bb795f9ccdf89f8`, source `e0a9344d7ea0dac831fe4d4e527133562945fbb9c31f198db986d18d24c7aedf`, kit `8974c3a58e1adeb29ca0023babeaac93078b8f70f63a0fedf23ea4d633a750a9`. Signed APK saved in maintainer Library and offered privately for testing. Public 0.8 remains unchanged.
- First handset Workshop diagnostic (schema 9/version 14): 9992 frames, all VK_DIRECT, zero CPU/bridge/dropped, interval mean 115.747 FPS, p50/p95/p99 9/11/24 ms. ACTOR WORKSHOP ENTER 64 once; 96 EDIT OK and 8 AIM AT MODEL (missed ray) events. This verifies accepted edit transactions, not visual geometry or individual tool modes. No UNDO/REDO/SAVE/REPLAY/EXIT event in current report; persistence and exit still require testing.
- Second schema 9/version 14 handset report: 4192 frames all VK_DIRECT, no CPU/bridge/dropped, interval mean 117.179 FPS; 9 accepted edits, 5 ray misses, two ENTER 64, one SAVED RECIPE + OBJ and one EXIT. Maintainer reports it appears to work. Save and exit/re-entry recorded; no REPLAY OK or UNDO/REDO in this report; maintainer subsequently explicitly confirmed LOAD visually restored the saved shape. Handset save/reload accepted visually, not a byte-for-byte mesh verification. Undo/redo remains host-tested only. Proceed to general-purpose actor catalog/input selection after remaining checks; no game-specific model recreation.
- Next: use [Actor Workshop guide](ACTOR_WORKSHOP.md): FPS single-player town > MENU > DEV > ACTOR LAB, aim at original calibration object, APPLY with CARVE/ADD/SMOOTH, check undo/redo, save/exit/re-enter/load and gameplay restoration. Export REPORT if issues. No handset acceptance yet, no public promotion until relink passes. Runtime recipe generation/persistent adaptive cache still pending.


## 0.9.5 Actor Workshop — work started

- Approved normalized deterministic recipe workflow recorded in DEVELOPMENT.md and ROADMAP.md. Start from verified 0.9.4 source `8dbbd5b4916824e71030ebb62cffd0b8433d824e` (versionCode 13); preserve prior APK and release. 0.9.4 Actor Lab free roam accepted by maintainer; relink not rechecked.
- Phase A committed on actor branch at `386ac9b4a4822c3dcf0b942baef68f3068fb8072`: fixed-point sculpt core, versioned bounded recipe parser/replay, undo/redo, ray picking and greedy surface mesh; synthetic fixture only. Three portable C++17 contracts passed (`-Wall -Wextra -Werror`); attribution source verification passed. Exact two overlay blob hashes verified. Phase B Android touch integration committed at `37c70dbe3e72dd9c1d468fd5faef1918a4dc668b`; exact candidate source `dffc964385e40b182663714e1256c6498c67aa84`, restricted CI pin `0a7e1ea534833fe5c6eda94dee65739a4d54572a` fast-forwarded to release CI branch; workflow triggered, result not checked. 1605 files, canonical prepared-tree SHA-256 `59a664c13d8f8c0ceefa7f4181227170a1efcd2bfa0d6ef583597aacec8a7c86`, four files changed vs verified 0.9.4 and all overlay blobs matched. Android 0.9.5/versionCode 14, permanent identity unchanged. Java export identity and Helys notices passed; Android compile and real device verification pending.
- FPS town > DEV > ACTOR LAB opens 64 cubed editable original calibration fixture. Aim center, choose CARVE/ADD/SMOOTH, FINE/MEDIUM/LARGE (1/3/6 reference cells), 25/50/100%, APPLY one stroke, UNDO/REDO, SAVE atomically stores recipe and independently derived local OBJ in config, LOAD replays recipe from clean seed. RESET/LOAD/EXIT ask for a second press if unsaved. Source uses fixed-point parameters, 512 active strokes, 64 KiB recipe and 65536 face cap; no executable inputs, no third-party sprite extraction. Geometry rebuilt only on edit/replay; editor generation is synchronous and 64 cubed only, native renderer/scene integration not yet device-validated. Core 32,64,128 replay tested; 256 and automatic selection not implemented. Windows controls, general actor import, runtime cache/async generation, GLB, materials and animation are not present. Test carve, add intensity, smooth, undo/redo, save/exit/re-enter/load, free camera and exit restoration, then proceed to C (generic input binding and asynchronous cache) after handset feedback; no polling CI. Public 0.8 remains unchanged. No new build until host tests and exact pin verification. Runtime queue/cache and adaptive quality are subsequent stages; no game-specific assets or recipes.


## 0.9.4 — signed internal APK and first handset report

- Exact source pin `8dbbd5b4916824e71030ebb62cffd0b8433d824e`, restricted CI pin `1089b43d190b1fef6f80a0651dec5d3990113f5d`; [run 50674307161](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50674307161), build job 156365237767 succeeded, including permanent signing and package/ABI/catalog/notices checks. Relink job 156368833876 in progress at the one requested check; no further monitoring.
- APK artifact 17386250637, redistribution artifact 17385841779. Both ZIP digests and all three payload checksums match. All 1604 prepared source members byte-identical to reviewed candidate backup. APK ZIP integrity and local embedded certificate match; attribution verifier passed for APK/source/kit. SHA-256 APK `526adcaa50c4d976a65c8e3404ad88882d030319cef640c2556cc56e57bd309f`, source `bc05e4ecf39419e0fcbb54ff9fe74c6266c3c90dac91ae98e04ac66373727726`, kit `16bc6ea94861cba0d481056bf97a2062b688bb936225a8530dd8eec3db9bddc9`. Android 0.9.4/versionCode 13. APK saved in maintainer Library and offered privately; public release remains 0.8.
- Fresh handset diagnostic schema 9/version 13: 5879 frames, all VK_DIRECT, zero CPU frames/bridge/dropped, interval-derived mean 118.480 FPS, p50/p95/p99 9/10/11 ms. Previous process version 12 is not current evidence. No explicit Actor Lab evidence in the exported counters; maintainer subsequently confirmed Actor Lab opens and free movement around the calibration object works on handset. Exit/restoration, surface quality and workshop editing not yet confirmed. Next: confirm exit/restoration; then implement generic Actor Workshop editing and deterministic recipe save/replay using original or permitted inputs. No build triggered.


## 0.9.2 handset request — actor-only QA Freeze/Step

- Maintainer reports FREEZE freezes player too. Source audit: GameLogic returns before ProcessPlayers/ProcessMonsters/ProcessTowners when FirstPersonQaSandboxAllowTick rejects; FPS movement input also explicitly checks QaSandboxFrozen. This is global simulation pause, not actor-only freeze.
- Next with QA view-switch fix: split manual freeze into actor-only simulation gating (skip enemy AI/animation and town NPC process while preserving player input/movement/camera and world updates). STEP grants precisely one actor tick while player remains controllable. Audit movement/interpolation and pending action interactions; preserve isolated sandbox safety and native collision. Keep full-world pause a separate clearly labeled option if needed for existing FREEZE+VK capture or specialized QA. Test ordinary gameplay, FPS/ISO actor freeze and step, view switches, save isolation and multiplayer exclusion. No new build launched from this feedback.

## 0.9.2 handset feedback — manual QA Lab view switching

- Maintainer reports presentation looks good, but switching from FPS to ISO disables QA Lab. Source audit confirms explicit `!QaSandboxSession` guards in FirstPersonIsoWorldEnabled, SwitchViewControl and compact view labels; CompactSwitchView also closes QA menu and clears freeze/step flags. The QA sandbox session itself may remain active; no evidence it was destroyed. Warp compatibility counters not yet supplied.
- Next: permit manual isolated QA sandbox in FPS3D and ISO3D with matching view-control and renderer gates; retain sandbox isolation/save routing, spawned entities, invulnerability and appropriate pause/step state. Keep automated QA and FPS-only geometry stress lab explicitly guarded or stop those specialized runs cleanly. Audit QA controls and input for ISO, test switching in both directions and legacy 2D with no leakage into ordinary saves. No new build launched from this report.

## 0.9.2 signed internal APK — relink pending

- CI run [50665938608](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50665938608), build job 156338991074 succeeded; relink job 156341829827 in progress at explicit check. No further polling. Source pin `0883a96c8b134e1a3958e3a5ccd5cfb27b38e23b`; CI commit `b09349b689a461024dd37bc387a016de31f45b33`.
- APK artifact 17381849611; redistribution artifact 17382372960. Both artifact ZIP hashes, APK/source/kit checksum list, exact prepared source digest (1603 files), kit source commit/source SHA, APK ZIP integrity/ABI/catalog/notices and embedded permanent signing certificate matched. CI verified signature and Android package/version. APK SHA-256 `4a3e5c7e64dab52bf8b2ed309cca961f81fffcf3f86114bcdab7601f795cf3f6`; source ZIP `603678316f46e4b8f4765925ee8ec6eb2a5e9f48a5a6c4eba913a8e09f4235c9`; kit `e082bc2900d869cb818c74194cc96568c0082c98df119aa202d349044d00b315`.
- Exact APK, source, redistribution kit, checksum list and certificate backed up to restricted Drive. APK saved in maintainer Library and offered privately for device testing. Test DEV RELIEF ON and WARP ON near multi-direction enemies in FPS3D, rotate/move, compare OFF and report warp_eligible/accepted/rejected/submitted. Actual device compatibility and visual warp still pending. No public promotion; 0.8 remains published. Actual texture blending/full volume and custom animated GLB actor packs pending.

## 0.9.2 — prior staging record

- Exact source pin `0883a96c8b134e1a3958e3a5ccd5cfb27b38e23b`, staged restricted CI pin `b09349b689a461024dd37bc387a016de31f45b33`; 1603 prepared files, canonical tree SHA-256 `74f910f4011b8ae7729fad8dd8979afed4aa4d7e35dc985f6f07459b093754f4`. Seven files changed versus the exact 0.9.1 source archive; all seven uploaded Git blob hashes verified. Android 0.9.2/versionCode 11, same package/signing identity.
- DEV WARP OFF/ON button, default OFF, effective only in FPS3D when RELIEF ON/DEEP/GRID is active and eligible enemy has a valid eight-direction sheet. Nearest frame stays selected, neighboring same action/phase frame contributes a bounded row silhouette correspondence; UV and palette unchanged, no generated or persisted texture, no crossfade. Reject different frame dimensions/counts, missing/single direction, incompatible or sparse silhouette, near-zero displacement and excessive offsets. Feet and top remain fixed. Cache only bounded profiles, copy neighbor profile before source decode to avoid dangling cache refs. This does not reconstruct full 3D anatomy. ISO3D retains native discrete facing, NPC single-frame path and native 2D unchanged. No simulation or collision changes.
- ACTOR_RELIEF diagnostics append warp_eligible/accepted/rejected/submitted, where submitted means successful direct geometry submission, not visible fragments. WARP toggle logged. Rejected frames retain ordinary relief/nearest frame. Abstract tests cover wrapped direction pair, midpoint correspondence, rejected inputs, measured midpoint displacement, preserved source UV/anchors and coexistence in GPU scene; C++ host 3/3 with warnings as errors, Java export identity and Helys notice verifier passed. Native Android compilation and handset QA pending.
- Restricted Drive backup uploaded: source ZIP SHA-256 `1505e89fa14a16060f68cd9d23f54ed094ba2ddcc4ef5f3be7f5c2000ee5ecd1`; docs ZIP SHA-256 `b7ffc0f6a33e5f9dc6ae550defd01e004a714ae3a603c0bbafe1a82bf4577bb5`; both ZIP integrity checks passed. Release CI branch fast-forward succeeded; initial run-ID lookup did not return a run yet. [Workflow](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/workflows/android-public.yml). No polling.
- Next: find multi-direction enemy in FPS3D, set RELIEF ON + WARP ON, move/turn around it, compare WARP OFF and export REPORT. Confirm warp_submitted > 0 and no visual tearing. If highly incompatible frames, examine rejection stats before expanding mapping; no claim of smooth texture transition or full animated GLB replacement. Continue toward generic authored model packs after acceptance. No CI polling.

## 0.9.2 plan — directional correspondence prototype

- Maintainer explicitly confirmed GRID visible in ISO3D too. 0.9.1 relief geometry/witness accepted in both 3D views; this is not full animation/quality acceptance.
- Next source stage: general adjacent-direction resolver and geometry-only silhouette correspondence for compatible locally supplied indexed frames. Preserve nearest source frame, unchanged UV and animation phase; interpolate only bounded mesh row center/width, anchored at feet and top. No extraction, persisted/generated character art or texture crossfade. Reject incompatible dimensions, empty/sparse rows, large silhouette shifts and missing direction/frame data. Single-direction actors use existing presentation.
- Integrate under a default-OFF WARP toggle, only on existing supported relief path, first FPS directional camera path for multi-direction enemies; fixed ISO native presentation stays unchanged. Native actions, frames, interactions and collision unchanged. Add counters and host fixtures. No proprietary assets added; true 3D volume, animated GLB actor packs and optional true texture blend remain separate. Use 0.9.2/versionCode 11 for internal test, then device QA before public release.

## 0.9.1 handset — both 3D submission paths confirmed

- Maintainer confirmed GRID works visually in FPS3D. Follow-up diagnostic `devx-helys-engine-autodiagnostics-1797792371516.txt` schema 9/version 10 confirms ISO3D: OFF 730 frames/4380 eligible/0 submitted; ON 1157 frames/3017 submitted/343056 triangles; DEEP 672 frames/1832 submitted/203905 triangles; GRID 374 frames/1100 submitted/115837 triangles. Total enabled ISO3D: 5949 submitted actor instances/662798 triangles, 7269 culled, zero invalid or budget fallback. Cull is expected for offscreen instances. FPS3D in this report only OFF; earlier report covers its enabled modes.
- 3356/3356 Vulkan Direct, no dropped frames, CPU fallback or Vulkan retry; aggregate 77.047 FPS, p95 17 ms. Mixed-scene average is not an isolated comparison. Counters establish submission, not fragment visibility; ISO GRID visual confirmation subsequently received (above).
- Next: directional correspondence and shared actor presentation architecture after visual confirmation in ISO3D. Keep existing native simulation and collision authoritative; no new build launched from this diagnostic.

## 0.9.1 handset diagnostic — FPS3D submission confirmed

- Maintainer diagnostic `devx-helys-engine-autodiagnostics-1797792228790.txt`, schema 9/version 10. FPS3D OFF 2001 frames/6202 eligible/0 submitted; ON 2960 frames/8429 eligible & submitted/1078384 triangles; DEEP 717 frames/1578 eligible & submitted/201744 triangles; GRID 1525 frames/3963 eligible & submitted/497537 triangles. Total enabled: 13970 actor submissions, 1777665 triangles; no invalid/capture budget/GPU budget/cull counts. This proves geometry submission, not pixel visibility or distinct actor count. Toggle events logged.
- ISO3D has zero presentations in this report; no ISO3D acceptance yet. Overall 7836 frames, Vulkan Direct 7831, 5 drops associated with surface wait, no CPU fallback or Vulkan retry; 117.990 FPS aggregate, p95 11 ms. Mixed-scene average is not an isolated performance comparison.
- Next: ask maintainer whether cyan/blue GRID was actually visible and test ISO3D separately. If GRID is invisible despite submissions, inspect direct material/render visibility before investing in direction warp. No new build launched from this diagnostic.

## 0.9.1 signed internal APK — relink pending

- CI run [50662475970](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50662475970), build job 156328131856 succeeded; relink job 156331167323 in progress at explicit check. No further polling. Source pin `7bec25fbf4602af0ee0b05330d709a9cde167104`; CI commit `eaade6af2338c305b412dc31fe4ad60283187894`.
- APK artifact 17381031704; redistribution artifact 17380344164. Both artifact ZIP hashes, APK/source/kit checksum list, exact prepared source digest (1603 files), kit source commit/source SHA, APK ZIP integrity/ABI/catalog/notices and embedded permanent signing certificate matched. CI verified signature and Android package/version. APK SHA-256 `011f5386de0d7888936489ccfe58fbade49bf135edfbc3105dc99f02aa2b5b77`; source ZIP `d7921ee8f69ee73746d3ca90f95b14f0622660a11c3ac8e431e68aebd0bf2551`; kit `c3bad2fdba893b9971bc8f01d5314d6259379a5f2b8981e65cbb0384162e3d2b`.
- Exact APK, source, redistribution kit, checksum list and certificate backed up to restricted Drive. APK saved in maintainer Library and offered privately for device testing. Test DEV OFF/ON/DEEP/GRID in both 3D views, export report and read ACTOR_RELIEF counters. Grid visibility and handset acceptance still pending. No public promotion; 0.8 remains published. Actual directional warp and custom animated GLB actor packs pending.

## 0.9.1 — prior staging record

- Exact source pin `7bec25fbf4602af0ee0b05330d709a9cde167104`, staged restricted CI pin `eaade6af2338c305b412dc31fe4ad60283187894`; 1603 prepared files, canonical tree SHA-256 `fb6b3b994fa1c5add37f47d8934b392ba9ff1975edd609acde94f0070ab2bad3`. Ten files changed versus the exact 0.9 source; all ten uploaded blob hashes verified. Android versionName 0.9.1/versionCode 10, same package/signing identity. Reserve higher versionCode for subsequent candidates (0.10 will not reuse 10).
- DEV relief button cycles OFF (default), ON (normal), DEEP (3x shallow thickness, at most 0.45 world tiles), GRID (same depth plus visible UV triangle-grid/palette witness in Vulkan direct). GRID is an alpha-masked UV witness, not a polygon edge overlay outside the silhouette; indexed bridge/probe and CPU retain native colors. No gameplay, occupancy or collision change.
- Successful direct presentations aggregate ACTOR_RELIEF by FPS3D/ISO3D and mode 0/1/2/3: eligible, accepted, invalid, capture budget, submitted actors/triangles, GPU budget and culled. Values are sums across presented frames, not counts of distinct actors or visible pixels. Toggle transitions logged. No claims of physical visibility from counters alone.
- C++ host tests 3/3 with warnings as errors, Java export identity and Helys notice verifier passed. Deep 3x, foot anchoring, debug palette flags, ordinary billboard coexistence, and mode/view counters covered. Shader compilation/native Android and handset acceptance still pending. No new game assets added; actual directional warp and custom animated GLB actor packs remain pending.
- Restricted Drive backup uploaded: source ZIP SHA-256 `b3ef0a717b96bcf7dbcb67cf79e4cc5e0d3df82b12fbaac8868484ef606dfc6f`; docs ZIP SHA-256 `dd3a81b1056143356b8b6abbb46d0c423a5753abd75866707e633405327e2528`; both archives integrity checked. Release CI branch fast-forward succeeded; initial run-ID lookup did not return a run yet. [Workflow](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/workflows/android-public.yml). No polling.
- Device next: compare OFF/ON/DEEP/GRID close up, export REPORT from both 3D modes. Confirm accepted/submitted counters, visible grid, then proceed with directional correspondence. Keep 0.8 public release untouched. No CI polling.

## 0.9 initial handset report — relief not visually distinguishable

- Maintainer reports no discernible visual difference after testing. Diagnostic `devx-helys-engine-autodiagnostics-1797790181599.txt` (schema/version 9): 3970/3970 Vulkan Direct frames, 0 CPU fallbacks/drops/retries; 3141 FPS3D and 654 ISO3D presentations; aggregate interval average 115.266 FPS, p95 11 ms (mixed scenes, not an isolated relief benchmark).
- The current report does not record toggle transitions, eligible actor counts, fallback reasons or emitted relief geometry. Thus it cannot establish relief actually reached the renderer. The camera-facing geometry also has at most 0.15 world tile depth (often less) with unchanged UV and lighting, so a subtle or invisible difference is plausible even when active. Do not mark visual QA passed.
- Next: instrument toggle, per-scene eligible/accepted/fallback/actually submitted relief counts, and add an optional obvious debug wireframe or depth tint/strength comparison to validate geometry in both 3D paths. Keep original renderer comparison and native simulation/occupancy unchanged. After verification, proceed to directional correspondence and meaningful presentation improvements. No new build launched from this report.

## 0.9 internal Android candidate — signed APK ready, relink pending

- CI run [50659389320](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50659389320), build job 156318532250 succeeded; relink job 156321813662 in progress at maintainer's explicit check. No further polling. Source pin `162570b93fcee282fa017cee76aab6aabdc77e14`; CI commit `f1be629bf326679c80edbffebe17fff45a07002c`.
- APK artifact 17379763291; matching redistribution artifact 17379813109. Both artifact ZIP hashes, APK/source/kit checksum list, exact prepared source digest (1603 files), kit source commit/source SHA, APK ZIP integrity/ABI/catalog/notices and embedded permanent signing certificate matched. CI verified signature and Android package/version. APK SHA-256 `bb3b69017e04f173a46d306db76952e84be1e6714b9fb4531144888770da49d8`; source ZIP `bd55015ddc4c30d8f7a36a11346202416824d8e733c20ec5f14685409f628e19`; kit `cd6906f0e8bf0b668fd578f5870281c9bb1a735be4212aef5d7cb0a0095d90f7`.
- Exact APK, source, redistribution kit, checksum list and public certificate uploaded to restricted backup. APK saved in maintainer Library and offered privately for device testing. Initial handset feedback recorded above; relief visual acceptance pending. 0.8 remains the public WIP release; 0.9 is internal only until relink and acceptance. Test DEV RELIEF ON/OFF in FPS/ISO 3D; actual directional warp and custom animated GLB actor support remain pending.

## 0.9 internal Android candidate — prior staging record

- Source pin `162570b93fcee282fa017cee76aab6aabdc77e14` (prototype plus versionName 0.9/versionCode 9; same package/signing identity). Prepared tree: 1603 files, SHA-256 `c97de48ea233184049e9f6a864887cde356c981ef839986517d87093543e3ec5`; six files changed from exact 0.8 source. All six Git blob hashes verified against the pin.
- Re-ran C++ portable tests 3/3 with warnings as errors, Java export identity and Helys notice checks passed. CI candidate commit `f1be629bf326679c80edbffebe17fff45a07002c` staged in restricted repo. Release CI branch fast-forward to the staged commit succeeded; initial run-ID lookup returned no run yet. Do not poll; [workflow](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/workflows/android-public.yml) and [CI pin](https://github.com/dryadelder-sudo/Diablo-fps-android/commit/f1be629bf326679c80edbffebe17fff45a07002c). This is a private test candidate, not promotion: no directional warp or animated GLB actor import yet; default relief OFF. Handset acceptance, Android compile and independent relink pending. Public 0.8 stays latest release.
- Restricted Drive uploaded 1603-file candidate source ZIP SHA-256 `6ac13acd88286a3bb799c1fc686adfce5ffebc1157826016400d5eb4c44d51e9` and eight-file documentation ZIP SHA-256 `e3251b97b137604f781c42e4d4ac1f54c1a1c1b8306c0ca503e587724f67ee73`; ZIP integrity verified.
- Next: check CI only when asked, deliver verified signed APK for device testing per AGENTS.md; compare RELIEF ON/OFF in FPS/ISO 3D, alpha edges, depth, feet, animation, frame rate. Then direction correspondence and replacement packs.


## 0.9 — active development, not released

- Resume on branch `helys-0.9-actor-relief`, [draft PR #2](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/pull/2). Code pin `f818f1f4f5d939d225a8db5cc84b119e33a20b11`; documented checkpoint `3530b2e2c10cf240ba2a459537c47181b9abe875`.
- Optional generic actor sprite relief with shared GPU FPS/ISO and software FPS, default off. Portable C++ 3/3, Java export identity and Helys source notice verifier passed. No Android compile, build, relink or merge yet. Direction warp/blend, replacement model pack and animated GLB integration are pending.
- Resume exactly from the branch's [ACTOR_PRESENTATION.md](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/blob/helys-0.9-actor-relief/ACTOR_PRESENTATION.md). Next: validate prototype on Android, then directional correspondence and replacement pack stages. 0.8 stays latest signed and published APK.

- Restricted Drive backup uploaded: 1603-file prepared source archive (only five files differ from the 0.8 prepared source), SHA-256 `b873e440787ec8575ba9ec676bce26ea4a322db1f33c9bbc147e008fdd894432`; eight-file documentation archive SHA-256 `2572368a66e85557a7c2e6684a58bdddd073651880cc167ee10ac4f4e0a52e0c`. Both ZIP integrity checks passed; uploaded successfully. No APK for this checkpoint.

## 0.8 / Build #8 — public WIP pre-release

- Merged PR #1; immutable code pin `9e91026f4dad1f9818f5b0d631d8b4064ed09313`; private CI commit `3ae92ef47de5d971be7f1d4d238d9cd95a223af5`; run [50635838371](https://github.com/dryadelder-sudo/Diablo-fps-android/actions/runs/50635838371) queued at launch. No polling unless requested.
- Prepared tree: 1602 files, `c4f069ae00c781d7e88c6112cd476d00a3f4644c499711335440a745d5266988`. Android version 0.8 / code 8; permanent signing identity retained in CI configuration.
- Bounded step-up/down and shared FPS/ISO visual height presentation, 130 ms elapsed-time easing; physics remains on exact support height. Original 2D, generated collision and NPC occupancy unchanged. Host C++ tests 3/3, source notice and Java identity passed. Android build job `156244746948` succeeded; relink job `156248429554` succeeded; evidence artifact `17371136245` verifies independent recipient-kit rebuild/relink and both modified library markers. Signed APK artifact `17369559385` downloaded; ZIP and APK SHA-256 verified, APK ZIP integrity passed. SHA-256 `a516b0843e38b797e2bdd9a2e19f5bbb66f43d0b7f960fd11e25c004aa33354e`. APK delivered privately for testing and backed up to restricted Drive. Latest signed and published APK is 0.8; handset threshold/NPC routing and Windows runtime acceptance remain pending. Public [v0.8 WIP pre-release](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/releases/tag/v0.8) targets exact built pin via `build-8`. All three artifact archive digests and APK/source/kit checksums verified; public release digests match. Source SHA-256 `c229272a1ce9deea873c6e35d51638d9d2b5be8c10dfe840a2bcd5ab8a820651`; kit SHA-256 `599bdef67cd5bb29e88581a81eea97223f943569dee142e03361994e0bf85d46`. Seven uploaded assets plus two GitHub-generated archives; MODEL_IMPORT.md expanded on main and attached. Permanent signing certificate fingerprint matched. No further CI polling.

## Active release line

- **0.7 / Build #7 / Android versionCode 7 — signed internal test APK; relink pending**. Reference art
  no longer has legacy static collision in prepared single-player 3D town.
  Generated procedural props and authored models retain mesh-derived blockers;
  legacy 2D and dungeons retain their original navigation. Actual actor/object
  occupancy, bounds, void, explicit water/bridge properties and real transition
  guards remain authoritative. FPS and ISO share scene base-circle clearance;
  ISO still tests the centered destination and swept edge, FPS free motion.
  Three C++ tests passed with `-Wall -Wextra -Werror`; source attribution verifier
  passed. Java/Android compilation, signed package and packaged Helys notices passed.
  Independent relink and device QA pending.
  Candidate source pinned to `927b4a26ec5b191a8c062db1551b8f7eef095ae5`; restricted CI commit `3cd53e43b4f8405a957179eec2a8f941ceec60d3` run `50630558957` (build job `156228145571` succeeded; relink job `156231927409` in progress on explicit check).
  Signed artifact `17367603737`, redistribution artifact `17368640359`.
  APK SHA-256: `8e60f6d6159ee9526e2d1779f0e73638fb35d96fc5a9771384c7b0a55a86bae9`.
  Source ZIP SHA-256: `e9917221e4c5202ff596a6a597b222cacb2feda621da3079fcd1b0210d6ba43d`.
  Redistribution kit SHA-256: `dc781fba32a73529002f88017b4d36f7bc23b4f1ab908ae8c96600a50f28879f`.
  All downloaded archive digests, exact prepared source, package integrity,
  public certificate and Helys attribution in APK/source/kit matched.
  Standalone APK delivered privately to maintainer for internal testing.
  Exact APK, source, kit, checksums and certificate backed up privately (sizes verified).
  Maintainer explicitly allows private testing before relink completion; public
  promotion requires successful independent relink. No monitoring until requested.
  Prepared tree: 1602 files, `efc8189e27af5939bf57f31a5fbf91350016d372336abaff296e3f621cdb59d6`. Last fully verified release: 0.6; latest signed test APK: 0.7.

- **0.6 / Build #6 / Android versionCode 6 — verified signed CI build**.
  Host C++ tests 3/3 pass. Public source pinned to `9c5a8e6280c056b6727542da09f4afaed69eb790`; private CI commit
  `5e76219f332d07512b91c8feead83c93ecceed7e`; run `50625083474` succeeded (build and independent LGPL relink).
  Prepared tree digest `fce3b438f513ff0f498d328486de87c849b3b966c13afc546a17cee8dfad000c` (1599 files).
  Signed APK artifact `17366072189`; redistribution artifact `17365838135`;
  relink evidence `17366428154`. All downloaded archive digests and release SHA-256 sums matched.
  APK SHA-256: `76c7bc3a696b6795336f6287bf99c6da804e3a6a311e392ed313aef9b1f56e88`.
  Exact source ZIP SHA-256: `0cf9042aa76d4b10ff9baf352637a488dd0cd76c0aa544542aba32e96bab4c68`.
  Redistribution kit SHA-256: `7d9494a72e09c880269010d692a398d6948bb6ef1d5ef510fe04deb460ae2126`.
  CI verified the permanent signing certificate, package identity and notices;
  independent recipient-kit rebuild/relink confirmed both modified library markers.
  Standalone APK delivered to maintainer; exact source, APK, recipient kit,
  relink evidence, checksums and public certificate backed up privately (sizes verified).
  Physical Android acceptance and Windows build/runtime still pending; not a public binary release.
  Attribution changes after the pin are reserved for the next version.

- **0.5 / Build #5 / Android versionCode 5 — verified signed CI build**:
  shared facing, doorway geometry-aware navigation, GLB import and user documentation.
  Source pinned to `f0bddba3f75236645196a3c48a330a7dcb231001`; CI commit
  `53e1cc876810ec7e98c78304ad13daed1a51c08b`. Run `50612301705` succeeded
  (build and independent LGPL recipient-kit rebuild/relink).
  Signed APK artifact `17360543794`; redistribution artifact `17361121492`;
  relink evidence `17361915425`. Downloaded archive digests and all three
  release SHA-256 sums matched. APK SHA-256:
  `71ac76e03d496368541e0eb16154df530cfed114ccf69a525d98834e7e3dd826`.
  Exact source ZIP SHA-256:
  `8a169c35d5837c0e0cdc1fcb5064e028e9e02238400018f887f0656dbff0c0d7`.
  Redistribution kit SHA-256:
  `5291e8c2c10455dabca045f0179d94615fa373507c6e650be97623019e80282c`.
  Host C++ tests (3/3), CI Java contract, ARM64 build, package identity,
  permanent certificate, catalog/notices and independent relink passed.
  Standalone APK made available to the maintainer. Exact source, APK,
  redistribution kit, relink evidence, checksums and public certificate
  backed up in the restricted maintainer Drive folder (file sizes verified).
  Initial 0.5 Android handset report received; full acceptance and Windows
  tests remain pending. Not a public binary release.

- Public development: `main`, source overlay. Private personal work remains
  separate and is not included in this repository.
- Previous verified CI build: **0.4 / public Build #4 / Android versionCode 4**.
  Candidate source pinned to commit `a7a7c9bf5879b0ff66e8ae6d6b9826629dd64172`.
  Maintainer CI commit `b93ec36f9b09dda835a6c7163d6ec3b94679ef12`;
  run `50604148230` succeeded (build and independent LGPL relink).
  Signed artifact `17357242953`; redistribution artifact `17357506888`;
  relink evidence `17358121538`. Downloaded archive digests and all three
  release SHA-256 sums matched. Verified standalone APK SHA-256:
  `2934323973eea30ca178b6d2e54c2df478f8900e5bd9d2cdbf266ee0bb15f1c7`.
  APK made available to the maintainer; source, docs, APK and redistribution
  and relink archives backed up privately. Initial 0.4 handset QA received; see below.
- Android application ID: `org.helys.engine`. The permanent 0.1 public
  signing certificate and key identity are unchanged. See [AGENTS.md](AGENTS.md).
- Previous verified source: 0.3 / Build #3 / versionCode 3, commit
  `20ee5deb5fcde16ae5064ca787ddec0f257f3504`.
  Release run `50596658013`; signed artifact `17353974947`;
  redistribution artifact `17354004847`; relink evidence `17354956798`.
  Verified APK SHA-256:
  `cf8fb2aed9d415cd6f0ad9652873d2f424def9e4f6cd75c3faf2f735bd43175f`.
  ARM64 package/signing, catalog, exact source and independent LGPL relink
  passed. The downloaded standalone APK was offered for maintainer testing.
  Build #2 source `5fbe017644a1d7d0d9ae48fccfde49f42a0eadee`,
  run `50592116957`; Build #1 source tag `build-1` remains immutable.

## Current implementation

- Vulkan direct FPS and ISO 3D share world geometry; native 2D remains
  reference/fallback; ISO uses native tile-based navigation; FPS retains free
  continuous movement.
- Live editor retains placements, rotation, scaling, quarter-tile/numeric
  transforms and detached Blank Canvas. No save-format or asset change.
- Attributed standalone catalog: 14 meshes including the well, 31,020
  triangles; stable IDs; catalog SHA-256:
  `3d419eb0ed8165bb4614fddb25afe8790395de1794d977d1f955534f87a57113`.
- Android exports remain separate public/debug paths. Package identity and
  save/configuration locations are unchanged.

## 0.3 handset evidence and 0.4 implementation

- Previous 0.3 report: `HELYS AUTODIAGNOSTICS schema=9 version=3`.
  23,798 Vulkan-direct frames; 3,438 ISO 3D and 19,526 FPS producer frames;
  mixed session average 107.664 FPS and zero Vulkan retries. Catalog bytes
  loaded directly from APK, expected fingerprint and 14 models verified.
  Initial scene collision records 6044 open, 2067 blocked, 4433 native cells,
  5 suppressed props and 3 clipped native groups. These counts are not
  location-specific. Additional appended older report must not be mixed into
  current-version statistics.
- Tester reports entering model through the rear in both FPS and ISO 3D.
  Center-radius rasterization (0.22 tile) can miss thin surfaces between
  centers. Reproduced on the user's actual transformed model locally: 21
  blocked cells under 0.3 versus 43 with the conservative wall coverage.
  That comparison does not imply precise physics or a handset retest.
- 0.4 rasterizes actual actor-height authored wall surfaces against tiles,
  independent of triangle winding, including shifted, rotated and vertically
  projected faces. A deterministic grid-line tie-break avoids blocking both
  sides solely on exact boundary contact. Ground/roof outside actor height,
  interior space and sufficiently wide real openings remain unfilled.
  Generic prop collision stays unchanged; native protected interactions
  retain authority. Navigation remains tile-quantized, not triangle physics.
  `ARCH SCENE COLLISION` logs additional cells reached by wall coverage.
- Independent controls: camera FPS/ISO 3D; 2D/3D independently enters or
  exits the chosen 3D camera (F10/F11 and separate controller actions).
  ISO 3D requires the supported Vulkan single-player path; CPU fallback stays.
- Tester reports World Editor information lines intersect the Xiaomi 15T
  display camera cutout. Android publishes display-relative left/right
  cutout safe insets; editor panel, map and hitboxes share the offset,
  without changing overall Vulkan surface or UI appearance. Diagnostic
  `ARCH EDITOR SAFE` logs the logical inset values.
- Host C++ tests 3/3 passed in the verified previous prepared snapshot with
  the 0.4 overlay changes. Local JDK compiler unavailable; existing Java
  export contract test runs in pinned CI.
- Pinned Android CI, package/sign/relink gates passed; downloaded APK
  checksum and archive integrity matched the release manifest.

## 0.4 handset evidence

- Current report: `HELYS AUTODIAGNOSTICS schema=9 version=4`.
  61,453 Vulkan Direct frames, including 37,117 FPS, 18,985 ISO 3D and 5,351
  native ISO 2D producer frames (the remainder are other producers). Mean
  interval-derived FPS 91.120; p95 18 ms, p99 23 ms. No Vulkan retries,
  CPU fallbacks or dropped frames. Mixed workload, not a controlled benchmark.
  Catalog APK fingerprint matched. The initial scene records 6027 open,
  2089 blocked, 4428 native cells and `wallExtra=171`. Editor reports logical
  width 1039, left inset 58, right 0; visual cutout clearance in both landscape
  orientations still needs confirmation. Do not mix appended previous process
  totals with this report.
- Tester confirms rear walls no longer permit passage, but Pepin's intended
  door into the interior also blocks entry. This is a remaining collision
  regression, not evidence that every doorway or wall is correct. Screenshots
  and report confirm the three separate views run. Remaining acceptance:
  doorway and oblique collision, CPU fallback, cutout in both orientations,
  persistence and in-place update with saves retained.
- **Follow-up implemented in 0.5 / Build #5.** See ROADMAP.md for common facing
  across the three views (continuous FPS, eight-direction ISO 2D and ISO 3D),
  doorway clearance, and external World Editor model import from Android
  Download/Models and Windows Documents/DevX-Helys-Engine/Models. See the verified build and pending acceptance below.

Keep this file current at every meaningful handoff. Repeatable process:
[DEVELOPMENT.md](DEVELOPMENT.md). Mandatory continuity and signing:
[AGENTS.md](AGENTS.md).

## 0.5 implementation and acceptance

- Shared native-facing conversion: continuous yaw in FPS; nearest of eight
  world directions on entry to either ISO variant. ISO to FPS uses current
  actor facing. Standing-animation update deferred if native action is busy.
- Doorway navigation retains actor-height solid triangles and coarse diagnostic
  supercover, but checks real circle clearance in FPS and center-to-center
  authored edge clearance in native/ISO pathfinding. Host narrow-door and
  rear-wall checks pass; Pepin's actual door requires handset verification.
- Local static GLB importer supports up to 32 custom slots after 14 immutable
  built-ins, 16 MiB/file, 20,000 triangles, 65,535 vertices, up to 5 opaque
  materials, embedded PNG/UV0 and base-color factors. Android SAF selection
  uses private copies; Windows Documents/F12 source implemented, not compiled.
  Stable immutable slot IDs, missing-slot placeholders, no auto-fit of custom
  assets; original GLBs remain external. Full instructions in README and
  MODEL_IMPORT.md. Other formats, transparent materials and animations
  remain unsupported.
- Portable C++ regression tests pass (3/3); Android CI Java contract,
  native/package compilation, permanent signing identity and independent LGPL
  relink passed. Next: test actual device update without uninstall, facing
  across views, real doorway traversal, rear walls, custom GLB import and
  persistence, both landscape cutout orientations and CPU fallback. Windows
  build and runtime testing are separate and have not yet been performed.

## 0.5 initial handset QA — 2026-12-20

- Report `HELYS AUTODIAGNOSTICS schema=9 version=5`: 28,246 Vulkan Direct
  frames, including 22,959 FPS, 1,415 ISO 3D and 3,872 native ISO 2D producer
  frames. Interval-derived mean 114.428 FPS; p50 9 ms, p95 12 ms, p99 16 ms;
  zero drops, Vulkan retries and CPU fallbacks. Mixed workload, not a
  controlled performance comparison. The appended version=4 report is
  independent and is excluded from these statistics.
- The APK catalog fingerprint matched and 14 built-in models were reported;
  custom models loaded=0, rejected=0, so import acceptance is not established.
  Editor safe inset: logical width 1039, left 58, right 0.
- Tester reports remaining apparently invisible legacy 2D collision in 3D
  and requests water depth, non-walkable water, and traversable bridges.
  Initial scene log: open=6021, blocked=2117, native=4406, model=695,
  authored=74, hiddenProps=12, clippedNative=11, wallExtra=203.
  Native counts include unresolved/void/protected cells and do not identify
  the particular obstruction. Source review confirms native fallback is
  deliberate: the generated query returns undecided for Native/protected
  cells, and the navigation rebuild only clears owned or unrepresented
  native static solids outside the protected set. It is not proof of the
  precise blocked doorway cause. Add per-position reason diagnostics.
- Next planned scope **0.6**: shared 3D navigation based on explicit surface
  and obstacle ownership, with legacy static collision isolated to reference
  2D and deliberately retained visible fallback contributors where necessary.
  Preserve indispensable native gameplay semantics (actors, triggers, bounds,
  stairs and dynamic solid objects) independently of old static art solidity.
  Define original generic terrain water/depth, banks and walkable elevated
  bridge surfaces; both FPS and ISO 3D must query the same surface/obstacle
  policy, not globally clear water tiles beneath a bridge. No changes to
  the native 2D collision map or user save identity. See ROADMAP.md for
  acceptance criteria. 0.6 implementation and CI gates are complete; see below.

## 0.6 verified CI implementation

- Explicit surface grid: native, ground, water, bridge; per-tile metadata
  independently persisted atomically as `world-surfaces-v1.txt`. A malformed
  file is not overwritten. Water surface is recessed 0.30 tile; original
  procedural indexed water/deck materials, vertical bank/deck-side faces
  in both Vulkan views. Flat CPU reference uses new material without depth.
- Legacy static art properties are isolated from real gameplay guards;
  unrepresented source cells open, while genuinely visible native fallback
  retains its static collision. Authored/generic geometry remains solid.
  Dynamic objects, actors, trigger/stair cells, bounds and void retain authority;
  unknown art-only specials remain visually protected but do not by themselves
  force unseen solidity. Diagnostic ARCH BLOCK QUERY identifies near-player
  native static fallback, protected/void, solid mesh, water, or FPS
  actor/object rejection; speculative path queries are labelled accordingly.
- World Editor ISO map pin actions GROUND/WATER/BRIDGE/SURF RESET save immediately.
  Original native art is not classified automatically; paint surfaces explicitly.
  Native 2D stays unchanged. Generic bridge deck at z=0 connects neighboring
  walkable tiles above water at z=-0.30; outside adjacent bridge tiles the
  water remains blocked. No stacked/ramp navigation or unsupported CPU height
  rendering is claimed. Original test fixtures cover width, bridge removal,
  protected guards, malformed persistence, surface heights and terrain cache.
- Remaining: device acceptance
  of appropriate painted surfaces and doorway/legacy collision, facing,
  editor/GLB persistence, in-place update and CPU/native 2D fallback.
  Windows compile and runtime are separate pending checks.

## 0.6 handset QA — 2026-12-20

- Tester reports legacy 2D collision remains active in ISO 3D. Legacy
  art is intentionally retained as a visual placement reference in the
  editor, not automatic collision authority in 3D.
- At the same NPC location (Pepin), FPS permits going around the actor
  while ISO 3D blocks the route. Screenshots show both views; this is a
  tester-reported movement discrepancy, not yet an identified code cause.
  Possible contributors include native static tile flags, pathfinding
  prefilters, actor occupancy and diagonal/edge clearance.
- 0.7 priority: separate reference art from static collision ownership;
  use the same scene-derived solid/surface and actor/object rules for both
  3D views, retaining continuous FPS motion and tile-based ISO motion.
  Audit all ISO destination, path and movement-edge checks for independent
  legacy static vetoes. Preserve legitimate gameplay guards and native
  2D collision unchanged. Verify with original generic test fixtures and
  physical testing; a continuous FPS path need not be tile-reachable if
  the available clearance is genuinely too narrow for ISO movement.
- Water/bridge acceptance, editor persistence and Windows tests remain
  pending. No new build requested by this report.

### 0.6 source audit following handset feedback

Audited local copies against the exact verified 0.6 CI source ZIP (all six
relevant source files byte-identical). Confirmed three distinct issues:

- `RebuildArchitectureNavigation` preserves Native ownership where reference
  art remains visible, and `ResolveSurfaceCollision` returns -1 there,
  permitting `IsTileNotSolid` / `IsTileSolid` to read original static flags.
  Protected cells also return -1 before mesh/water tests. Distinguish dynamic
  actor/object occupancy and real protected surfaces from legacy static art.
- `ArchitectureCollisionGrid::GameplayAt(x,y,Enabled)` blocks authored
  geometry touching tile centers in ISO, while FPS uses the base cell and
  fractional circle tests. A compiled generic shifted-wall probe confirmed
  ISO cell=blocked, FPS cell=open, center does not fit, offset fits.
  This is a genuine distinction between discrete and continuous movement.
- ISO uses `CanStepNative` neighbor-corner veto plus `FirstPersonArchitectureStep`
  swept mesh clearance, `PlrDirOK` side-cell veto, and controller
  `IsPathBlocked`. FPS free-tile commit still checks native corner policy
  but with the FPS-specific cell query. Both modes use `PosOkPlayer`,
  including town NPC occupancy. Do not remove actor guards; replace redundant
  legacy static corner rules in 3D with scene-aware swept clearance including
  terrain and dynamic objects. Native ISO 2D remains unchanged.
- Probe confirms legacy fallback returns -1 for retained native-solid
  references and protected cells; exact cause at the reported NPC position
  still requires coordinate-specific device collision evidence. No code change
  or CI triggered during this audit.

## Attribution packaging — staged in 0.7, after the pinned 0.6 source

The development branch contains the version-independent Helys attribution,
contribution ledger and updated modification notices in both repository and
prepared source. Android packaging and recipient kit copy the exact notice;
Windows packaging includes the matching LICENSE resource. The existing
Show Credits screen prepends Helys attribution and retains all upstream lines.
These changes do not retroactively alter the already pinned 0.6 release
artifacts; include them in the next versioned build and verify with
`tools/verify_helys_notice.py`. Android compilation and packaged notice verification passed in 0.7; Windows packaging remains unverified.

## 0.8 height navigation — pending full validation

- Candidate branch `helys-0.8-height-navigation`; implementation/test source commit `605d1875ebb93f2e35b1ff84c94edd5ec81e81d7` on the 0.7 documentation HEAD. This is not a new APK, release pin or promotion. Last signed device-test APK remains 0.7.
- Maintainer 0.7 screenshots: visible low threshold appears to stop FPS entry; centered ISO cannot route behind adjacent NPC. These are observations, not proof of the exact blocker. The source previously clipped authored collision faces to a constant z=0.06..1.1 body band.
- Candidate adds a bounded 0.30-tile flat authored support height, runtime body clearance at the raised datum, shared ISO/FPS queries and raised camera/ISO player display. Generic prop blocking, native dynamic occupancy, legacy 2D and water rules retained. No changes to assets or save data. No claim of general ramps, stacked floors, continuous vertical physics or actual doorway success.
- Recovered the exact 0.7 prepared source ZIP from its known redistribution artifact; verified SHA-256 `e9917221e4c5202ff596a6a597b222cacb2feda621da3079fcd1b0210d6ba43d` and matched all three changed baseline blobs. Applied the candidate byte-identical to source commit. All three full C++17 tests passed with `-O2 -Wall -Wextra -Werror`, Helys attribution checks passed, and Java ExportIdentityTest passed using the local JDK 21 compiler module (CI JDK 17 toolchain still pending). No native package, signing or physical acceptance performed; no CI triggered. Next prepare the exact 0.8 release pin, version bump and restricted manifest/workflow after reviewing integration.
- Next: use the ROADMAP 0.8 acceptance checks, address remaining ISO NPC clearance based on diagnostics, then execute the documented signed release workflow. Do not monitor old/new CI unless asked.

## 0.8 release candidate — smooth height presentation

- Implemented shared local-player render height easing (130 ms cubic smoothstep;
  elapsed-time based, no per-frame rate dependency) across FPS and ISO 3D.
  The physical support and body collision remain exact and immediate; rendered
  eye and local actor follow the easing. Reset on level change, legacy view,
  stale frame gaps and teleports; preserve state on direct FPS/ISO switch.
  Prepare scene props before evaluating the first ground sample and request
  redraws while easing. No new save fields, assets, or altered NPC occupancy.
- C++ warning-as-error contract tests 3/3 plus Java ExportIdentityTest (local
  JDK 21) and source Helys notice verifier passed. New easing tests cover rise,
  fall, frame partitioning, target reversal and reset. Actual native compilation,
  Samsung/Xiaomi or other Android runtime and ISO NPC clearance remain pending.
- VersionName 0.8, versionCode 8; prepared tree 1602 files, digest
  `c4f069ae00c781d7e88c6112cd476d00a3f4644c499711335440a745d5266988`.
  Signed Android CI will be pinned to the merged source, not a local candidate.
  0.7 remains last signed internal test APK until new build succeeds.

## 0.9.3 — manual isolated QA camera and actor pause (2026-12-20)

- Based on exact 0.9.2 signed internal source `0883a96c8b134e1a3958e3a5ccd5cfb27b38e23b`. Tester reported QA Lab disappearing on ISO and FREEZE stopping the player. Preserve the isolated sandbox, god mode, spawned actors and pause state across FPS/ISO 3D switches; reopen LAB MENU via DEV after switching. Automatic QA, active geometry stress, CPU and multiplayer restrictions remain.
- FREEZE ACTORS holds native monster/towner processing and their 3D rendering interpolation; player movement and other world ticks continue. External combat/missiles can still alter actors; this is not invulnerability. STEP ACTORS schedules one actor tick, then holds; repeated presses before a tick coalesce. PAUSE ALL stops world simulation separately. All controls are single-player sandbox-only; level change and lab exit reset pause. Geometry Lab remains FPS-only; VK capture remains in DEV.
- Host contract checks: three standalone C++17 tests with warning-as-error, Java ExportIdentityTest and Helys notice verifier passed. Device testing and full native Android compile remain pending. Test FPS→ISO→FPS with frozen actors, walking around NPCs/enemies, one STEP, PAUSE ALL/resume, lab exit, ordinary save isolation, relief/warp modes and performance. No new assets, no save fields. Keep 0.8 public stable until acceptance.
- Version 0.9.3 / code 12; 1603 prepared files; tree SHA256 `752b3baedcdff1229db809401baec2a6f848d500643c3339ca2084604674986f`; exact public overlay pin `c937ef7c052085468dbd8b0b1dd7bf2ec18445e9`; restricted CI commit `956a9e959df3c3f272b8f58f67e270f7a2c5dc72`. Signed ARM64 and independent relink workflow is prepared. Do not monitor Actions until explicitly requested; send Action link on trigger, direct APK when successful and explicitly checked.

- Candidate backup source ZIP: https://drive.google.com/file/d/1N1kG1d1q35Yc1li3bp9aHLn5u_uuwqYL/view?usp=drivesdk SHA256 `a455474d170191eefc25f9218e192ca083ad0fb380c6b353bf02ba11891cc310`; docs ZIP: https://drive.google.com/file/d/1Rr1NDnSlQEfzUFGPNvitfZao7TYLmcEm/view?usp=drivesdk SHA256 `8910ab7e245d7b9c70fbd2d6f54e4382db5c2d687c13b705550c26e8ee26822b`. Both archives passed ZIP integrity tests; candidate backups are not signed APKs.

- 0.9.3 CI run `50668882271`: build and independent LGPL relink both success. ARM64 artifact `17383543677`; extracted APK SHA256 `31817e4442326545715a0e9b399b726b6dffb38bfd22eedc6581197efca028ce`, 12235525 bytes, verified against CI checksums and artifact digest. Physical QA pending; no public promotion.

## 0.9.4 — Actor Workshop / visual hull prototype (2026-12-20)

- User requested an empty canvas accessible directly from the menu, with free roaming. Implemented DEV > ACTOR LAB from FPS in normal single-player town (not title screen, dungeon, multiplayer, existing blank editor or isolated QA session). Reuses detached blank-camera movement, no native actor billboards/props, procedural grid floor. The regular scene and editor files are not changed; this is a detached view, not a separately save-isolated game session. EXIT ACTOR returns to the native scene and original yaw/pitch; FOCUS recentres on the stationary sample, GRID toggles a face-edge/diagonal texture witness, not hardware wireframe. Camera view toggles are blocked in this first FPS-only workshop.
- Generic independent visual-hull header: eight calibrated bottom-up orthographic masks, dimension/empty-mask validation, 8–32 bounded voxel resolution, intersect mask rays, emit correctly outward-facing exposed voxel quads. Original abstract asymmetric calibration object, 24³, synthetic eight masks; no game character assets or converted artwork. Not a real rig, not texture projection. User import, higher-resolution mesh smoothing/decimation and GLB export remain next stages. No game assets, save fields or signing key changes. Test free roam around all sides, grid, focus, exit, FPS and renderer fallback, editor file isolation. Scene rendering not yet physically validated.
- Three standalone C++17 warning-as-error tests passed including new eight-mask, bounds, normals, invalid input and volume tests; notice verifier passed. Native Android CI still pending. VersionName 0.9.4 / versionCode 13, 1604 files, tree SHA256 `7013ff11455875479a0280aa886c29a61a7077b04e305bb961c639b4432aa6a1`; exact public pin `8dbbd5b4916824e71030ebb62cffd0b8433d824e`; restricted CI commit `1089b43d190b1fef6f80a0651dec5d3990113f5d`. No public release promotion and do not monitor Actions unless asked.

- Candidate Drive source archive: https://drive.google.com/file/d/1OxT-9yUPI-A1acVkxOqlx7Hfdq2_BZM3/view?usp=drivesdk; docs: https://drive.google.com/file/d/1tjMBA9smxrj_-SUGCqiYZ4WpcR98fk1m/view?usp=drivesdk. SHA256 source `b80b733eea407c0b47d9c6523d27ec1a8595fc72e851a77a5906109487e44788`, docs `6977acafe3d5f66eb0e91e1f9b674f025c92aa0e8625f6110d17014eed0e6cad`; integrity checked. These are pre-CI candidate backups.

## Actor Workshop — approved next direction (2026-12-20)

Recipe-first deterministic local reconstruction approved by maintainer: author once, save local model and replayable recipe, share recipe only, generate asynchronously at first encounter from user-owned inputs and cache locally. See DEVELOPMENT.md and ROADMAP.md. Next implement actor catalog/pose extraction and operation recorder/replay after 0.9.4 device validation. Documentation only; no implementation, version bump, build or CI monitoring.

## 0.9.6 staged candidate — 2026-12-21

Maintainer reports 0.9.5 LOAD visually confirmed. 0.9.6 source cda7119f75ede640259eb8d5e97cb0c7038df9f2; CI stage 4453f67bc1e1331775030358191cc3aca092936e; versionCode 15, 1605 files prepared digest 70064f71c7c89738c18304400325eeb38b26ef7bcdb417c309bbcaa54cdb6ccd. Five changed files: workshop header, renderer, portable world probe test, Android activity and Gradle version. GENERATE uses eight static calibrated masks for one original/authorized object; CATALOG PREV/NEXT, IMPORT/REFRESH, NEW, SAVE RECIPE. AW2 per-input canonical SHA256 and AW1 legacy compatibility. Recipe and derived OBJ stored privately. No live actor binding, batch or animation generation, adaptive runtime quality or recipe export picker. Three portable C++ test executables passed warnings-as-errors; notice verifier and Java export identity passed. Native Android compilation/sign/relink and handset test pending. Source backup verified private Drive ID 1pX0uiSVglR6h___3C46aT-Wa33Ky3Drn, sha256 54705f9cd9166cc772d7090f14d06823d9d12efc103405742596508edf4b7e61. Next: trigger pinned CI release ref, stop monitoring; after maintainer requests check, verify and deliver standalone signed APK. Test catalog generation, save, switch, regenerate, compare and import authorized input. Preserve previous release and permanent signing key. 0.9.5 relink not rechecked.

Maintainer clarification: Canvas/Actor Lab preview cache is temporary and isolated; future gameplay cache is independent. Preview reset on next entry. Native spawned actor bench remains a later integration gate.
