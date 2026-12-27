# Current project state — DevX – Helys Engine

## 0.9.23 — original Horizon guard / perspective camera / live generator toggle (2026-12-28)

Exact immutable public source `f4cacb5d1d7bf1ff0d6190d4d664f7b09b3e5e6c` (tree `9185a3a0418c61b0882dbddfe80eeb48562fb28e`),
versionCode 32, 1882 prepared files, manifest SHA-256 `fe803141c4d13d311b0b5edd04950c3235929080b94d8df69dacacd72fe71ab4`.
Previous #20 confirmed **cancelled**. Owner authorized original Helys arm
animation and one test build after implementation. Shared guard uses original
articulated alloy geometry (96 triangles, nine phases), stand body without
baked buckler during block, native combat clock unchanged, all classes and
directions. 2D projects the rig, FPS/ISO3D remote actors use the shared world
mesh. Self FPS retains previous overlay with matching nine-phase size.
Gold Event energy; ordinary/enchantable T1–T3 share identical sprite.
Only Event and Guardian T3 uniques remain. Indexed world energy uses coverage
dithering; FPS RGBA has true alpha. No new external assets.

FPS perspective camera rotates world geometry ±85 degrees; CPU pitched
fallback shares the scene. Compact DEV > WORLD MAIN / WORLD RECIPE switches
live town generative geometry (footprint shell and eligible prop recipes),
while GEN RECIPE remains separate preview. Existing main world renderer
retained, not a full external renderer import. Native gameplay, collisions,
equipment effects, signing identity unchanged by this candidate.

Host passed 20 strict C++ contracts incl. native missile parser, 11 catalog
Python checks, 10 CI Python checks, both Java checks, 201-asset inventory,
attribution and canonical prepared tree. Android compile/sign/relink,
actual hand-to-shield alignment, performance and camera/generator runtime
still require CI and handset verification. Do not call device acceptance
complete. Prepare owner-only verified backup, then dispatch exactly one
main workflow, sign_apk=true. No CI polling.


## 0.9.22 — Horizon block poses and generic FPL import (2026-12-28; partial integration)

Exact source `dc53b9ef94e0db83b9fb297b87a4ed92ac8c25b4`, tree `1ea362322aade08ed0f5c92572687047e7b5c8d5`, versionCode 31; manifest 1882 files, digest `9816a39bb33fa1c01b869a85384fae118bd0c9b1b05f29405e5054f739121535`. Maintainer requested one signed Android build with Horizon correction and Kayo-style MAIN FPS/ISO3D. Current candidate is **partial**: existing Helys world stays the primary generator, neither Kayo's world/level placement nor his renderer is imported. No outside mesh or texture packs bundled. The generic local FPL1/FPL2 importer splits multi-mesh input, bounds geometry, retains UV, ignores embedded textures, uses original procedural surfaces and registers stable shared-world custom catalog slots. Existing Vulkan and FPS firearm/shield effects remain in place. Android SAF accepts .fpl/.bin via model staging alongside .glb. Increased vertical-look slope and enabled mouse vertical input; not full perspective camera rotation.

Horizon uses original Helys sprites projected to eight directions and nine energy sizes, driven by native block progress (raise, hold, retract), independent of armor tier. Stand/walk native shield graphic suppressed for Horizon; native block wrist movement retained, but its baked buckler may still be visible during block. Existing normal shields unchanged. FPS Horizon size reduced; gold Event variant retained. No loot catalogue change. All classes and hand attachment accuracy require handset validation. No protected game assets added.

Host checks: 20 C++ contracts (19 portable tests + native missile tokenizer), 10 CI and 9 catalog Python tests, two Java contracts via local compiler module, 201 CMake asset inventory and attribution passed. Native Android compilation/signing and real-device validation pending. Next: verify restricted pre-CI checkpoint, owner-dispatch one authorized signed build, report link without polling. Remaining work: generalized automatic scene placement and genuine fully rotated perspective camera; no exact existing level/asset reconstruction, no BTSX/Daggerfall. Test Horizon across tiers/directions/classes, especially native block art and FPS/ISO alignment.

## 0.9.21 — Geometry Recipe Android candidate (2026-12-27)

Maintainer explicitly authorized one new signed Android ARM64 build. Prior 0.9.20 [run #18](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52156022960), job 161277792994, completed SUCCESS including native compile, independent LGPL relink, package checks and signing; handset verification and standalone artifact retrieval were not requested. Retain all prior checkpoints.

Exact source `0fd8857c59d6ec8a59f560648abba22f85e1ac24` (tree `02405df351415df9a022a7a0496122af81374274`), version 0.9.21/versionCode 30, immutable manifest 1878 prepared files, SHA-256 `70c840aa395f988cc1162b8bc622e05de14fbfec89295a00fbd89b74efc483f3`. Source contains reviewed Geometry Recipe staging `dc7abe0dc4e7df5877aaf9f659fbb903f2ca7e42` plus version metadata only. The original source pin and build of 0.9.20 are historical. The only CI workflow is owner-dispatched with unchanged permanent signing certificate and independent LGPL relink; added the new portable geometry test to its gates.

Host evidence: 19 portable C++ contracts (including native missile table parser), 10 CI Python and 9 catalog Python tests, two Java contracts via JDK compiler module, 201 CMake asset entries, attribution and independently materialized manifest all PASS. The local executable javac is absent; the equivalent JDK compiler module compiled and both Java tests ran successfully. No local Android compile or device testing. No new external art, protected game data or external model imports. Prior WIP backup remains intact.

Device test: in single-player town switch to FPS, DEV > GEN RECIPE; default Ring, NEXT/PREV through all seven original fixtures, FOCUS, BACK to walk, REPORT/SHOT, GEN PRIMARY to exit; switch away from FPS to auto-exit. Compare CPU/Vulkan rendering, collision through ring, billboard facing, restored native scene and player state. Synthetic calibrated texture only; no real-image import, editable recipe UI or ISO preview in this candidate. After verifying restricted pre-CI backup, dispatch exactly one run; send its link and stop without polling.

## Geometry Recipe Engine — secondary DEV generator (2026-12-27; staged, not built)

Source branch `helys-0.9-actor-relief` at `dc7abe0dc4e7df5877aaf9f659fbb903f2ca7e42` (tree `d60c955e637cddac3479b46208470851f61b7942`); prepared WIP 1878 files, SHA-256 `892f79639f314e06c3f07524877c9e39867dcc51d6b78c7df4c3f6835ed44a4d`. Existing 0.9.20 manifest/source pin `4ba8a81d52df9dc96640c352087b10c37b67ef72` and versionCode 29 remain unchanged; corrected run #18 (52156022960) was not polled. **No new build dispatched.**

- Android DEV in single-player town, FPS: **GEN RECIPE** enters a neutral isolated canvas with Ring by default; NEXT/PREV select Box, Wedge, Ring, Cylinder, convex Extrusion, Heightfield or camera-facing Billboard. FOCUS recenters; REPORT and SHOT use existing tools; BACK closes panel for walking; GEN PRIMARY exits; leaving FPS exits automatically. Actor Maker/relief/warp remain dormant. Native terrain, collision, saves and existing primary generation are not replaced.
- `overlay/Source/engine/render/first_person_geometry_recipe.hpp` implements bounded numeric recipes, shared PropVolume/PropSharedMaterials, per-face UV, analytic 3-anchor inverse affine plane mapping and masked nearest-index rectification. Synthetic calibration atlas demonstrates reprojection without reading game art. Runtime uses the same scene triangle submission and Vulkan/CPU paths with neutral illumination, separate ArchitectureCollisionGrid for FPS preview movement. The ring hole is geometrically open; billboard is non-solid. No OBJ/GLB, game-level reconstruction, automatic source segmentation, real-image import UI, recipe authoring/export, dynamic relighting, full heightfield-following, or ISO/2D interactive preview yet.
- Host checks PASS: new `first_person_geometry_recipe_test.cpp` (all seven primitive counts, deterministic vertices/UV, projection roundtrip and coverage, invalid inputs, ring hole and blocking, non-solid billboard); existing scene, world-core and world-probe tests. World-probe requires prepared baseline PicoSHA2, then passed. Native Android compile, device visuals/input and Vulkan/CPU parity are not verified.
- Next: verify on-device FPS candidate only after maintainer authorizes a build; update new-version manifest and CI portable test list at that point. Then expose generic numeric authoring, calibrated visible-plane input with authorized images, explicit unknown-face fallback, reusable per-material UV/lighting, shared scene/ISO preview, and compare geometry/texture/coverage to primary generation. Inverse projection does not infer hidden surfaces or height/depth without calibration; no claim about another developer's method.

## 0.9.20 — authorized Android candidate (2026-12-27)

### 0.9.20 corrective CI-only candidate — run #17 failed before compilation (2026-12-27)

**Verified corrective pre-CI checkpoint:** [owner-only Drive backup](https://drive.google.com/file/d/1SH_ab8f5aViH7sHogtyUSH_aTKOzBj3Q/view), archived main 187b92671cbaad155ed242fd3ffc42a94b5325bc, source unchanged, SHA-256 6c3aa030553073055f430a9c85a16d33b0e612317b027fbabf433c2e82c5c5fd, 20,563,683 bytes. Complete Git history, exact source archive, SHA and MD5, permissions and parent verified. Re-run of all 18 portable C++, 9 catalog Python, 10 CI Python and 2 Java host contracts plus 201 asset entries and notices PASSED. No need for source/version bump. Corrected dispatch only, then stop polling.

[Run #17](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52152820874), job 161267483318: the materialization step failed with `ValueError: Prepared tree mismatch`. The workflow still checked out 0.9.19 source `31134673ca95b6ceacbc966645b8b6de31e1faa3`, while the manifest correctly pinned `4ba8a81d52df9dc96640c352087b10c37b67ef72` (1876 files, unchanged digest). No C++/Android compile, relink, sign, or APK occurred. Corrected workflow reads the single full SHA from `ci/android/manifest.json` using `ci/android/source_pin.py`; passes that exact SHA to checkout, verifies checked-out HEAD, and supplies it to the recipient-kit generator. Three regression tests reject invalid pins and check workflow consistency. Added existing Resonance host tests and all four new item tables to CI package verification. No gameplay or source-overlay changes; retain version 0.9.20/versionCode 29 because no installable artifact was produced. Permanent signing certificate and guarded owner workflow unchanged. Maintainer confirmed every authorized signed build should publish the regular GitHub Actions public install artifact after relink, not a separate release promotion. Corrected candidate still needs native compile/sign and real device verification. Prior checkpoint remains preserved.

**Verified pre-CI backup:** [owner-only Drive checkpoint](https://drive.google.com/file/d/1IiGfkph0MCTRNbirYVLRsaIuXqx89EGd/view), exact archived main 716b3396ca15c0e53d441d79b64aeccbb98fc27d, source 4ba8a81d52df9dc96640c352087b10c37b67ef72, SHA-256 0b5ddf5a8ca8f1de16d7e503c9cd082704f1878ea438b8ad6b566befb123779b, 20,547,678 bytes. Complete Git history, exact prepared source, approved original PNG and documentation retained; Drive size, checksums, parent and owner-only permissions verified. Routine receipt only; no source or CI pin change. Dispatch once, then do not poll.

Source `4ba8a81d52df9dc96640c352087b10c37b67ef72`, tree `868131edccc15a28694ca0e02fb37eecec98b220`, versionCode 29, manifest `32810962faf2bc13004d4d3b46752c8bdc44d4421ba5e12b5278210927099353` (1876 files). Maintainer authorized exactly one build. This supersedes historical design-only/no-dispatch statements about 0.9.20 below. Previous 0.9.19 (#16) handset verified; no polling or extra builds.

- Firearm steal from final eligible direct physical damage including overkill and enchant multipliers, cost/Peril before credit, actual per-hand pool caps; diagnostic schema 23 records resolved/target loss, nominal Peril, actual net self HP/MP cost, and requested/awarded HP/MP. Native melee 3%/5% is also amplified when wearing Resonance.
- New Marine starts with normal pistol and Buckler (normal non-equipment start state retained); existing inventories unchanged. DEV > Itemy in single-player town grants selected real, identified Helys unique to available inventory space, without equipping or deleting anything. 42 registered entries (30 guns, six Horizon variants, five defense, one ring). Menu labels rarity, horizon tier; firearm names distinguish them. Detailed class restriction labels and inventory-clear button are not implemented.
- Resonance Rare base mapping 20018, unique 21036, cursor 245, original approved PNG imported into CLX. One usable equipped ring gives +50% numeric equipment affix magnitude, two +100% additive from original item fields; not raw base damage/armor or recursive amplification. Protect equipped durability against normal wear/weapon decay without changing current/base durability; binary flags remain binary. Existing 5% pooled rare roll includes Resonance, equal share among eligible entries (not 5% per item); existing 0.01% Godlike pool. Native caps, spell/status behavior and some hard-coded native effects remain; full every-effect audit, effective tooltip values and device equip/save verification still pending. No new multiplayer behavior.
- Registered Ion Bastion, Gravity Bastion, Eternal Bastion and Guardian/Absolute Aegis using established original packaged inventory sprites, base mappings 20019–20023, unique 21037–21041. Initial medium armor AC 30–40 and heavy AC 50–70, zero requirements (implementation choices); equipment bonuses/defensive profiles, absorption, reduction, ignore, reflection, regen, adaptive defense, emergency restoration/death denial, knockback/attribute-loss protection wired. Emergency timer/adaptive state session-local; no flight; native stat caps remain. Individual loot odds depend on pool size. Eight independent procedural back-thruster views and conservative cyan neutral-metal palette mapping on worn Eternal Bastion for native non-Marine classes, preserving existing actor sprites and Marine art. These are approximate attachments, not new full character sheets or a per-frame metal mask; device visibility/order and palette fidelity pending. True world RGBA transparency remains deferred.
- Host checks: 18 portable C++ contracts (incl. missile tokenizer with Source/data/parser.cpp), nine Python catalog, seven CI Python, two Java, 201 Two Fronts CMake assets, notice verification. No local full native/Android build, shader toolchain or handset verification; unrelated GoogleTest suites unavailable. Next: verify restricted checkpoint, dispatch exactly one signed ARM64 CI run, send link without polling. Device QA on all class/loadout combinations, rings, armor, equip/unequip, death denial, save/reload and damage/steal diagnostic. Native compile/relink/sign and install evidence pending.


## Helys Resonance — approved Rare unique ring (2026-12-27; design only)

- Rarity: **Rare unique**, NOT Super Rare/Godlike-only loot. Exact drop chance and item ID not yet approved; use the existing rare catalog architecture and do not silently assign a new probability. Both ring slots can hold identical Resonance rings. All classes may use the ring subject to normal ring eligibility.
- One equipped, usable Resonance = +50% magnitude of **all equipment effects**, two = +100%. Fixed additive count: multiplier = 1 + 0.5 * equipped Resonance count (0,1,2). Applies to ordinary enchanted, native Diablo/Hellfire, Tamed/Rare and Godlike items across all slots, including positive and negative modifiers, damage, stats, leech, regen, chances, cooldown/reduction and Peril/curse magnitude where numeric. Not merely Helys-specific. No amplification of Resonance itself, no recursive feedback, no unintended multiplication of unrelated base character stats, no duplicate effect application. Binary properties remain binary; enforce valid probability, cooldown, resource and native stat bounds. **Additional approved power: all currently equipped durability-bearing gear becomes indestructible while Resonance is equipped.** Proposed default: one ring is sufficient; a second does not stack the binary protection. Implement as a temporary wear-prevention effect across native and Helys equipment, not permanent modification of item durability or maximum durability. Preserve existing wear, including current durability, and resume ordinary wear when the last ring is removed. Do not repair broken items or alter items outside the equipped slots. Test native/Hellfire melee, armor, shields and Helys firearms, both rings, removal, swaps and save/load. Preserve the existing mechanics of each effect, and explicitly review each effect type for correct rounding and limits rather than scaling packed flags or IDs. Whether a fixed base item property counts as an effect requires explicit review; do not silently double raw base values.
- Example: native or Helys 50% steal becomes 75% / 100%; +500% bonus damage becomes +750% / +1000%; +100 attributes becomes +150 / +200; 5% Devastation becomes 7.5% / 10%. Scale from original unmodified item values at stat recalculation and apply once, not cumulatively across repeated equip/save/load. Removal immediately restores correct magnitude. Display effective values clearly and validate both single and dual ring configurations, native/Hellfire and Helys combinations, negative effects, probability caps, independent hand leech, item picker and save/load.
- Approved original inventory sprite: dark titanium ring, cyan/gold dual energy channels, cyan faceted core, transparent background. Original PNG SHA-256 `51906c3fe50ea2cd2b805cfe832684546dca82cf261a5ac55151872b9c40565f`, Library file `libfile_68779bd4aaec8191a1bedae54d473198` (Prsten Helysovy rezonance.png); retain original in restricted checkpoint and import/resample through normal sprite pipeline only during authorized implementation. Add to DEV > Itemy with all other Helys uniques. No source changes, asset import, APK build or CI polling authorized now.

## Next candidate (proposed 0.9.20) — approved leech correction and DEV item picker (2026-12-27; design only)

0.9.19 Android ARM64, versionCode 28, [Actions #16](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52143650735), handset report schema 22 confirms actual gameplay. Source and CI manifest stay pinned to 0.9.19; no new build, source change or polling authorized by this entry.

- **Leech regression confirmed:** handset cumulative hand 0: resolved physical damage 488448/64 = 7632 HP; actual target HP loss 2720/64 = 42.5 HP; nominal Peril cost 241024/64 = 3766 HP; life requested/awarded 1280/64 = 20 HP; mana requested 20 MP, awarded 1120/64 = 17.5 MP. Hand 1 had no resolved damage in the counters. The 0.9.19 overkill cap is incompatible with approved native-style leech and nearly eliminates recovery on weak targets. Use final eligible resolved physical damage, including damage enchant modifiers, Peril and Devastation, not remaining target HP, to calculate both steals independently per equipped firing hand. Resolve shot cost and Peril first, then credit each pool up to its own maximum; preserve NoMana, native Peril minimum HP/mana shield behavior, actual hand attribution, and existing direct physical-only eligibility (no additional splash/element/object/miss credit). Example: 1000 final physical damage against 20 remaining HP, 50% Godlike steal = 500 HP and 500 MP requested, capped by player pool capacity. 5% Tamed/standard unique and native affix percentages stay unchanged. Log final damage, actual target loss (diagnostic only), actual self-cost, requested and awarded separately per hand. Test overkill, nonlethal hits, Devastation+Peril, mana shield, full/missing pools, mixed/same-family dual wield, miss/immune/object, reload and device HUD. No change to native melee leech.
- **Clean controlled starter loadout:** new Helys Marine starts with ordinary pistol and ordinary Buckler only as test equipment; remove automatic wholesale Godlike/unique starting grants and automatic test armor. Preserve existing characters, normal save content, other classes' native starts, and necessary non-equipment start state. No destructive migration or global inventory wipe. Existing DEV Rare Kit bulk-upgrade behavior is superseded by the explicit manual item picker.
- **DEV > Itemy (Items):** single-player developer-only test catalog of all existing Helys uniques (Godlike and Tamed/standard), including all firearm families, Horizon variants, and Helys unique armor/accessories when registered. Each entry shows its exact item name, type, tier/rarity and relevant class restrictions; tap/select one to grant the identified real item through the normal item/inventory path, without forced equip or automatic extra items. Enable manual individual testing of loadouts rather than granting an entire kit. Preserve stable IDs, real stats, affixes, class/slot/two-hand restrictions and save/load behavior. If inventory is full report it safely; no overwriting or dropping unrelated equipment. Keep DEV-only and unavailable in multiplayer. Optional explicit confirmation before any separate test-inventory clear operation; never delete existing saves or items automatically. Verify grant of each registered unique, no hidden duplicates, equip and remove one at a time, and no effect on regular loot generation. Do not invent unregistered armor models/IDs; future unique armor appears when it is implemented.
- Keep the already-approved Godlike T3 armor/8-direction thruster work, Horizon and renderer follow-ups in the roadmap below. Prioritize leech and the manual DEV item picker to enable controlled testing. Implementation/build only after maintainer authorizes it.

## 0.9.19 — authorized corrective Android candidate (2026-12-27)

Source `31134673ca95b6ceacbc966645b8b6de31e1faa3`, tree `bf3da5c7bbe793dae7e878e15280a497bfafd340`, manifest `f2f403ad75ffa4f150fa18fb19306bf160bd7860343a3c436d7b9aadc8067fe1` (1862 files), versionCode 28. Maintainer explicitly authorized one new build; previous 0.9.18 [Actions #15](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52118143565) completed build/relink/sign successfully and handset feedback reported red equipment, unreadable shield and possible leech issue. This supersedes design-only/no-dispatch statements below. No automatic polling or subsequent dispatch authorized.

Implemented: Vulkan Direct FPS foreground was sending packed RGB to the palette-index subpass (observed shader code, red-channel interpreted as index and alpha discarded). Move foreground quads/triangles into resolved RGBA subpass, premultiplied alpha, preserve viewport clip and touch order. Original Horizon field PNG decoded directly; cyan ordinary/Guardian, gold Event through energy mask, unchanged metal, shader-independent material transform and adjusted FPS enlarge. 16 native indexed direction/state projections derived reproducibly from original CLX (not hand-drawn views; projected width/mirror and dither holes for approximate transparent coverage), shared across tiers and rarity, gold palette approximation, direction-dependent 2D and world anchor. Rear draw behind player in 2D; world facing offsets approximate, not frame-accurate attachment. Paletted world/CPU path cannot retain true RGB alpha; true per-pixel RGBA depth-aware ISO/world materials remain next milestone. Direct overlay after native UI resolve can cover within-viewport native overlays; modal/FPS viewport and touch clipping retained, device verify. Left dual weapon screen geometry mirrored with common projection, independently timed pistol recoil. No new per-hand muzzle effects or control bindings.

Firearm leech: measure actual target HP loss after eligible final physical damage (incl. Peril/Devastation modifiers), cap overkill, apply after shot mana cost and native Peril self-cost, keep eligible nonweapon affixes but exclude other firearm's leech affix, per-hand fixed-point requested/awarded, resolved/loss/peril counters in diagnostic schema 22. Original native elemental/splash exclusion and all prior Godlike/class/Barbarian restrictions preserved. This instrumentation distinguishes actual award from regeneration and mana-shield/self-cost; handset symptom root cause not fully proven. No new game data or protected art imported.

Host results: 17 portable C++ tests including material/leech arithmetic and mirror; 7 CI Python + 6 catalog checks; 2 Java tests via jdk.compiler module; 197 CMake asset entries; notices and independently re-materialized exact manifest PASS. Full native/Android shader compile, relink/sign, package and handset test pending CI. No local glslang or Android toolchain. Next: exactly one owner-dispatched build after the verified checkpoint below, share run URL without polling. Device QA: inspect both hands and shader RGB/alpha with landmark visible, compare 2D/ISO indexed approximations, audit Helys Leech totals versus HP/mana.

**Verified pre-CI checkpoint:** [owner-only Drive backup](https://drive.google.com/file/d/1rrKe2qd_qYW5XmnS47jM6TbdyLxAovnD/view), SHA-256 `f9a475433a0885144c375e51cb99b3c7af7b9e4b975164450bfa4bd5d18098b7`, 19,191,761 bytes, exact archived main `c368a65b27e52dcb611afa72f6dbb0145cf4ecc3` and source `31134673ca95b6ceacbc966645b8b6de31e1faa3`, complete Git history and independently verified prepared manifest. Drive size, SHA-256, MD5, parent and owner-only permissions match. Routine receipt only; no source or CI pin change. Dispatch exactly once, then stop polling.

Deferred (following version): full depth-aware RGBA world renderer, per-frame forearm anchors/perspective fidelity, individual muzzle FX and Godlike T3 body armor item/equip-linked cyan/blue metal transform with independent 8-direction back thrusters for Warrior, Rogue, Sorcerer, Monk, Bard, Barbarian and future classes (see existing roadmap). No original game data or recreated proprietary sprites in distributable assets; generic procedural material/attachment system for authorized supplied assets only. Preserve existing Marine MK3 design, animations, native save and class rules. No flight in cosmetic stage.

## 0.9.18 — authorized Android candidate (2026-12-27)

**Current source:** `cbd8896ce736c861939dcbd3bbdb95cfccd499b7` (tree `7f518886a3b5be59a84e33e9660a2f8e394f5d0b`), branch `helys-0.9-actor-relief`; CI `main/.github/workflows/android-public.yml`, versionCode 27, prepared manifest 8a5399e08821871ab85c39d4cd0a89c88d3bbb4068c81901f8e45ec7424629a4, 1858 files. Previous successful 0.9.17 Actions run [#14](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52086157079). This section supersedes earlier open WIP / do-not-build notes for the authorized scope below. Maintainer explicitly authorized one new signed build; no CI polling or additional automatic build is authorized.

**Implemented in source:** three standard Horizon tiers share cursor 244 and identical standby/block field assets across 2D, ISO and FPS. Standard shield enchant pool; base IDs 20015–20017, unique IDs 21030–21035; Guardian (Tamed) and Event (Godlike) profiles and packed/full-save reconstruction. Native combat integrates absorption, block mana credit, AC, attributes, and recovery; Event preserves Barbarian vitality damage bonus, not the unrelated native shield AC penalty. Warrior pistol/Horizon; Rogue sniper; Sorcerer Gatling; Barbarian pistol/Gatling; Monk Gatling/sniper; Bard pistol/sniper; Marine all, DEX/VIT 200 native heavy-shield talent retained. Godlike item bypasses its own class lock; Godlike firearm/shield pairing bypasses heavy-shield restriction; dual firearm combinations require both Godlike. Mixed sniper pairs disable zoom; two independent shot clocks, mana/damage/wear per actual hand, shared fire input. Multiplayer unchanged. Native IDs and packed layout retained. Unique roll pooled across eligible Helys types, 5% Tamed and 0.01% Godlike, not independent per unique. Ordinary firearm base drop entries and tier levels are preliminary tuning. Horizon base AC 4–8 / 12–18 / 24–32, STR 0/40/80, durability 60/80/100, min level 1/12/24; these initial balance settings are implementation choices, subject to maintainer review. Godlike requirement bypass.

**Verified host evidence:** 16 C++ portable tests, 7 CI Python tests, 4 catalog Python checks, 2 Java tests, 196 CMake assets, attribution verifier and independently materialized manifest PASS. Diagnostic schema 21 includes per-hand shots and shield block credit. Full Android compile, clean relink/sign, package verification and handset testing are not yet proven. Known limits: no separate fire inputs, a shared pistol recoil/audio channel, approximate shield pose / two frames (ISO billboard opaque), native non-Marine body weapon graphics still use native ranged art; no full directional shield animation. Native resistance cap and block probability cap unchanged. Other defensive armor/amulet unique designs are not runtime registered. Existing staged Marine MK2/MK3 art included. No claim of stable release or device acceptance.

**Verified pre-CI checkpoint:** [owner-only Drive backup](https://drive.google.com/file/d/14w0M0p-24txxomE5sMganwFIGGnxibjT/view), SHA-256 `8cff950d1c7c2023221270d24379ef23741f0c360bcb55658152b812cc64ae0d`, 19,104,660 bytes, full history, exact source and main `d770b3f8cf66411e458f0c92103929825e0479be`, independently verified prepared manifest and owner-only metadata. Routine receipt only; no source/CI pin change.

**Next action:** one owner-dispatched Actions run; record run link when available. After dispatch, end turn without polling. On maintainer request, inspect CI first failure or verify APK and device diagnostics. QA priorities: equip permutations / both hands / both same-type guns, save/load, class and Barbarian damage, independent cadence/mana, shield standby/block across views, native item paths, install/update identity.

## Approved Helys equipment allowances and Godlike exception (2026-12-27, open WIP)

Standard, enchanted and Tamed Helys gear follow the same class matrix. Warrior: pistol/Horizon; Rogue: sniper; Sorcerer: Gatling; Barbarian: pistol/Gatling; Monk: sniper/Gatling; Bard: pistol/sniper; Marine: all four, preserving existing talents (DEX 200 + VIT 200 for heavy gun + shield). This affects Helys gear only, not native gear or original classes' native equipment. Horizon explicitly has three tiers, all with identical sprite, field appearance and animation in native 2D, ISO3D and FPS. Tier base stats remain to be specified.

Godlike can bypass the class restriction for that actual item; ordinary/Tamed partner items still obey their own class eligibility. Godlike firearm or Godlike Horizon permits the firearm+shield pair without the Marine heavy-shield talent, provided both items individually qualify. Any two firearm families, same or mixed, may be dual-wielded when **both** are Godlike. A mixed pair with a sniper disables sniper zoom; single sniper and same-family sniper pair are not disabled by that rule. Dual guns must own independently advanced per-hand cadence, mana cost, damage, reload/cooldown and Gatling spin/rotor; never wait for the other hand; no fixed alternation, no shared clock, wear/damage/selection must identify the actual equipped hand even if both items have the same item type. Ordinary dual firearm talents remain separate planned Marine work; no premature native activation. The Godlike Event Horizon must preserve the Barbarian's native vitality-based damage bonus while actually equipped and usable; normal shield behavior and staff/bow exclusions remain unchanged. The separate native shield AC penalty is not changed by this approval (clarify if desired). No class-lock changes to native items, no invented native save IDs or MP enablement.

Source staging `7cf12b41dc02678dcefc24c9bf505922e7c70135` (tree `e62d080fa8c68c91a032ea2e9f5d709a7bb7ce20`): `overlay/Source/two_fronts/equip_policy.hpp` provides explicit domain class allowance, pair policy, mixed gun zoom suppression, three-tier count and Barbarian damage-bonus predicate. `overlay/test/two_fronts_equip_policy_test.cpp` built with g++ C++17 -Wall -Wextra -Werror -pedantic and PASS; enumerates all seven classes, four Helys categories, all rarities, both gun hand orders, mixed/same Godlike combos, Marine talent boundary and Barbarian exceptions. This is a staged policy, not a native equip/combat implementation: existing Player::CanUseItem still blocks firearms for non-Marine and multiplayer, native inventory/equip and save validation, per-hand clocks, input/rendering and Barbarian damage hook are not wired. Horizon item registration is also pending. For integration, map actual HeroClass and unique identity explicitly; apply a common gate to pickup/equip, swapping, auto-equip, save restoration and attack dispatch; keep rejected combos safe and avoid enabling unsupported loadouts until native dual simulation exists. No Android build, no CI pin change, no fresh verified backup for this incremental WIP yet.

## Horizon family — maintainer design update (2026-12-27, open WIP)

**Approved:** The shield base name is **Horizon**. All its tiers, ordinary enchanted variants and both unique variants share the original cyan expandable shield appearance and inventory art, as an explicit exception to tier-specific equipment art. Native 2D and ISO3D use the same art identity, silhouette, body-relative size, colors and standby/block state; retain prior FPS parity and translucent visibility. Camera projection/orientation may differ, but tier/rarity/affix does not change the visual asset. Ordinary Horizon uses the native shield category and ordinary eligible shield prefixes/suffixes, not a separate firearm-style affix pool. This is additive: existing shields are unchanged. Godlike unique remains **Helys Event Horizon** with its previously approved powers. The tier count, base defense and requirements remain to be decided; do not infer them from armor or firearms.

**Maintainer-approved Tamed Unique: Helys Guardian Horizon**, standard unique, intended 5% pool (denominator and interaction with other Helys items TBD); +100% AC, +30 flat AC, +25 percentage points block bonus (final cap TBD), +100 all attributes, +50% all resist, +30 flat damage absorption, indestructible, Fastest Hit Recovery, Fastest Block, Omnidirectional Block, Energy Conversion at 25% of actual eligible blocked damage, capped at max MP once per accepted hit. Native successful block behavior is preserved; no separate Godlike Absolute Block extension. No Death Denial or set bonus. Maintainer approved name and numbers on 2026-12-27. Block/resistance caps, damage ordering, tier/base defense requirements and shared drop pool still need explicit contracts before creating IDs, drop rolls or renderer hooks. Do not duplicate the already staged asset. CI pin/version unchanged; no dispatch.

Source staging `d740a6331355c3cae59be1e19385484e6a692692` (tree `0a219e0009f7b92b667bcdd299bd18963f52f287`): original `overlay/Source/two_fronts/horizon.hpp` holds ordinary/Guardian/Event profiles, shared staged asset paths, standby/block frame contract and clamped once-per-hit conversion arithmetic (caller still responsible for eligibility and deduplication). `overlay/test/two_fronts_horizon_test.cpp` compiled with `g++ -std=c++17 -Wall -Wextra -Werror -pedantic` and ran PASS. No item registration, cursor mapping, native enchant wiring, collision/combat hooks, renderer hook, or drop logic yet; no full prepared-source or Android QA here. The previous owner-only art archive remains intact; matching backup for this incremental WIP source is pending. Build #14 / 0.9.17 run 52086157079 completed successfully; remains pinned to source `1a3d7abf36024df2b3fb6b65e514ae5a33bd1781`, before Horizon and armor WIP. Do not equate that build with this staging or promote a later release without verified backup.

Verified owner-only Event Horizon shield art WIP checkpoint [Drive](https://drive.google.com/file/d/1hQS-a942W5Zub8gyukDA2K2GkOujbpSU/view), SHA256 9e598362ff9b23784b27e20ee126cbf09593cbe659b17621e4853cb19dc368c8, 23498488 bytes, exact source 8a395529b067aa5467236680691315972e0fc6a2 and main f186a562d58a2002195e3add5458b35a7c3fac94. Drive confirms only owner and no sharing. Original generated source and approved two-state concept preserved. No CI dispatch.


## WIP — Helys Event Horizon original expandable shield

Source 8a395529b067aa5467236680691315972e0fc6a2, tree dfbe1cd3e3d241f6671b57507feb7fadbfb9d678; 1850 prepared files, SHA256 3a2e6f8510bb4b8954bb371b8b41466d9e4d53654baec16f7f438a3e745a4bf8. Maintainer approved original generated personal forearm-mounted silver/navy gravity emitter, translucent cyan pointed kite shield (not the Two Fronts Gravity Shield base facility). Standby = compact shield, block = rapid expansion to cover full crouched/standing character from above helmet to ground; retract after actual block animation; same simulation state/phase in native 2D, ISO3D and FPS. No new physical wall/collision or invulnerability based merely on visual expansion. FPS field translucent enough to preserve visibility; active animation synchronized with native block, not separate timed hit mechanics. Do not copy a third-party shield or replace regular shields.

Original standalone generated source PNG SHA256 e4552553bc156889ed1b6e1db29cbde1401764f4bbdfadb742cdae659b4521f3 retained in private checkpoint. `overlay/tools/import_helys_event_horizon.py <original-source.png> <output>` produces `overlay/assets/two_fronts/event_horizon/inventory.clx` (56x84), `field.clx` (frame 0 standby 28x42, frame 1 expanded 96x144), shared `palette.rgb`, and `field.png` (128x192 RGBA, subdued alpha on cyan interior and bright edge/metal more opaque) for the future native/3D renderer. CLX remains binary-alpha and needs runtime blending for translucency. These are source assets, not an eight-direction animated shield or a 3D model/renderer yet; attach the field to the existing forearm orientation and use projected body-relative sizing when implementing. Existing procedural shield-equipped actor motion remains unchanged. 196 asset inventory, deterministic conversion, exact CLX round-trip after resampling/quantization, 7 Python CI tests and attribution PASS. No cursor ID, item mapping, unique powers, visual animation hook, drop roll, or actual in-game rendering yet. No CI dispatch, 0.9.17 release pin unchanged.

Approved design concept **Helys Event Horizon** Godlike super rare, Diablo + Hellfire, intended 0.01% (pool TBD): +500% AC, +200 flat AC, +100% block chance bonus (final cap to define), +100 all attributes, +100% all resist, +200 damage absorption, indestructible; Fastest Hit Recovery, Fastest Block, Omnidirectional Block, Absolute Block (successful block absorbs 100% eligible damage), Energy Conversion (100% actually blocked damage becomes mana, capped at max MP, once per accepted hit). Preserve existing 200 DEX + 200 VIT shield talent for sniper/Gatling; no death prevention on shield, no set bonuses. Exact resistance/block cap, block eligibility and energy conversion ordering require implementation contract, and renderer needs same authoritative state from block animation and actual native combat. No new build requested.


Verified owner-only unique armor inventory art WIP checkpoint [Drive](https://drive.google.com/file/d/1O-TY8fZkx7R7wW7EIbmC3XERcYYGqbXA/view), SHA256 c0f9fc8fd54849597cfe4fbade6eb2b4d276ea208e71a653bd08cb0726636a4c, 19329343 bytes, exact source 0bf379319c4e99fac4fc6a216af7e252e981458c and main dad31b77ac62cdeca9da2786c5711ebc90f418d6. Drive confirms only owner and no sharing. No CI dispatch.


## WIP — three Helys unique armors, original MK2/MK3 inventory art

Source 0bf379319c4e99fac4fc6a216af7e252e981458c, tree b4d7c2e16902826d59c9eb2f6b1b05f2b8496fea; 1845 prepared files, SHA256 a994de60b7553ae12d060af079f1251e7af53ac35d697d49f2d46984bb4c89c0. Maintainer approved import of original Two Fronts 0.94 inventory artwork: `Resources/Armor/Amphibious/inventory_2.png` SHA256 78fb888503a19ebb135226d7eadd148136e24e6d9d29bf65f7e59fa3d69903fd, `inventory_3.png` SHA256 43b968f5ce22fe66dc7b8c28333816e85f2ff229af7c993db6167ef6e90a63e3. Source images 320x200, visible bounds 52x95 and 49x103; 2x3 inventory format 56x84, common nearest-neighbor scale 82/103, bottom-centered, original proportions/colors. `overlay/assets/two_fronts/unique_armor/inventory.clx` contains exactly two frames: 0=MK2/Ion, 1=MK3/Gravity and Eternal, shared RGB palette. Reproduce via `overlay/tools/import_two_fronts_unique_armor.py <authorized-TwoFronts.zip> <output-dir>`. Deterministic output, lossless CLX round-trip after resize, 192 CMake assets, attribution and 7 CI Python tests PASS. **Asset staging only:** unique IDs, cursor mapping, actual item stats, powers, drops and death hook not yet implemented. Existing equipped MK2/MK3 walking skins unchanged; T3 flight remains deferred. No CI dispatch, 0.9.17 release pin unchanged.

Approved unique design, both Diablo and Hellfire, no set bonuses:
- **Helys Ion Bastion**: Tier 2 / Medium, inventory frame 0, original MK2 skin. **Helys Gravity Bastion**: Tier 3 / Heavy, inventory frame 1, original MK3 grounded skin. Same effects, T3 naturally higher base defense (base AC values still to specify): +100% AC, +30 flat AC, +100 all attributes, +25% maximum HP, +25% maximum MP, +25% HP regen, +25% MP regen, +50% all resist, indestructible. Adaptive Armor +5% AC per received hit, cap +100%; Fastest Hit Recovery for dual-wield; Emergency Protocol on lethal hit restores 50% HP/MP, 60s cooldown. 5% intended tame drop; pool/denominator TBD.
- **Helys Eternal Bastion**: Godlike super rare Tier 3 / Heavy, same inventory frame 1 and same original MK3 grounded skin as Gravity. +500% AC, +200 flat AC, +100 all attributes, +500% maximum HP, +500% maximum MP, +500% HP regen, +500% MP regen, +100% all resist, indestructible. Death Denial prevents lethal damage, restores all HP/MP, no cooldown. Adaptive Armor +10% AC per received hit, cap +500%; Absolute Stability (immune to negative attribute effects), Fastest Hit Recovery and knockback immunity. Intended drop 0.01% (pool TBD).
- **Supersedes earlier slot boundaries:** fastest hit recovery is approved for all three armor uniques so dual-wield is viable; Fast Block stays with shields. Lethal-hit prevention belongs to armor, including cooldown-limited Emergency Protocol on tame uniques and unlimited Death Denial on Godlike. Amulets have no death prevention. Resistance cap, damage order, adaptive stack lifecycle, lethal hook ordering, cooldown persistence, max HP/MP overflow clamp, exact base AC and drop pool interaction still need explicit implementation contracts. Do not silently add flight, set bonus, extra defensive mechanics or change save IDs.


Verified owner-only Psi Amp amulet asset WIP checkpoint [Drive](https://drive.google.com/file/d/1mP3-sBGAervMYB7wED4cy02JOQl2JnY7/view), SHA256 77ae4bc3f799508b4b0953926a4dad007e76087324db4fe9754ac5806d759ec5, 19309851 bytes, exact source c506526de6fe00cd49aa6e49166e56c664e628e4 and main d11b16911a8dbbf323a1b5462db8596f9da8a37d. Drive confirms only owner and no sharing. No CI dispatch.


## WIP — Helys defensive amulets (shared Psi Amp art)

Source c506526de6fe00cd49aa6e49166e56c664e628e4, tree e0e7ae1209e51954bca8feca21247fa96dc9dd61; 1842 prepared files, SHA256 4691ccfaacf34c598dad978e434a648e1f8d72a72354e1d363753b92d91acf20. Maintainer selected the original Psi Amp inventory image from their Two Fronts 0.94 prerelease archive, `TwoFronts/Resources/Equipment/Combat/STR_PSI_AMP_inv.png`, SHA256 04a226c2e9bce3f5b304c44cadcc33e7f6005f75194e039627ef73e7661718f5. One shared 1x1 (28x28) CLX and independent RGB palette in `overlay/assets/two_fronts/amulet/`; original visible 14x24 pixels preserved losslessly and centered, no resampling; reproducible with `overlay/tools/import_two_fronts_amulet.py <authorized-TwoFronts.zip> <output-dir>`. Asset registered in CMake (190 entries), deterministic CLX round-trip, 7 Python CI contract tests and attribution PASS. **Asset staging only:** no cursor ID, item mapping, unique powers, drop roll, starting inventory changes, save format or runtime integration yet. CI 0.9.17 unchanged, no dispatch.

Maintainer-approved concept for both Diablo and Hellfire, same sprite:
- **Helys Absolute Aegis** — super rare defensive counterpart to super rare firearms: +500% AC, +200 flat damage absorption, +100% all resist, 95% damage reduction, 95% chance ignore hit, +500% HP/MP regeneration, +100 all attributes, 500% damage reflection; immunity to knockback/curse as proposed, but fastest hit recovery and associated stagger immunity belong to shields. No Death Denial. Super-rare exact roll to align with weapon rarity only after deciding shared vs separate eligible pool.
- **Helys Guardian Aegis** — tame series: +100% AC, +30 flat absorption, +50% all resist, 30% damage reduction, 15% chance ignore hit, +25% HP/MP regen, +100 all attributes, 50% reflection, 5% intended drop. Fastest Hit Recovery reserved for shields, so original Harmony proposal must be reconciled with native hit recovery rather than silently stacking it on the amulet.
- **Hard boundaries:** death prevention/full HP/MP restore belongs to super rare armor, Fastest Hit Recovery and Fast Block to shields. All-resistance cap, damage application order, reflection recursion/eligibility and drop pool interaction need explicit contracts before implementing actual powers. No set bonus. Do not invent item IDs or change existing keys/CI until authorized.


Verified owner-only original Marine T1–T3 WIP checkpoint [Drive](https://drive.google.com/file/d/18oTDTDrOYwVlP_jpyL9Yfjid3DGdnB7V/view), SHA256 96cc02755627b787f4aa8dc114aebb5da1689710c87c69494d4d14392f232085, 19299315 bytes, exact source dbc8d93c0ba85264193047a4d62942f11c74ce71 and main 92d8a9d34140d2b82af300f90d6095b9b36f49ca. Drive metadata confirms single owner and no sharing. No CI dispatch.


## WIP — Marine native armor appearance

Verified owner-only Marine armor WIP checkpoint [Drive](https://drive.google.com/file/d/1HQzZrpcQRWv5rdqQd7H4k9zXsVtHQjJH/view?usp=drivesdk), SHA256 c9526d894343054eac3f168bef1d7efa67291e5751d0af28d992f74bdfbd38cb, 21383262 bytes, exact main cf2c9f3d2106fbb6a22aa0fe974bec9a84cc969b, full history equivalent refs and prepared WIP manifest. Routine receipt only; no dispatch.


Post-0.9.17 armor WIP source dbc8d93c0ba85264193047a4d62942f11c74ce71, tree acfda6d2a9dc145ddc7384fcce72bb1e092d7b13; 1839 prepared files, SHA256 6745650d35bbba2400010029f2219b0c8660ab012bad9fef4663cc22e24df369. **Authoritative maintainer skin contract:** native Light (high nibble 0) = T1 Aqua amphibious personal armor (existing MK1); Medium (1, including Arkaine's Valor) = T2 original energetic/magnetic-ion suit (MK2); Heavy (2) = T3 original flying magnetic-ion suit with backpack thrusters (MK3), *ground walking animation*, not flight pose or flight mechanic. Do not recolor MK1 or add new armor categories, set bonuses or skin-selection save fields. Use the existing native usable chest category and independent weapon state, including cache invalidation/party portrait. Each original skin has its own CLX geometry, palette, 8 directions, 8 walk phases and all six weapon/shield variants. Existing T1 assets unchanged. T2/T3 assembled from maintainer-supplied TwoFronts_0.94_prerelease.zip with `overlay/tools/import_two_fronts_armor.py`: T2 `Resources/Armor/Amphibious/battle_2`, T3 first 283 entries of `UNITS/XTF_FLIGHT_ARMOR.PCK/.TAB`, never the subsequent flight-phase entries. Original P7a/P7c workflow recovered from private migration documentation; MK1 idle+walk assembly reproduced pixel-identical for all 72 frames. T2 torso bob uses original hip offsets rather than the MK1 bob; T3 uses corresponding T2 hips because thrusters are integrated into other layers. 42 sheets and 1600 frames each, 3200 new frames passed lossless CLX round-trip; idle and walk visually inspected, T2/T3 armed/combat/cast poses are derived using source arms, original weapon sprites and existing procedural shield; they are not an exact re-run of the retired full combat assembler, and combat pose/occlusion still needs device verification. Original MK1–MK3 art ownership/authorization was documented by maintainer in P7b/P7c; no third-party game data imported beyond the authorized project assets. 10 standalone Two Fronts C++ tests, 9 Python tests, CMake inventory 188 files and attribution PASS; unrelated GoogleTest suites could not run because headers are absent. Prepared tree verified from prior hashed WIP plus new overlay. No native Android compile/handset test. CI 0.9.17 pin and version unchanged; **no dispatch**. Next authorized build: test gear equip/unequip on device (including Valor, unusable chest, load/save, weapon switch and death), ensure T3 ground walk with both thrusters, all camera modes; then adjust derived pose details if needed. Flight-for-mana, armor unique inventory sprites and set bonuses are not part of this phase (no set bonuses requested).


## 0.9.17 — two Helys unique series and test kit

Verified owner-only pre-CI checkpoint: [Drive](https://drive.google.com/file/d/1BqB3poNTrLFXHNEqcN15S8WvDdnVT6_T/view?usp=drivesdk), SHA256 e0f58d0f7401011fa7310e187e5549d58524904f855677cbc8fc6e3d81f5edb0, 21369941 bytes, exact main 70804becb6bf8c2faa8408c057feb4e81d68a8bb, full history equivalent refs and prepared manifest. Not an APK. Routine receipt only.


0.9.17 candidate, source 1a3d7abf36024df2b3fb6b65e514ae5a33bd1781, 1752 files, prepared SHA256 1d661bf2b400ad9c7b87cc7001932e4aedd16bf6d52182fba6226cdcb812192b, versionCode 26. 15 standard Helys uniques (mapping 21015–21029, exactly 500/10000 eligible ordinary Marine SP kills), 15 super rare (existing 21000–21014, 1/10000), common roll disjoint; no HF lock. Standard +100%/+30 damage, +50 hit with full armor penetration and pass-through, -30% cooldown, 5% direct physical life/mana steal, +100 all stats, 125% regen, +10 all 3 elements; super rare retains previous stats. Both Harmony, native 255 indestructible sentinel (250 ordinary durability cap), Devastation 5% x3 and Peril x2 on direct physical hits (native pre-class-bonus self-cost, min 1 HP, mana shield rules), combined x6, no multiplier on splash/elemental. Native flags remain 128 slots; custom uniques excluded from native unique roll, packed recreate uses UID offset 0 super / 1 standard, full-save mapping stable. New Marine has all 15 identified super rares plus existing buckler; DEV > RARE KIT in single-player town upgrades normal firearms in existing inventory/equipped slots in place, no duplicates or replacement of enchanted items, no general cheat UI. Test results 13 portable C++ + 9 Python + 2 Java (jdk.compiler module) PASS, 102 CMake asset entries and attribution PASS. Android compile/relink/sign and handset save/tooltip/cadence/RARE KIT pending. Explicitly authorized one Android build; no recurring monitoring requested. Existing 0.9.16 release remains verified until success.


## WIP after 0.9.16 — super-rare Helys Unique firearms (2026-12-27)
- Source ea2fc973230d37829c804b1d74bc7574044d4383, tree adedc5134b8d8ae830388f9a77952d9343db9406, prepared 1752 files digest 13a9595d33b698bb7e1504e09f8b5ecdbec8c700665f325a9a0b839a50821ac2; release pin remains 0.9.16 run #13, no Android build authorized or dispatched.
- 15 original named uniques in common base/HF catalog, stable unique mapping 21000–21014, one unique base key per existing firearm (native base item mappings unchanged). Six original combination types use existing six slots; native fixed stat fields plus identity-derived runtime effects, no packed/full save layout enlargement. 90+15 Diablo or 110+15 HF entries fit native 128 flags. Packed recreation deterministically resolves base+CF_UNIQUE; full load validates mapping. Identified equipped firearm only, existing non-Marine/vanilla/MP restriction. Save/load/name/identification on Android still untested.
- Rare drop design: unbiased 1/10000 roll per eligible ordinary nonquest Marine monster kill, chosen uniformly among all 15; replaces normal loot only on success. No tier gate, no guaranteed source or cheat/debug spawn introduced. Ordinary/quest/special monster drops remain on their prior path. Unique base IDs do not enter native random unique selection. All 15 share Annihilation (+500% base damage, +200 flat), Absolute Precision (+200 to hit, 100% armor penetration, pass through monsters but stop at wall/object/range; normal 95% hit cap except existing petrified behavior), Eternal Overdrive (-80% interval, indestructible sentinel 255, Harmony), Dual Siphon (50% each of actual direct physical damage, applied after shot cost; no overkill/splash/elemental leech), Ascension (+100 each attribute, 6x mana regen existing baseline; new HP regen base VIT/25 times six), Trinity (+100 fire, lightning, magic separately with native immunity and resistance). Base attribute cap unchanged. Unique damage uses native aggregate percent/flat stats. Gravity 3x3 remains physical; direct-path victims reserved for direct hits, duplicate splash targets excluded per shot. New custom type IDs appended; normal affix pool unchanged.
- Clock supports 80% interval and bounded four-shot sub-tick carry on repeated native attack requests; unique attacks bypass ranged animation gate, still require aim/trigger, spin and mana per accepted shot. Portable 50 ms tick simulation reaches 51 shots inclusive t=0–1000 ms, no idle backlog; real Android input/animation/50 shots/s not yet proven. Dual wield and cheat UI later.
- Diagnostics schema 19 HELYS_UNIQUES rolls/drops/shots/pierce target encounters/hp_regen64/mana_regen64. 13 C++17 contracts passed, latest targeted two rerun after final constant refactor; 9 Python checks, 102 asset inventory and attribution passed. Java unchanged but JDK/compiler/cache unavailable in this environment, not rerun. No native compile/sign/relink/handset tests. WIP source reconstructed from verified prior durability archive plus exact 17 changed files. Next: authorized Android build, update CI version/pin and verify packaged two_fronts_unique.tsv bytes, six tooltip powers, save/restore across both modes, rare drop, actual cadence, leech/regen, resistances, Gravity overlap and wall blocking.

- Verified owner-only Helys unique WIP checkpoint [Drive](https://drive.google.com/file/d/1JbPjEc3EXrHjQTBnV9xer1W4LqEUCagy/view?usp=drivesdk), SHA256 0e0b9fc921a71e6999bf5dfb5d24ccca5ba6eb318a26d62c0ebb7f5336034bc0, 21038317 bytes, exact main f2204afffaa366683ba70c1ebcb9fb1101ce7f0f, source history/equivalent refs, matching prepared source, unchanged CI and separate WIP manifest. Routine receipt only; no dispatch.

## WIP after 0.9.16 — firearm durability balance (2026-12-27)
- Source 18fdebfb2bc3a0fb62f4f4083928cb452bc6c4a7, tree 6e885e4ba5c7d6c79eb92b258185d2b6651eeb9d, prepared 1749 files digest 6fbf191ae1e3aef658d48e7f6001be04406767867050c1eb440f58e1c46fa18a; supersedes durability numbers in historical entries below. New standard firearms 84 base, 250 max for positive percentage durability affixes; native 255 indestructible unchanged, existing saved durability not reduced. Sturdiness 105–147, craftsmanship 126–168, structure 168–250, many 168, plenty 250. All existing percentages and accepted-shot wear frequencies unchanged (roughly 28–29 min base, 83–88 min 250 at standard continuous cadence). Base/HF affix tables unchanged. Portable constexpr boundary checks, actual 15-row catalog/cadence test, 9 Python and 102 asset inventory/attribution passed. No Android build; source pin for released 0.9.16 remains unchanged. Next approved build retest save/repair and enchant acquisition/device gameplay.

- Verified owner-only durability WIP checkpoint [Drive](https://drive.google.com/file/d/1fY16ObrsIVPCn6a0pwBzDLT3G0xz4X7s/view?usp=drivesdk), SHA256 9662943d5dbca21af3c6d507b4d7a6eaa1f162a3769f480329fd1f056bbddcb2, 21011336 bytes, exact main ec6efc935668059351af76a7d8530c494aff33a3, source history/equivalent refs, matching prepared source, unchanged CI and separate WIP manifest. Routine receipt only; no dispatch.

## WIP after 0.9.16 — independent firearm category (2026-12-27)
- Source c8f91a62d622c51aede4540109935b6ac51434bf, tree 6a244b0610e8a5e15003b1b06c4b93a1735e2c39, prepared 1749 files digest 371906b0b834795a3be84d27307af75f4834a12ce9afead4b1f21231841277d6. Previous combat fix source 344a23eea735d8ed8052925ffff59828eb07ebc6. No build authorized; unchanged Android CI release pin 0.9.16 #13.
- Append native ItemType::Firearm and independent AffixItemType::Firearm bit. All 15 standard gun catalog rows use Firearm; fixed IDs, ranged animation/dispatch, native equip, repair, shrine and vendor integration. Legacy full saves migrate by resolved item mapping; firearm magic names use saved strings instead of regenerating against a changed pool (native Android save round-trip pending). Base and HF prefix/suffix tables explicitly tag compatible firearm affixes; bow flags unchanged. Piercing, Puncturing, Bashing allowed on firearms; Bashing is still not a bow affix. No 100% penetration unique or enemy pass-through added.
- Hitscan uses native damage percent/flat and to-hit/armor pierce, elemental direct-hit fire/lightning with immunity/resistance, direct physical 3/5% leech after mana cost, knockback, finite durability capped at 254 for firearm durability bonuses (255 reserved indestructible). Speed affix reduces firearm interval by 10/20/30/40% based on strongest native tier; base cadence and windup unchanged. Gravity physical splash uses enhanced damage, no splash leech/elemental bonus. Existing native bow behavior retained. Firearm-only custom affixes/uniques later.
- 12 C++17 portable tests, 2 firearm-table Python + 7 existing CI Python tests, 2 unchanged cached Java contract binaries rerun, 102 asset inventory and attribution passed. Fresh prepared tree reconstructed from verified prior WIP plus exact changes matches byte-for-byte; baseline archive not available locally. Native Android compilation and actual item generation, load/save, damage/elemental/leech and gameplay remain unverified. Next authorized build: pin exact WIP, bump version, handset tests.

- Verified owner-only Firearm WIP checkpoint [Drive](https://drive.google.com/file/d/1-NhBybnhX6fK5wEkcDaNeX4IOgZCKF2P/view?usp=drivesdk), SHA256 430330d24a084603ec022382574e41d615e005c3637d64cec73805909804782b, 21006971 bytes; exact main 8bd0cd138ffa47e1a5883ffe65814dd930e2cba3, full history/equivalent refs, prepared source and unchanged CI plus separate WIP manifest. Routine receipt only; no dispatch.

## WIP after 0.9.16 — Gravity AoE, sniper geometry and durability (2026-12-27)
- Source 344a23eea735d8ed8052925ffff59828eb07ebc6, tree 6fc23e7f96b11a92ff9232f8c3f8c217270c14b7, prepared 1748 files digest c9c4d7abf7b6c931e288986221d35646d8df84f857569828d2f9b93c8f688acd. Builds on approved balance WIP cff47cf973c0e5268e0b00c22b013c2593edf7b1; no Android build authorized or dispatched. Manifest/workflow remain pinned to the successful 0.9.16 run #13 until approved next version. Existing damage and tier names retained.
- Gravity detonates on physical wall/object/monster impacts even if the primary damage roll fails; open-space/range misses do not detonate. Wall blast centered in near-side reachable open tile, corner handled, no damage through solid walls. Direct hit full base damage, eligible nearby monsters (including failed center roll) half with deduplication, immunity/gargoyle/golem protection and no self damage. Breakable targets snapshot then use native BreakObject. Existing other tiers remain single impact. Up to nine cosmetic impact sprites, centered on precise aim ray for central hit and neighboring reachable tile centers at hit height (FPS); 2D/ISO use native tile positions. Native missile capacity may limit visuals without limiting damage; schema 18 counts bursts, eligible cells, spawned/dropped visuals, wear/broken.
- Sniper 2015→2095 triangles: original 80-triangle stepped receiver/barrel sleeve overlaps both separated regions; deterministic repair_two_fronts_sniper.py checks reviewed input Git blob then adds geometry. Credits retained/updated; no new third-party scene or asset. Host raster and geometry regression verifies formerly empty forward interval; visual device QA pending.
- Newly created firearms: native finite repairable 200 durability (255 means indestructible). Accepted shot only, wear one point probabilistically 1/40 pistol, 1/14 sniper, 1/200 Gatling: ~20–21 seconds expected continuous fire per point, ~67–70 minutes from full at sustained fire before repair. No per-victim/animation/failed-trigger wear, no shield wear from gunfire; at zero native removal. Existing saved 255 indestructible items deliberately retained, including ambiguity with native indestructible oils; no save format changes. Native repair/handset and old raw saved item name/stat presentation remain to be tested; current shot damage reads registry.
- 12 C++17 contracts including adjusted schema assertion (first full host pass found stale schema 17 test, fixed/retested), 7 Python, 2 Java, exact 102-asset inventory, credit verifier, deterministic HWM reproduction passed. No native compile/sign/relink or handset verification for WIP. Next: ask maintainer to authorize a build, then increment version and pin exact WIP; on-device test Gravity wall and grouped enemies, visibility/occlusion, model silhouette/zoom, finite durability/repair.

- Verified owner-only combat WIP checkpoint [Drive](https://drive.google.com/file/d/1F5tnDpSC_zffln2tIMD3Rk94MoFExRcR/view), SHA256 f8009fd484f08b2e12908cf01cb966feda3c0a43b3280df5665a9f80a258034d, 21083821 bytes, docs checkpoint main ab3b1b2212f19990258a8495af6a177341e32183, source history, prepared source and WIP and unchanged release CI manifest archived. Receipt only, no dispatch.

## WIP after 0.9.16 — approved five-tier standard firearm damage and names (2026-12-27)
- Source cff47cf973c0e5268e0b00c22b013c2593edf7b1, tree e77e484f993bd2810a0a6e238cddb7a3fed9fb86, prepared 1747 files digest 842eefe18775d84e8692d83ef4370f7da0c03428a24a1324bc3d3f82e5d18d03. Unreleased WIP on source branch, based on verified build #13; CI manifest and workflow remain pinned to the successful 0.9.16 source 77a5a90f9cac8bff74e6cee57e9a6337e8c8bd69. Do not dispatch with stale pin or change version until the maintainer authorizes a new build.
- Conventional 1–4, Sono-Laser 3–7, Sono-Plasma 5–9, Sono-Resonance 10–15, Gravity 15–20 base per-hit damage for pistol and Gatling. Sniper fixed 4×(max−1): 12/24/32/56/76. Updated authoritative sono_laser.hpp and native two_fronts_sono.tsv, exact matching full names (Pistol, Sniper Rifle, Gatling); short family labels, stable mapping IDs, cadence, mana, range, other item fields and save format unchanged. Host regression checks all 15 names and min/max across registry and actual table, 12 C++17 + 7 Python + 2 Java contracts, 102 assets and attribution passed. Native Android/device verification pending.
- 0.9.16 handset evidence: Gravity Gatling 99 shots, 54 impacts, 3 splash victims, all 35,464 frames Vulkan Direct, 113.753 FPS (interval average). Gravity Sniper 28 shots, 24 hits, 7 splash victims; total session 86,542 Vulkan Direct frames, 118.38 FPS, no dropped/fallback. User reports incomplete splash/AoE and detached sniper barrel. Confirmed source: wall and failed direct hit return before AoE; single center impact only. Sniper HWM 2015 triangles, 18 vertex-connected components, missing connection in forward axis; no near-plane face discard at current poses in host analysis. Next separate fixes: Gravity physical-impact 3×3 with LOS and visual footprint; re-export/repair sniper geometry. Neither fixed here. Retain all other prior work; no dispatch.

- Verified owner-only WIP recovery checkpoint [Drive](https://drive.google.com/file/d/1G9SSA3W47eGmyuiG9rGSZYNamvGXm5_a/view), SHA256 ae8ec6699a2ad4f57d72278d5124fd9330c6271224e02f0ea824adfb89514620, 21063529 bytes. Exact docs checkpoint main f217c454071f1224aa6cd1720486841cd03cf0b0, source and matching prepared tree, WIP and unchanged release CI manifest and source history archived. Receipt only, no CI dispatch.

## 0.9.16 verified Android build #13 — 2026-12-27
- [Run 52037976696](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52037976696), job 160899817707, success; all steps including ARM64 compile, package/catalog/notices integrity, independent LGPL relink and permanent signing passed. CI main da15588d0fa41663a83c40769b52ad14f812d67f, source 77a5a90f9cac8bff74e6cee57e9a6337e8c8bd69. All 1747 downloaded source files match the verified prepared checkpoint byte-for-byte; recipient kit embeds identical source ZIP.
- org.helys.engine 0.9.16/code 25, ARM64 only, permanent certificate SHA256 ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a. CI v2/v3 signature verified; extracted APK certificate independently matched in both signature blocks. Artifact 17947551398, standalone APK 14018501 bytes, SHA256 c44a4710507d99268fa8237818fd74680f566da1199017acecece4ff8e131f72; saved in maintainer Library. All three archive and inner checksums verified. LGPL evidence artifact 17947850504, matching source/kit 17946519849; source ZIP SHA256 27f1abfd66d25390f0865f9f472492758b61a656fe17fdf29809a587f45a3c59, kit SHA256 0874eead558d5a091a0c95705142c87158d8cd232b87579dc11381ba13830462.
- No new dispatch or feature changes. 0.9.16 handset installation, precise anchor alignment, occlusion and ISO/2D parity not yet tested. Next: maintainer handset QA; monitoring exception ends on this successful build.

- Verified owner-only release checkpoint (both SHA256, size and owner-only permissions confirmed): [part 1: history/source/docs/APK/relink](https://drive.google.com/file/d/18rD25NTuGL8qLIDfQqWz0rUth7i7NdSa/view), SHA256 bbcd44f9e7c901736bdcd29d66aef13e475d8031c778af1dcfac0c2998c78260; [part 2: matching source and recipient kit](https://drive.google.com/file/d/1Q9OsFDE2d72N5YxgTL_nFfixagB3jR8V/view), SHA256 6aae03bf3b64b147ea34d15b5d34a4a1fb3085075c240b0d6e6fdbbe2abda365. Exact checkpoint result main 057b213fd1b9c4f566e0a8d0f3236771af3c6086, tree d15a76dac2b4ea685dbf592b806b77b8b2ccf5aa. Hourly automation paused (confirmed is_enabled=false). Final routine backup receipt only; no new build.

## 0.9.16 — FPS impact anchor correction (2026-12-27)
- Maintainer 0.9.15 handset report: schema 16/code 24, 34,078 frames all Vulkan Direct, zero dropped/fallback, 114.917 interval-average FPS (not draw-only), 180 firearm shots, 88 wall + 4 enemy audio events, 92 impacts, zero audio load failures, 15,689 Gatling model frames and no model fallbacks. Player visually confirms hit effects work but snap to grid and incorrect height in FPS. Gravity splash/talents/progression still need QA.
- Source 77a5a90f9cac8bff74e6cee57e9a6337e8c8bd69, tree e4c015398cfc1620227f06a461a9f4739e9ec27c, versionName 0.9.16/code 25, prepared 1747 files digest 717877da54a177317b83d585254a07c206d96a2708f567920f6c810a57a5c4be. Native DDA retains its selected tile and classification while returning entry/exit ray depths and surface normal. Cosmetic impact missile stores fixed-point world anchor; FPS uses center of the sprite at that ray point with slight near-side depth bias, projected through the existing common Vulkan/CPU billboard pipeline. Actor anchor uses approximate sprite center plane; wall uses tile boundary (not triangle-accurate geometry or surface decals). Existing camera pitch projection determines height; 2D and ISO retain native tile sprite rendering. No damage/audio/Gravity footprint/mana, asset bytes, save format, signer or Actor Maker changes. No floor/ceiling impacts added.
- Schema 17 WEAPON_IMPACT_ANCHORS counts precise spawns, walls, collection, tile-only events and fallback; collected is not pixel visibility. Acceptance: same wall tile at several screen heights/lateral aim positions, moving camera after shot, near/far, edge occlusion, enemy/barrel hits, 2D/ISO unchanged and CPU/Vulkan parity on handset.
- Host 12 C++17 contracts, 7 Python packaging tests, 2 Java contracts (JDK compiler module), exact 102-file inventory, attribution and fresh reconstruction from verified 0.9.15 prepared source all passed. CI independently re-materializes exact baseline ZIP; full Android compile/sign/relink subsequently passed in #13; phone QA pending.
- Maintainer explicitly authorizes one test build and hourly check/correct/retry until success; no duplicate queued/running job; only confirmed failures corrected with tests, exact pin and verified owner-only checkpoint. Stop on success or access/signing blocker; deliver APK. No other feature work in this candidate.

- Build #13 queued at 02:27 CET 2026-12-27, [run 52037976696](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52037976696), job 160899817707, CI main da15588d0fa41663a83c40769b52ad14f812d67f. [Verified owner-only checkpoint](https://drive.google.com/file/d/1w-I_SaZYgXDG27GzVNPGYycZmRsRfKyd/view) SHA256 c3644350e1e63810ebed63a41949e598d3ff706db50d76eca8f9ad5a356a4316; source/CI exact trees, prior history plus local equivalent checkpoint refs. Hourly monitor created; #13 succeeded, no additional dispatch.

## 0.9.15 verified Android build #12 — 2026-12-27
- [Run 52023747052](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52023747052), job 160853858435, completed successfully at 00:29:57 CET. Exact CI main c22c19e3942452f348218c3e51412b43991a5712 and source 5d078f7fd64ef667f51e4663309aa61f5ef4bef6, prepared digest 0e115b0d8520d8bd3a564052d60da36777039134d77e6c87acd598d1d082bbb6 (1747 files).
- ARM64 compile, exact packaged asset/notices verification, independent LGPL recipient-kit rebuild/relink with both modified-library markers, final permanent signing and package identity all succeeded. org.helys.engine 0.9.15/code 24, certificate SHA256 ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a. All three downloaded artifact archive digests and inner SHA256SUMS verified.
- INSTALL-APK artifact 17941822052: standalone APK 14018501 bytes, SHA256 9994886fa828e4506c3bd17c17d48a29d296d34e69d2463caf0bc7f946a98ccd. Relink evidence artifact 17940634944; matching source/kit artifact 17942220608. Source ZIP SHA256 3c28bc07357d03ceed486a87e7533f62c69998d69f39ca435c50c95314cede9d; kit SHA256 a27a74c93ba08f5dafd164ab07877e04be435d916797a1721c40e4557401aeac.
- Owner-only source checkpoint previously verified (see below). No new dispatch or feature changes. Standalone APK saved to maintainer Library. Handset startup/update, gameplay, audio, RGB/recoil, shields, progression and save compatibility still untested; dual wield and manual wind-up remain planned. Next: maintainer handset QA, no more monitoring/builds for this candidate.

- Verified owner-only release checkpoint (both archive digests and owner-only permissions confirmed): [part 1: history/source/docs/APK/relink](https://drive.google.com/file/d/1Yp3gpSjlNN0ZDHZuRDr4_NFhbHi5hBnz/view), SHA256 6b382ade27bf97f2b77dbcb0ee23f6d75b242805d5481906d53de529914dfc45; [part 2: matching source and recipient kit](https://drive.google.com/file/d/1kxtrpysZFai8qEwULUcFzHK5VEAA8UY7/view), SHA256 f2fe4a1f6b6a9ef797205106f3d39bb9da0fa348e4a7567c398e41d247401d4a. Checkpoint main e5458cd1ac26c93f7cd75a0cd53886534965dd23; automation verified paused.

## 0.9.15 packaging hotfix — 2026-12-27
Build #11 [run 52018296430](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52018296430), job 160836459130: ARM64 compile and dependency collection succeeded; package verifier failed first on missing assets/two_fronts/sono_laser/impact0.clx. Identity package org.helys.engine 24/0.9.15 passed, relink/sign/upload skipped. No usable APK.
- Root cause: CMake/Assets.cmake explicit packaging list omitted all 37 new files: 5 impact CLX, impact palette RGB, 30 WAVs and audio notice. Added exact paths, no gameplay or asset byte changes. New early CI inventory check requires all 102 Two Fronts source assets, rejects missing/stale/duplicate entries. Regression checks detect the original omission. APK byte-for-byte verification stays unchanged.
- Corrective source `5d078f7fd64ef667f51e4663309aa61f5ef4bef6` tree `c2f1ce1f4f2091abe6079947ffee248d4b4ab774`, versionName 0.9.15/versionCode 24 unchanged (failed candidate never signed); prepared 1747 files digest `0e115b0d8520d8bd3a564052d60da36777039134d77e6c87acd598d1d082bbb6`. Authorized one corrected dispatch after verified tests and owner-only backup. No changes to application identity or permanent signer; Android relink/sign and handset remain pending.
- Fresh exact materialization, inventory check (102 files), 12 C++17 contracts, 7 Python tests, 2 Java contracts and attribution passed.
- Corrected build #12 dispatched once: [run 52023747052](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52023747052), job 160853858435, main c22c19e3942452f348218c3e51412b43991a5712, queued as of 2026-12-27 00:17 CET. [Verified owner-only backup](https://drive.google.com/file/d/1W8gag6MBaR5dW5EnQFzf22UYb0Pi9Yzr/view), SHA256 `0589da11a3c421c0bb2d69962859a6d366a02bd83b1e3a019e9d04217837ede1`. No second dispatch.

## 0.9.15 — Marine progression and shield talent (2026-12-26)
Source `c2fa2cee12112e27fff54b55ae126085aeefee5e` tree `238e509da01f5f2a48ce9d7e7a5846117ce3e93b`, versionCode 24, 1747 files, manifest SHA256 `d0bf206811b5bd516c1eeeaf21633ab3a6fe8e3593f2f1726ff2a82edf245654`. Supersedes the audio-only source pin before any dispatch.
- Fresh exact materialization, 12 C++17 tests, 4 Python packaging tests, 2 Java contracts and attribution validation passed; native Android/handset still pending.
- Marine starts at 30; each level automatically raises all four base stats by 3 or 4 using 30 + floor(170 × (level−1)/49). Level 50 naturally reaches 200 each. Existing allocations/elixir bonuses are retained subject to native maximum 250; unspent points still cap 255 and no new unspent points are granted. Old saves catch up to the schedule on their next level-up (already level-50 saves are not migrated). Other classes unchanged.
- Single-player Marine with base DEX >= 200 AND base VIT >= 200 can equip a shield alongside any tier of sniper/Gatling using native one-hand inventory and block mechanics. No dual wield or extra shield view model; test equip/swap/save/reload and block on handset.
- Passive MP regen = Magic/25 MP/s × 2^floor(base VIT/50), multiplier capped at 32; 200 VIT is x16. Existing NoMana/pause/full pool gates retained. Test boundaries and full pool on device. Existing dual wield and manual wind-up designs still pending.
- Maintainer requests one build now and hourly checks until this candidate succeeds; diagnose actual failed logs, update source pin, run tests and verified Drive backup before each corrective dispatch; no duplicate builds while queued/running, stop on success or access/signing blocker and provide verified APK or Actions link. This is specific authorization for 0.9.15 only.

- Build #11 dispatched once, [run 52018296430](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52018296430), job 160836459130, main e99f7c2da8e799350a39a7019c078ee44750a951, queued as of 2026-12-26 23:29 CET. [Owner-only verified checkpoint](https://drive.google.com/file/d/1fsvRaTF565VmuXExjXunLYPz3_uF0Qhi/view) SHA256 `6e735c60f8b0527b2a99509b90a03a369859251316b78b0acc919726b46aae26`. Hourly build-only watch authorized and created; no duplicate dispatch.

## 0.9.15 — combat audio and impact feedback (2026-12-26)
Source `6f47005846072fc0937ebb4ce30f7862a4552bc6` tree `b972f094a2ae31f6399e5923ae77fcdc39225170`. VersionName 0.9.15 / versionCode 24; prepared 1747 files, SHA256 `b12fb4d34bf52404846329f57a3aecb8ee5aa0aff4ecdfeea5fafcb52b92943c`.
- Maintainer listened to and approved five original procedural motor previews and fifteen combat SFX. Native audio uses one byte-identical Fire/HitEnemy/HitWall_Ricochet per technological tier (all three families share fire); original motor steady segments become three crossfaded loop pitch bands per tier, driven by authoritative SpinFor and level/pause/active/equipment state. Initial mix attenuation and pitch bands provisional. No third-party recordings. Cache/load failures, event requests and motor voice start/stop in schema 16 diagnostics. Existing native sound volume/pan and cleanup paths retained; audio does not affect damage/mana.
- Original user-provided Two Fronts effect animations imported (ML, SP, PHOSPHOR provisional mapping, Gravity impact and conventional smoke), stationary cosmetic native missiles, base/Hellfire table rows, no new moving projectile or damage. Wall hit places visual on nearby visible-side tile instead of behind solid geometry, not exact sub-tile decal. Enemy/object effects on accepted hits. Gravity damage rule unchanged; range termination no longer counts as wall impact. Colors of GPU weapon model use RGB directly, old sprite fallback resolves palette index. Pistol model-only pitch recoil; crosshair/camera unchanged. FPS/ISO/2D visuals, rapid-fire audio mix and wall alignment need device QA.
- Dual wield talents and separate manual wind-up button are still planned, not implemented in this audio checkpoint. No final texture pass.
- Host 12 C++17 contracts incl. base/HF missile TSV, 4 Python package tests, 2 Java contracts via JDK compiler module, Helys notice and exact 1747-file fresh materialization passed. Approved sound bytes and motor WAV format checked. Native Android compilation/sign/relink and handset not verified yet. User authorized one Android build; no polling after dispatch.


## 0.9.14 — low-poly FPS models, hitscan and breakables (2026-12-26)
Source `a29ed7561f629e8455c87c96ef5066f5e2f49ae5`, tree `c6387ba5b4e34292715259477ec3b89701250025`.
VersionName 0.9.14 / versionCode 23, prepared 1706 files, canonical SHA256 `e93bf26bb7a3e7b8f8037b5be63bf89a1cd6873ac97cd96967f7f5711132a6a5`.
- Three authorized CC BY art models reduced for the handset: 1800 pistol, 2015 sniper, 1302 Gatling triangles. HWM1 bounded quantized face streams, rotor pivot, original licensed attribution and modified-asset notices in assets and redistribution notices. No GLB, original studio/HDR, third-party texture, or game archive shipped. Reproducible Blender packer consumes private prepared source.
- Camera-space perspective triangles for all 15 weapon variants, independent world FOV, original shield and weapon sprite fallback, native ISO/2D inventory art unchanged. GPU foreground triangles and equivalent CPU painter pass; CPU transforms/sorts faces, Vulkan rasterizes on direct route. Placeholder palette colors, scale/pose and painter ordering (not separate depth buffer) need handset QA. Rotor is a separate rigid part animated by actual spin-up clock including decay. Sniper zoom retained. No final textures, optic camera, recoil or 3D actor changes.
- All firearms resolve immediate native first impact. FPS camera DDA ray, 2D/ISO tile trace; hard walls and closed doors block, intact breakables use native BreakObject at range, preserving native barrel explosions/loot/chain. Monster hit chance remains native-style DEX/armor and physical damage. Gravity centers 3x3 on a successful direct hit, center full and adjacent half damage as provisional balance; walls obscure adjacent targets, unique neighboring monsters and breakables affected once, no direct self/friendly damage (native explosive barrel damage still unchanged). Energy hit visuals reuse the four stable user-owned projectile graphics as short stationary cosmetics (5 ticks), never moving or applying damage; full impact animation and conventional impact visual still deferred. Every fired attempt consumes mana; blocked/empty misses are now recorded as fired misses, not silent rejects.
- Diagnostics schema 15: weapon model frames/fallback, per-weapon object hits (including splash objects), splash victims and cosmetic impacts; projectiles expected zero. Host 12 C++17 contracts including actual shipped HWM parsing/projection/rotation/CPU raster and grid/ray classification/9-cell footprint and native TSV tokenizer, 4 Python package tests, 2 Java tests, notice verifier passed. Fresh baseline re-materialization verified exact 1706 files. No native Android compilation, signing/relink or device QA claim yet.
- Maintainer explicitly authorized one Android build. Keep permanent signer, no polling after one dispatch. NEXT: verify on handset model framing, spinner, zoom, touch crosshair on monsters/barrels/cruxes, native chain, Gravity adjacent targets, all views, current REPORT schema 15. Final textures, effect details, conventional hit visual, sounds, uniques and armor remain later.

- Build #10 dispatched once: [Android CI](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51991109969) from main `ad68b985961f579d5d326fa0559de32558336618`; queued at dispatch, not polled. [Verified private source checkpoint](https://drive.google.com/file/d/1vb2th5Pm24UwgrET3MPdoMmcuGoApIod/view), SHA256 `f92e53b42d1c829d74f52663b4a5b6fedb6488c928b60850652635478fc31dda`.

## 0.9.14 handset visual report — 2026-12-26

- Screenshot shows a polygonal pistol foreground with pronounced red/pink areas: model is visible, but color remains wrong. User confirms no crosshair jump, pistol recoil is model-only. Screenshot is not independent proof of CI identity, signature or runtime counters; no CI polling.
- Code inspection found a definite independent GPU sprite fallback defect in `Source/engine/render/first_person.cpp` DrawViewItem: `DirectRgba(shadedPaletteIndex,0,0)` packs an index into R, zeros G/B; fix by resolving the shaded index through system_palette first. This explains a red-only sprite path, not necessarily the new model. DrawFirearmModel currently quantizes requested placeholder RGB via logical_palette then reads system_palette for GPU; the level palette may distort the intended colors. Direct RGB material colors for GPU and closest suitable indexed colors on CPU are the proposed separation. Check actual triangle packing/shader and diagnostic GPU vs CPU route before claiming model tint cause confirmed. Add targeted RGB regression, use high-contrast neutral steel/appropriate tier accents, test fallback and model independently. No code change/new build in this diagnostic checkpoint.

## Future feature — dual wield talents (2026-12-26)

Maintainer requested STR 50 dual pistols, STR 100 + DEX 100 dual snipers with alternating reload opportunities, and STR 200 + MAG 200 dual Gatlings, individual per-weapon damage and separate pistol fire controls. Updated Gatling design: shared fire for concurrent dual shots, second button for manual rotor wind-up without shooting; independent cadence/spin/mana/damage, with hold/release semantics to validate. Planned pistol visual recoil with upward kick and recovery per hand; original rotor-synchronized procedural/generated audio later, no unlicensed imported audio in distributed packages. Clarified: dual snipers use one shared fire button; each rifle independently applies its own Swiftness, cadence/reload and mana cost, fires as soon as ready while held, and never waits for the other rifle or strict alternation. Feasibility/design only; see TWO_FRONTS.md. No source/CI pin change, no extra build.


## Previous 0.9.13 firearm design/diagnosis (2026-12-26)

Maintainer identified the red FPS object as the Gatling hand-sprite (not a stuck projectile), then requested impact-only visual effects instead of traveling weapon projectiles. Current approved design direction, not yet implemented:
- All 15 standard firearms use one immediate native gameplay-space hitscan path. Preserve cadence, mana, range, hold-to-fire, Gatling pre-rotation and sniper zoom. FPS uses the actual crosshair ray, with native 2D/ISO targeting preserved.
- Conventional, SonoLaser, SonoPlasma and SonoResonance have single-target damage and visual-only impact effects. Gravity alone is intended to have a 3×3 tile footprint centered on the hit, like an explosive barrel; exact damage/falloff and self/friendly-damage semantics still to settle. Impact art should not be a moving projectile or apply damage on its own. Sounds and additional armor/unique/enchanted tiers remain deferred.
- Maintainer reports barrels cannot be targeted by FPS attacks. Source inspection of 0.9.13: firearm Attack() sends RATTACKXY before the ObjectUnderCursor breakable-object branch; TrySonoShot's trace only considers monsters and IsMissileBlockedByTile returns true for intact missile-blocking barrels. Energy projectile branch also stops before object collision, and native BreakObjectMissile only breaks cruxes. Thus merely enlarging aim or enabling lock-on cannot fix barrels. Fix with a shared first-impact classification distinguishing hard walls, intact breakables and eligible enemies; use native BreakObject for a directly hit barrel/crux, preserving barrel loot and chain/explosion behavior. Do not bypass targeting/occlusion or change protected interactions.
- NEXT: implement/test the common hitscan and valid breakable targets (including wall/door obstruction, hit vs miss and FPS camera-relative ray); then Gravity area validation (map bounds, unique victims, no double hit, occlusion), visual-only impact presentation and diagnostic counters. Current 0.9.13 code and CI pin unchanged; this is a design/diagnostic documentation checkpoint, not a new APK or native QA result. No build authorized for this non-blocking change.

## 0.9.13 — startup-blocking missile TSV hotfix (2026-12-26)
Source `d62a7c378b42d6a5ac9d7f53e63bc1aa4733fd78`, tree `36c998656a8195404df1e2307de0cf110b190d68`.
VersionName 0.9.13 / versionCode 22; prepared 1692 files, canonical SHA256 `f5cb1e3cc5e8b3df8cfab1372b78a4de8c4c4fe058c425be420ac69397681bcb`.
- Maintainer reported handset fatal startup dialog: `txtdata\missiles\misdat.tsv` does not have the expected columns after 0.9.12. This is a true game-entry blocker, not a feature issue. No new weapon/armor/visual features bundled.
- Root cause: exactly two prior stock tail records lost the trailing tab that represents the eighth empty movementDistribution column when four energy missile records were appended: base row 69 `DiabloApocalypse`, Hellfire row 109 `OrangeExplosion`. Restore only the two tabs; exact 0.9.11 stock table prefixes now byte-identical. Do not trim TSV whitespace or relax native loader errors.
- Added `test/two_fronts_missile_table_test.cpp` using the actual engine `GetNextField` tokenizer. It failed as expected on original base row 69 and separately original Hellfire row 109; corrected native base/Hellfire missile and sprite tables pass all eight-column, row-count, ordering, and custom mapping checks. CI runs this test before Android compile and compares packaged base missile/sprite TSV bytes to prepared source.
- Host: 11 C++17 contracts (10 prior + native TSV regression), 4 Python package tests, 2 Java tests, notice verifier passed. Fresh verified 0.8 baseline materialization matched all 1692 files. Maintainer authorized one corrected build: [run #9](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51983838332), CI commit `535985b2d8642de4835043a4aece699b59a2eb49`. Restricted source backup [0.9.13 hotfix checkpoint](https://drive.google.com/file/d/1_MM5zg9tE5Pq0tfvDSdJLEAkKXffA0oC/view), SHA256 `45505480dad4ca975e0e8f48be530df0d3630ffff9f57a794b0f02d3e364c1bd`. CI artifact signing/relink status not independently rechecked. No polling.
- Maintainer rule: a confirmed startup/game-entry blocker authorizes exactly one corrected build after diagnosis, regression and backup; no need to ask again. No feature bundling or monitor/retry loop. See AGENTS.md.
- Handset evidence (2026-12-26): schema 14/versionCode 22 report reaches first gameplay frame; dungeon screenshot and two load/level resumes confirm game entry succeeds. 26,368 VK_DIRECT frames, zero dropped frames/fallback/CPU/bridge copies, interval average 105.284 FPS, draw avg 9.382 ms (p95 15 ms, p99 22 ms), one screenshot copy; no suspected movement stalls in 2D/FPS. One NEW Marine starter-loadout event, source 32×40 rendered 64×80.
- Four Gatlings exercised: SonoLaser 76 fired/76 native projectiles/5 hits; Conventional 21 fired/0 projectiles/0 hits; SonoResonance 13 fired/13 projectiles/0 hits; Gravity 40 fired/40 projectiles/0 hits. Total 468 attempts, 150 accepted shots, 129 native projectiles, 21 hitscan shots, 150 mana spent, 145 spin-up rejections, 143 cooldown rejections, 8 mana rejections and 22 invalid target rejections. Only 5 recorded hits; test intent and aim are unknown, so hit accuracy/collision is not established by this sample. Projectile damage counter is base damage. No evidence yet for other 11 weapons, sniper zoom, all-view parity, drop/save/reload, or full inventory fit. Screenshot contains a large red pixelated object on camera right; its identity is not yet confirmed. 3D weapon models remain separately prepared, not integrated.
- NEXT: ask maintainer to identify the red object and confirm if shots targeted enemies. Controlled aiming/occlusion test across FPS and 2D/ISO, all 15 weapons, zoom, held-release/spin-up and full inventory/save gates remain. No startup blocker remains in this report; no further build without explicit authorization. Raw handset evidence remains private.

## 0.9.12 — five-tier standard firearm test candidate (2026-12-26)
Source `3ad327673f36c90d9c897ebebe5a37c5756ddec1`, tree `34e80a71e37216bc5248327042fa42ce74ba9b32`.
Prepared 1691 files, canonical SHA256 `ffc5e53d372114b86a1ebadc47d8d787a986e67fffd6e32571acc1fc169e6709`.
Android versionName 0.9.12 / versionCode 21, unchanged permanent package and signer.
- All 15 standard weapons (Pistol, Sniper, Gatling × Conventional, SonoLaser, SonoPlasma, SonoResonance, Gravity).
  Existing SonoLaser mappings 20000–20002 remain; 20003–20014 appended. New Marine has all 15 plus buckler in native grid; existing saves keep old loadout. Compact 1×1 pistols and 1×2 rifles/Gatlings, no save layout expansion. All standard Bow items, zero drop chance, no unique/affix generation. No armor or sound additions.
- Reviewed user-provided original Two Fronts 0.94 sprites: inventory, floor, forward directional hand views, four tier projectile sprite sets; imported RGB palette with native palette approximation. Repeatable importer tools/import_two_fronts_weapons.py; original archive not committed. Shared six Marine body animations remain provisional across tiers.
- Conventional hitscan; energy tiers native moving projectiles, 2× native arrow initial velocity, tile-swept collision, stored base damage, native hit resolution, no custom sound. Per-tier provisional damage caps 3/4/8/12/16; sniper 4×(max−1), 1500 ms, no weapon cap; pistol 500 ms, Gatling 100 ms; costs 2/10/1, pistol/Gatling 12 tiles. Gatling spin request 500 ms, 1s decay after short request grace, no mana during spin-up.
- FPS uses camera crosshair direction and elevation/lateral test (native tile collision approximation, not mesh hitboxes), no monster lock-on; native 2D/ISO targeting retained; native held-attack repeat. Forward hand art in viewmodel, spin shake placeholder (no animated rotating barrel). Sniper zoom 30 degrees on Z / touch button, reduced pointer sensitivity and reset on unequip/view change. Controller-specific zoom binding pending.
- Diagnostic schema 14: 15 per-weapon counters, projectile launch and spin-up rejection counts. Projectile damage counter reports base damage, not all native bonus/resistance adjustments. Host 10 C++17 warning-as-error contracts, 4 packaging tests, 2 Java tests, original asset conversion reproducibility and exact 1691-file tree comparison passed. Android compile/sign/relink/device behavior unverified; one authorized dispatch requested. No automatic CI polling.
- NEXT handset: NEW Marine test save, verify all 15 fit/equip/drop/reload; every tier compared in 2D/ISO/FPS, airborne shots, obstruction, crosshair aiming, zoom and held release, Gatling spin-up and decay, mana/damage/regeneration, REPORT. Armor tiers, flight, unique/enchanted bow affixes, sounds and special effects remain deferred.


## 0.9.11 — native standard SonoLaser and MK1 scale (2026-12-26)
Maintainer tested 0.9.10: Marine moved in 2D/ISO3D/FPS with zero suspected
stalls in the supplied report, SHOT works per maintainer (the report's zero
readback counters alone did not establish a failure). MK1 visibly too small
even in 2D. Maintainer authorized scale, standard guns only, then one build.
Source `9f69a27c41d4358d5a72526e6cc9da1a51b65a93` (tree `6bdf1d6c5320272bbe3c0f61c5d9ef7d19f40e82`),
versionName 0.9.11, versionCode 20, prepared files 1685, canonical SHA256
`ca6d8f20c140507a795c03075bc2ae95430d2c76e95114756aa6372dc53b6440`. Exact pinned materialization from the verified 0.8 baseline passed.
- Original 32x40 MK1 directional assets retained; native load produces 64x80
  frames via transparent-safe 2x nearest-neighbor CLX decode/re-encode.
  Party portrait remains original scale, native collision unchanged.
- Three base SonoLaser items use Bow item type (future bow affix category),
  separate stable mapping IDs 20000/20001/20002, runtime indices 168/169/170,
  cursor IDs 229/230/231, original authorized inventory/floor artwork and
  six equipment visuals. Starter inventory for NEW Marine: all 3 and buckler,
  no auto-equip. Existing 0.9.10 saves are not automatically granted items.
  Zero drop rates, no magic/unique variants or new armor. Mana is ammunition;
  provisional indestructible durability (255), values 100/300/200.
- Native range attack starts a single in-engine hitscan: simulation clock
  owns cooldown; mana debit only on accepted shots, physical native damage
  and hit/kill handling, first eligible enemy on ray; walls/closed objects
  and blocked corners stop shots. Pistol 500 ms/2 mana/1–4/range12;
  sniper 1500 ms/10 mana/12/no weapon range cap; Gatling 100 ms/1 mana/1–4/
  range12. DEX-based native ranged chance, Marine VIT/MAG damage modifier;
  standard animations, no tracer, special effects or unique/affix rollout.
  Saves store stable mappings; transient cooldown not serialized.
- Passive schema 13 adds persistent per-weapon attempt/fired/rejection
  counters (range, blocked, mana, cooldown, invalid), hit/miss, damage and mana,
  plus 2x scale and visual transitions. Movement schema remains.
- Host: 10 C++17 warning-as-error contracts passed, including MK1 scale
  and trace/cadence; source CLX stream lengths, item registry/cursor/sound
  table bounds and attribution checked. Exact 1685-file materialization
  matched. Java/Android compile, independent relink/sign, actual inventory,
  sustained hold/fire cadence, LOS/damage, and save/reload on phone pending.
- One 0.9.11 CI run dispatched: [run #7](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51957178527), queued at request; CI commit `c1db6ba37ae92b8a71be51190cbd2ceade09c967`. Permanent signer and one-job pipeline retained. Do not monitor after dispatch; check only on request. Recovery archive: `Helys-0.9.11-sono-checkpoint.zip` in [restricted Drive folder](https://drive.google.com/drive/folders/1MtzZXSS0MMqRgfUPucyVH94riKdfL_Vb); verify checksum and Git refs before restore.
- NEXT handset: new Marine save, compare sizes, equip/drop/pickup each gun
  and pistol+shield, check carry/cooldowns/mana/range/closed doors, all three
  views, save/reload; export REPORT. Then uniques and enchanted weapons using
  native bow affixes. New armor/effects deferred.

Last reviewed: 2026-12-26.

## 0.9.10 — grouped class selection / movement test candidate (2026-12-26)

Maintainer requested one Android build to isolate the previous movement/idle
failure, then no further build until class, inventory and shooting are
integrated. Exact source `b05b06fa037a5e489ac1eb0aa52f29ca13f539a0`,
tree `62bc4cf67def0a6e801e40c6ae85b908b75ad299`.
Freshly materialized 1679 files, canonical SHA256 `ee27fd26d7f4dc1df20d7dbdbdf64f60767a18e1d6caf104451d68c139ee50f8`.
ARM64 versionName 0.9.10, versionCode 19; original permanent identity unchanged.
- New Hero -> Diablo (Warrior/Rogue/Sorcerer), Hellfire (Monk/Bard/Barbarian
  if Hellfire mode is active, including hidden classes via native fallback
  graphics), Helys (Psionic Marine in full non-vanilla single player).
  Existing class IDs 0–5 unchanged; Marine ID 6. Back returns to group/class;
  one-class selection does not index a nonexistent second class. Native
  portrait placeholder 0 in class picker only; actual authorized MK1 sprites
  via existing loader, 32x40, unarmed. No new firearm items/cadence execution.
- Temporary empty starter loadout for isolation. Existing native stats and
  innate/regen hooks from WIP A/B remain. Do not treat weapon contract unit
  tests as actual firing integration. No deliberate changes to native input
  or movement rules; need real phone reproduction.
- Automatic passive schema 12 movement totals per class and view persist
  across event rollover; 100 ms observations, 1 s events, watch for pending
  path or held movement input without progress >=3s. Includes active/pause/
  modal/processing, touch/stick/capture, native path/future tile/action/frame,
  and FPS fractional position. Stalls are suspected, including legitimate
  walls, not proof of a fault; no direct event-side effects. No Actor Maker.
- Host: 8 C++17 warning-as-error contracts, 4 packaging tests, 2 Java
  contract tests (JDK 21 compiler module), source attribution and exact
  fresh materialization passed. Full native Android compile, sign/relink,
  physical class menu, movement, idle, scaling and saved-game tests pending.
- CI: main commit `6e6ea5c67f9e329287abd981796f2d463c93d786`, owner-dispatched
  [run #6](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51952308298)
  confirmed queued at 14:09 CET. Build + independent LGPL relink + permanent
  sign in one job; no successful completion or artifact verified. Do not monitor.
- Complete recovery archive verified on Drive: [0.9.10 movement checkpoint](https://drive.google.com/file/d/1qXNDU5yZhSQU18UmkBONmdwr3zqPhvHf/view),
  SHA256 `b7415f1cbc21f58431a7f58ef990c5945b71ed51e936d26d990784355481f85c`.
  New chat start: [pokračuj.md](pokračuj.md).
- Next: use a fresh disposable Marine save, compare Warrior and Hellfire,
  2D/ISO3D/FPS movement eight directions, hold/release, pause/resume,
  switch camera, save/reload; use REPORT to export automatic diagnostics.
  No additional build until requested after class/inventory/firearms integrated.
  Archive checkpoint GitHub = Drive. Previous WIP sections below historical.

## Two Fronts WIP B — native sprite assets and class profile

WIP source `5c60de62234366c49c4759462e6dec7387408e96`; source tree
`fcd78c8b76953508222d73f43b2a5b69a3f7d76e`. Original user-authorized 53
CLX/palette files are byte-identical to archived original source, staged in
modern assets path; new CMake packaging list and five class TSVs staged.
Native MK1 portrait/motion loader and frame count/palette adaptation added;
32x40 retained pending visual scaling check. Class still unregistered and
three starter item identities unresolved; no equipment visual switching,
native firing, cursor/floor integration or full engine compile. No CI or APK.
Next: modern stable firearm item mapping, starter inventory, equipment and
cursor/floor pipelines; then gameplay execution and diagnostic counters.
CI remains on 0.9.9 foundation. Archive current WIP and docs; no key changes.

## Two Fronts integration — active source-only WIP

Maintainer authorizes integration and all necessary changes, with automatic
diagnostics and no build. WIP source `4a758e1925aa3bc01e8d38392798706187a4a21f`,
tree `320c09e15b038a1ee7bfdb6a95680d0d273d0e07`, on Helys overlay branch.
Implemented portable original Marine/SonoLaser contracts, gated native
stat/skill/regen and tick hooks, and automatic native movement/phase/animation
sample plus suspected-stall watchdog in passive reports. Four standalone
portable tests passed. No native engine compile or Android build. Class ID 6
remains unregistered; no usable Marine, no item or sprite runtime integration,
no claim of fixed movement. Legacy source differs substantially; 19 patch
reject files recorded during audit. Source CI pin remains the 0.9.9
sprite-only source (not this WIP). Next steps and exact migration status:
TWO_FRONTS.md. No legacy repo and no key changes. Actor Maker remains off.
Archive WIP checkpoint to restricted Drive; 0.9.9 backup already verified.

## 0.9.9 candidate — sprite-only actors, Actor Maker disabled

Maintainer explicitly deferred Actor Maker to future live shadows. Hidden and
blocked Actor Lab / Relief / Warp; no worker polling or visible generation.
Native sprite rendering, native AI/animations and standalone Live Bench
unchanged. No file removal, no shadow implementation. Future shadow proxy
only, using generic or appropriately authorized geometry, independently of
native sprite rendering. Diagnostics remain available; future shadow metrics
are specified in ROADMAP/DEVELOPMENT. No Two Fronts changes.
Source pin `0a4c119cbab2c85375406dda72d46a4d167523ef`, tree
`46c674fa8e11b06e9e0f3141ed00b3246844af22`, 1609 prepared files,
SHA-256 `978bff50b6e9ddfba6b1eead300169f871c9377d0fe0b8a79ac082b9206a062c`.
Three portable C++ contracts and attribution verification passed; freshly
materialized source matched manifest. Actual Android compile/sign/relink,
Java tests and handset update not run. Version 0.9.9/code 18 staged for the
next authorized build; permanent signer, application ID and single-job
workflow preserved. No CI dispatched. Next: await maintainer direction.
Archive this checkpoint to restricted Drive; do not treat as an APK release.

## 0.9.8 — one-run / one-job packaging refinement

Maintainer stopped the previous run 51919663458 and explicitly requests all
build, relink and signature stages in a single Actions job. No additional
run dispatched. On main, preserve source pin
`284dceb2d1fe9296316fb982a8bed44a430c2dfa`, versionCode 17 and permanent signer.
Only job: Build + LGPL Relink + Sign. No inter-job APK transfer; unpack the
matching archived recipient kit into fresh source and dependency directories,
use a new Gradle home with no shared build-cache reuse, validate both LGPL
markers and source/kit checksums, recheck the original unsigned APK hash,
sign/verify and publish only the final APK. Source/kit and relink evidence
remain separate downloadable evidence artifacts. Protected environment on the
single job; signing secrets scoped to final step. Same runner (not a separate
VM for relink/sign). Four local packaging tests and static workflow contract
passed. Actual Android CI and handset update checks pending. No new game
source changes, no legacy CI and no Two Fronts changes. Next: review the
single-job workflow, wait for maintainer dispatch authorization, then provide
run link without polling. Archive exact CI checkpoint to restricted Drive.
Do not uninstall 0.9.7.

## 0.9.8 — APK delivery correction (maintainer test failure)

- Maintainer confirms 0.9.7 installed, 0.9.8 rejected by handset; requests a
  single unambiguous directly installable APK and explicitly approves public
  Actions delivery. Historical run 51916216741 completed build, independent
  LGPL relink and sign, but device installation failed. Compared exact signed
  0.9.7 artifact from run 51910891677 (ID 17898211639) with verified 0.9.8:
  both permanent v2/v3 certificate, valid ZIP CRC, identical resource table
  and manifest apart from versionName/code. The exact handset rejection is
  not yet known; no key rotation, uninstall or data deletion.
- Packaging-only correction at unchanged source pin
  `284dceb2d1fe9296316fb982a8bed44a430c2dfa`, versionCode 17. Workflow has
  three artifacts: CI-SOURCE-KIT-NOT-INSTALLABLE (truly unsigned .bin, source
  and kit), LGPL-RELINK-EVIDENCE, INSTALL-APK (one permanent-signed APK plus
  checksum). Protected signing after independent relink; zipalign before
  signing, verify final alignment/signature/identity/payload. Tests: four
  local packaging regression cases passed; exact 0.9.7 and 0.9.8 APK payload
  preservation verified. CI and handset verification of corrected output
  pending. No Two Fronts or Actor source changes.
- Next: owner-dispatch corrected workflow from main; provide run link and
  stop monitoring. Archive exact CI checkpoint to restricted Drive. If this
  APK still fails, obtain actual PackageManager error and installed signing
  identity before further rebuilds. Keep 0.9.7 installed.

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

- Exact public source `284dceb2d1fe9296316fb982a8bed44a430c2dfa`, tree `1a49159d3cd7b0dde8d593b4a4eb113c7e5a5385`, 1609 prepared files, canonical SHA-256 `ccf5e7a71f036c8aad5e29cd2f986a8ca6a569ab15729f2e519a56808678b842`. Version 0.9.8/versionCode 17; package/signing identity unchanged. Helys-native CI pin updated in this candidate; no Android compile/sign/relink result asserted. Java tests could not run locally (javac unavailable); unchanged Java contracts run in CI before compilation. Host full native syntax check was blocked by missing external SheenBidi header, not a reported source error.
- [Restricted checkpoint folder](https://drive.google.com/drive/folders/1Zkwj-XksUlpA_AjP8nkxpcPjKuCgh9vC); checkpoint is not closed until exact history, docs, manifest and prepared source files are uploaded and verified. Do not monitor repeated CI checks; record the actual run URL after dispatch. Scope limitation: level-scoped native type selection; not a new fully flat AI map, not reconstructed models.


## 0.9.7 — generic Actor candidate; Helys-native CI migration

- Candidate exact public code pin `f6e96df5ac4beb5c4eedd623e1a5c49dac602d08`; historical legacy CI candidate `a0f36e6091c4d460022517b15cf683d761adb5f2` (not run; retired). Prepared 1,609 files, canonical SHA-256 `5bba5a9a9c700af3236a11727a6f7c36a2f14b46848a636a5cec21f7935a008a`. [Restricted checkpoint folder](https://drive.google.com/drive/folders/1Yoxnr2MDW3YbdX6SGLppwfsKozvW8I6n). Build not yet verified; no repeated polling.
- Maintainer correction: `Diablo-fps-android` is legacy and stays untouched. Active Android CI moved to Helys `main` with manual owner-only dispatch, pinned published 0.8 source baseline and exact 0.9.7 overlay. Local re-materialization verified all 1609 files and canonical digest above. CI build, independent LGPL relink and permanent protected signing are distinct gates; no run or handset success asserted here. No Two Fronts changes.
- Helys-native CI commit `2495f72a310e10f822001eba5cece67f340d8f3e`, owner-dispatched from `main` with `sign_apk=true`. [Actions run #1 (51910891677)](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51910891677) was observed queued. Environment `helys-signing` restricted to `main`; both dedicated encrypted environment secrets were installed and their names verified. Original PKCS#12 certificate fingerprint verified locally before secret entry; transient transfer files removed. Independent LGPL relink precedes permanent signing. Neither CI result nor handset acceptance is asserted. Do not monitor repeatedly; legacy CI remains disabled and receives no further modifications.
- Helys-native CI checkpoint: [restricted Drive recovery folder](https://drive.google.com/drive/folders/14QQDH5gZEquZCDOenqGheEpPQmAuDgvE). Full Git bundle and main documentation/CI archive, exact refs and checksums; matching prepared 0.9.7 source remains in the immutable source checkpoint above. Check Drive checksum/owner-only metadata and local restore evidence in CHECKPOINT.md before closing. Build artifacts remain pending until the actual run succeeds.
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
