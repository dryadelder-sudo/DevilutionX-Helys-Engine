# Actor presentation — 0.9 development checkpoint

Status: prototype, not a released build. 0.8 remains the latest signed APK.

## 0.9.2 directional geometry prototype

The DEV WARP button defaults OFF. Enable RELIEF ON/DEEP/GRID and WARP ON in FPS3D near a multi-direction enemy. For compatible adjacent same-action/phase source frames, nearest image stays unchanged while bounded row center/span correspondence adjusts the existing relief geometry. It does not blend textures, generate character assets or add real backs. Missing, single-direction, different-size/count or incompatible/sparse frames fall back. Fixed ISO3D and native 2D unchanged. Report warp_eligible/accepted/rejected/submitted for physical testing; sums over frames, not distinct actors or visible fragments. See PROJECT_STATE.md for code/CI pins and QA.

## 0.9.1 QA follow-up

Initial 0.9 handset report: no discernible visual difference. The relief DEV button now cycles OFF / ON / DEEP / GRID. DEEP triples the shallow displacement but leaves feet/UVs/native gameplay unchanged; GRID uses the same depth and a palette-indexed cyan/blue UV triangle witness after native alpha masking in direct Vulkan. CPU/probe/bridge retain native colors. The GRID witness is not true wireframe outside the sprite silhouette. Export REPORT and compare ACTOR_RELIEF per view/mode counters; only successful direct presented frames count, vertices submitted do not prove visible fragments. See PROJECT_STATE.md for exact candidate and tests.

## Implemented

- A presentation-only selector: validated replacement mesh > optional relief > ordinary billboard. No actor simulation, occupancy, collision, inventory, animation timing or identity change.
- Optional generic camera-facing indexed-sprite relief for town actors and monsters. An 8×8 subdivided mesh uses the transparent mask and row silhouette width to estimate shallow depth, fades to a flat boundary, anchors the feet and reuses the current frame at runtime. It is not a reconstructed anatomical model or direction warp. No new game artwork is generated, bundled or stored.
- Shared scene data feeds Vulkan FPS/ISO and software FPS; native ISO 2D remains unchanged. Ordinary billboards retain their resident texture slots. Invalid/oversized frames or exceeded budgets fall back to billboards.
- Dev menu RELIEF ON/OFF (off by default). Check both 3D views at unchanged simulation position. Test alpha edges, feet, animation frames, NPC/enemy groups, performance and palette translations; compare with RELIEF OFF. No Android compile or physical acceptance yet.

## Next checkpoints (resume in this order)

1. Android compile and real-device visual/performance validation of the prototype. Fix any render/depth/alpha issues before enabling by default.
2. Generic directional frame resolver: detect actually available directions, choose adjacent directions continuously with wrap-around, keep current animation phase and root/feet consistent. Prototype correspondence-based warping for compatible user-owned frames; avoid ghosting, and use nearest valid frame on incompatibility. The neighbor math is present; warping and blending are not implemented. Do not assume every actor has eight directions.
3. Custom actor model packs, using a distinct actor catalog from the static world editor. Define stable actor/action IDs, pack manifests, validated asset references, dimensions, facing and ground anchor, material rules and animation clip mapping (idle/walk/attack/hit/death as applicable). Use user-owned or properly licensed assets; no original game art or converted assets in release.
4. GLB runtime binding/animation and renderer support: validate supported skinning, joint weights, clips and textures, deterministic action-phase synchronization, reject unsupported models cleanly; keep existing collision and gameplay authoritative. A selection contract exists but no custom actor importer/render binding or animation support yet.
5. Import/refresh through Android document picker (suggest Downloads/Models/Actors) and Windows Documents/DevX-Helys-Engine/Models/Actors. These paths are proposed, not implemented. Document export conventions, model budgets, manifest, fallbacks and example original test assets. Do not alter the existing static GLB import.
6. Regression tests, device QA on Xiaomi 15T and Windows when available; version 0.9/code 9, exact prepared manifest, signing identity, CI and independent LGPL relink before public release.

## Validation

Portable C++17 world core, scene and probe tests passed with warnings as errors, including abstract alpha mask, presentation selector, directional wrapping, anchored relief and coexistence with ordinary GPU sprite slots. Java export identity and Helys source notice verifier passed. These tests are not a full native Android compile.

Code checkpoint: `f818f1f4f5d939d225a8db5cc84b119e33a20b11`. Resume on `helys-0.9-actor-relief`. Internal 0.9 candidate uses code pin `162570b93fcee282fa017cee76aab6aabdc77e14`, CI staged commit `f1be629bf326679c80edbffebe17fff45a07002c`. Candidate Android compile/relink and device acceptance are pending; see PROJECT_STATE.md for current run status.
