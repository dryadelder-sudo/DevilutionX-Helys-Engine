# Actor Workshop — 0.9.5 internal candidate

## Current status — disabled (0.9.9 candidate)

Actor Maker / Actor Lab, Relief and Warp are hidden and blocked by
`ActorMakerEnabled=false` in `overlay/Source/engine/render/first_person.cpp`
and the worker tick is disabled. Code and formats remain in source; existing
local files are not deleted. Native Live Bench remains independent and uses
sprites. The instructions below document historical experiments, not active
features. Future use is limited to generic non-visible shadow proxies once a
live-shadow pass exists; no visual actor replacement or animation generation.


## Android test

In single-player town, switch to FPS, open MENU > DEV > ACTOR LAB. The detached calibration object is an original abstract shape; no actual actor assets are selected in this milestone. You can move/look freely as in 0.9.4. Aim the center crosshair at its surface and tap APPLY for one stroke. Cycle CARVE / ADD / SMOOTH, FINE / MEDIUM / LARGE, and 25% / 50% / 100%. The fixed editor resolution is 64³; radii correspond to 1, 3 or 6 cells at that reference profile. Low intensity accumulates density edits and may require multiple strokes before the isosurface visibly changes. Smooth averages nearby density; this is not continuous free-form surface subdivision. GRID toggles a face-grid material (not a voxel wireframe). FOCUS recenters the camera. UNDO and REDO restore the active stroke prefix. SAVE persists the recipe and a derived OBJ. Reset, load and exit require a second tap when unsaved edits exist. A failed parse or over-budget mesh must leave the previous working object intact.

To validate persistence: make visible edits, undo/redo, SAVE (expect SAVED RECIPE + OBJ), EXIT ACTOR, re-enter ACTOR LAB, LOAD (expect REPLAY OK), compare geometry, and exit to normal gameplay. Export REPORT for ACTOR WORKSHOP events. The files are in the engine's private config directory as `actor-workshop-calibration-v1.recipe` and `actor-workshop-calibration-v1.obj`. A public Downloads/SAF share/import picker and multiple actor slots are not implemented. The OBJ is local and untextured, uses normalized preview coordinates (Z up), and is not required for replay. Do not copy model payloads into distributable recipes.

## Recipe contract

AW1 abstract-calibration-v1, active stroke count, and ordered integer operation, center XYZ, radius and strength per stroke. Coordinate domain 0..65536, operations 0 carve / 1 add / 2 smooth, preset normalized radii 1024/3072/6144, strengths 25/50/100. Strict bounded parser with no execution. 512 active strokes, 64 KiB text, 65536 greedy merged quads; invalid or oversized recipes rejected. Same input and profile reproduce the quantized field and deterministic mesh order; different grid sizes approximate the same normalized authoring edits, not vertex-identical output. 32³/64³/128³ are portable core test profiles; 256³, device benchmark/automatic quality, asynchronous runtime generation/cache, external user-authored input selection, Windows UI, GLB and texture/animation pipelines are future work.

Use original or appropriately authorized input only. Do not distribute proprietary assets or game-specific reconstruction recipes. See DEVELOPMENT.md and PROJECT_STATE.md for the staged resume point. Native Android compilation and handset tests pending at staging.

## 0.9.6 — Actor Catalog

In ACTOR LAB select CATALOG, PREV/NEXT, then GENERATE. Calibration and Original Capsule are built-in original test inputs. IMPORT opens Android's document picker for a user-authored or appropriately authorized .awactor file; REFRESH indexes the private inbox. GENERATE uses the full set of eight masks, replays a matching saved recipe if present, or constructs a fresh base. NEW explicitly starts fresh; unsaved edits require confirmation. SAVE RECIPE saves the active recipe and a local derived OBJ; select GENERATE first if the catalog selection is not the active object. Recipes are isolated by canonical SHA-256 input identity; the calibration AW1 filename and compatibility are preserved.

AWINPUT1 format: first line exactly AWINPUT1, then eight 32 by 32 binary masks (0 background, 1 occupied; whitespace between bits allowed). Rows are top to bottom and columns left to right, fixed orthographic directions in order 0,45,90,135,180,225,270,315 degrees; consistent center, height and scale required. The exact integer projection convention is defined in WorkshopMaskColumn. Maximum 16 KiB, every view nonempty. Use only original or appropriately authorized sources. This is a static object preview, not an animation sequence or an existing game actor reconstruction. AW2 stores input fingerprint and stroke operations, not masks or geometry. Private local .recipe and .obj outputs are not yet exposed through an export picker. Automatic generation on encounter, adaptive quality, batching, animation and Windows interaction remain future work.

## 0.9.7 — local conversion, background generation and diagnostics

Android single-player town > FPS > MENU > DEV > ACTOR LAB > CATALOG.
Use original or appropriately authorized input; no bundled game-specific
reconstruction assets/recipes and no automatic extraction of game archives.
Choose IMPORT and either individual AWINPUT1 files or exactly eight PNG files
named view0.png through view7.png. All PNGs must be aligned transparent square
views (32..2048 pixels, same sizes, up to 4 MiB each). The sampler uses alpha
>=128 at the center of each 32x32 cell. PNG rows are flipped into the canonical
bottom-up AWINPUT1 convention (the 0.9.6 guide's top-to-bottom claim was incorrect;
the actual integer volume code has always used bottom-up rows). Column axes
are the eight vectors in WorkshopMaskColumn; the camera is on (dy,-dx) side.
No independent image crop/rescale/recenter. REFRESH loads the bounded catalog.
An optional local AWCOLOR1 sidecar contains RGBA samples matching the masks.
It is never included in an AW1/AW2 recipe. Four cardinal side projections are
palette-quantized, nearest texel extended into empty regions, then mapped using
local object-space UV. Top/bottom and missing color inputs retain colored
geometry fallback. This is a conservative static projection, not full
occlusion-aware blended texture baking or a GLB export.

QUALITY cycles AUTO/32/64/128 (AUTO default). AUTO benchmarks the original
abstract 32/64 cube on the worker, chooses a conservative profile from time
and Android thermal/memory pressure; 256 is disabled. GENERATE (saved recipe
if present) or NEW (fresh) runs on a single background job. GEN ALL queues the
current generic catalog, never scans native game actors, and leaves the active
editor unchanged. CANCEL clears queued jobs and suppresses a pending result;
bounded in-flight work may finish and cache. Queue pauses at thermal/memory
pressure >=4; >=3 forces 32. Editor catalog operations are locked while busy
except REPORT and CANCEL. The original model remains until selected generation
succeeds; failed/cancelled candidates do not replace it. Cache under private
config actor-workshop-preview-cache contains bounded AWCACHE1 geometry files, keyed by
seed, canonical recipe, profile and generator version. Cache validates header,
key, payload SHA-256, cell count, coordinate bounds, rectangle/winding; corrupt
entry regenerates. Max 64 files; oldest write evicted. Editor still replays
the volume for editing, but does not remesh on cache hit. Geometry cache is
independent from local color sidecar. Recipe persists only on SAVE RECIPE.
RECIPE IN stages one local recipe; APPLY IMPORT validates against the selected
seed and replays without implicitly overwriting saved work. RECIPE OUT exports
canonical numerical operations through Android SAF, not input pixels or mesh.
Report includes schema 10 ACTOR_WORKSHOP_OP aggregates and worker events (cache,
elapsed time, profile, cells, faces, strokes, queue result, benchmark and reason),
ACTOR_WORKSHOP_ANDROID transport counters and last sanitized reason.
No paths, user filenames, masks, colors or recipe contents in these diagnostics.

Handset gate: original capsule, import eight original/authorized PNGs and
confirm orientation and texture, select AUTO and manual 32/64/128, generate
twice and verify miss_saved then hit, corrupt/invalid/mismatched input, edit,
undo/redo, save, exit, reenter, replay, recipe export/import including wrong seed,
GEN ALL/cancel, pressure/fallback, report, and verify native gameplay restoration.
Capture report after each problem. Actual animation sequence import, shared
temporal geometry, native actor/action binding, texture blends/occlusion,
background first-encounter generation and native 3D runtime playback remain
open; existing native actor paths are unchanged. No completed Actor milestone
or Two Fronts activation is claimed by this candidate.

Canvas/Actor Lab preview cache is isolated and reset at the next Actor Lab entry after the worker drains; reports persist. Never use preview cache as production game cache. The future in-game on-demand actor pipeline must independently validate and persist production models.


## 0.9.8 candidate: Live Actor Bench (native QA)

The maintainer clarified that Actor Lab / Blank Canvas is a **live runtime
test**, not merely a static preview. The previous generic input catalog is
not the native monster catalog. Keep it for original/authorized user inputs,
and expose a distinct live bench in its catalog and in MENU > DEV.

- In FPS single-player town, choose ACTOR LAB > CATALOG > LIVE BENCH (or
  MENU > DEV > LIVE BENCH). If a sculpt has unsaved edits, confirm by pressing
  LIVE BENCH again. The existing QA Sandbox creates a separate save directory;
  it then requests native dungeon level 1. The ordinary save path remains
  untouched, and restart the app to return to the ordinary save.
- PREV / NEXT cycles real, currently loaded native monster types (excluding
  the reserved golem). L-/L+/GO L changes the native level and catalog. SPAWN
  calls the original native spawn function on a validated free tile, focuses
  the detached camera and hides controls. FOCUS recenters on the latest
  still-active explicitly spawned actor. Up to 16 spawns per bench visit.
- The grid is presentation-only: native dungeon AI, pathing, collision,
  animation and player target remain active underneath. Other scenery,
  monsters, players, items and unrelated effects are not drawn in this view.
  Native dungeon population and collisions can still affect simulation
  performance. The loaded type catalog is **level scoped**, not the complete
  cross-level monster database. This is not a custom flat gameplay map.
- FREEZE / RUN and STEP reuse native actor-only QA tick control; inspect
  the current mode/frame and completed CPU/GPU frame gap on the live overlay.
  REPORT exports existing automatic diagnostics, including schema 11
  `actor_live_bench` frame aggregate, `native_*` attempted/action outcome
  totals, timed samples of native mode/frame, and slow-frame evidence.
  SHOT captures the existing renderer. EXIT BENCH returns to the real
  isolated dungeon; restart to return to normal save.
- Native rendering uses assets already loaded by the user's own installation;
  the lab neither generates nor exports native monster models, animation
  assets, textures or reconstruction recipes. Static authoring/import and
  native runtime tests remain distinct. Generic custom animation playback,
  universal catalog, fully flat collision arena and production actor cache
  are still open tasks. Host contracts do not prove on-device behavior.

Acceptance: enter from town, confirm isolation and a nonempty L1 loaded
catalog, spawn, watch idle/movement/attacks live, orbit, freeze/step/resume,
switch native levels, export report, leave and restart to normal save.
Test CPU/Vulkan paths; compare frame gap and `UI actor_live_bench` separately
from ordinary gameplay. Report any empty catalog with level and reason.
