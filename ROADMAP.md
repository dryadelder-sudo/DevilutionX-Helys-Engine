# Roadmap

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

### 0.9.2 directional correspondence

- [x] Both 3D relief witnesses visually confirmed by maintainer.
- [x] FPS3D generic adjacent-direction resolver and geometry-only silhouette correspondence prototype, fallback, diagnostics and portable tests.
- [ ] Physical acceptance; general directional asset packs, full 3D volume, animated GLB and texture blend remain separate.

### 0.9.1 diagnostic follow-up

- [x] Add mode cycle, exaggerated depth, indexed UV grid witness and successful direct submission counts by view/mode; host tests pass.
- [ ] Native Android build and handset GRID/depth comparison acceptance; then directional warp and model packs.

### First source checkpoint

- [x] A/B/C prototype and portable tests: generic bounded relief, selector, direction wrap helper, shared GPU and software FPS rendering, development toggle. See [ACTOR_PRESENTATION.md](ACTOR_PRESENTATION.md).
- [ ] A/B/C complete: actual directional correspondence warp/blending, Android compilation and physical visual QA.
- [ ] D/E: replacement pack implementation, full validation and release gates.

### Resumable implementation plan (0.9 A–E)

- A: portable presentation contract: actor identity/state stays native, renderer selects validated custom animated mesh > generated volumetric sprite > legacy billboard. Use generic test fixtures; no game-specific asset creation or distribution.
- B: generic indexed-image relief mesh helper with bounded grid, alpha-aware silhouette, stable foot anchor and finite UV/position; wrap-safe eight-direction neighbor selection. Cache only bounded geometry by silhouette/frame identity; preserve native animation timing. Test absent/invalid/empty assets, wrap, alpha, grid budget and stable anchors.
- C: integrate in shared SceneFrame for NPC/enemy presentation only, with depth and transparent texels correctly handled in Vulkan and CPU fallback. Start with a conservative relief approximation; correspondence warp and smooth two-frame blend are a later gated refinement, not assumed complete. Fixed-point legacy ISO 2D and native actor collision untouched. An explicit development toggle must permit direct billboard comparison. No duplicated scene construction.
- D: define optional user-owned actor pack mapping (stable actor type, animation state, direction, frame or validated animated GLB, scale/ground anchor, provenance); actual skeletal GLB decoder, animation and replacement import are separate work after the sprite path and no unimplemented custom mesh is advertised as usable. Missing/invalid replacements fall back safely. Never distribute extracted game content.
- E: portable tests, source notice, Java contract, visual/depth/occlusion/animation and performance QA, Android version bump and signature/relink gates. 0.8 remains the published release until verified; no polling CI. Record each checkpoint and a specific continuation in PROJECT_STATE.md; keep recoverable exact source and documentation backups.

- [ ] Build a shared 3D actor presentation for NPCs and enemies first: world-space sprite rendering, depth/occlusion, ground height, facing and existing animation states in both FPS and ISO 3D. Preserve native gameplay, actor occupancy and legacy ISO 2D.
- [ ] Support original game sprite textures at runtime only from the user's own lawfully obtained local game data; do not generate or distribute copies of proprietary textures or characters. Provide original or appropriately licensed replacement meshes, materials and test fixtures through a generic actor asset interface. Keep game archives and extracted textures out of public releases.
- [ ] Validate idle, walk, attack, hit and death states, scale, directional changes, depth against walls and terrain, missing-asset fallback and performance on Android. Extend to player/equipment presentation after NPC/enemy baseline is stable.
- [ ] Keep NPC/enemy collision consistent in FPS and tile-based ISO 3D; finish 0.8 threshold/routing acceptance and distinguish presentation from collision.
- [ ] Host regression tests, updated asset documentation, signed Android ARM64 test build and independent LGPL relink before public promotion.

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

## 0.9.3 QA acceptance gate

- Manual isolated QA in FPS and ISO 3D; keep session and freeze state across camera switches.
- Freeze actors independently of player movement, one actor tick per STEP, separate full-world pause. Test enemies and NPCs, relief/warp, save isolation, movement and FPS on target device before further features.
- Do not promote the internal candidate before acceptance and licensing checks.

## Actor Workshop path: 0.9.4–0.10

- 0.9.4: detached FPS blank canvas and eight-mask visual-hull calibration mesh; GRID and FOCUS, verify 360-degree free roam. No game asset conversion.
- 0.9.5: generic user-owned/licensed mask import with explicit calibration, mesh refinement, original/licensed texture projection and seams, GLB export.
- 0.9.6: animation/pose mapping and cache; test fixed object-space geometry with movement, no camera-facing vertices.
- 0.10: operational independent actor catalog, Android/Windows import/export, animation binding, fallback, budgets, documentation and physical QA. Remain non-promoted until acceptance.
