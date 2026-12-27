# Roadmap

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

Host results: 17 portable C++ tests including material/leech arithmetic and mirror; 7 CI Python + 6 catalog checks; 2 Java tests via jdk.compiler module; 197 CMake asset entries; notices and independently re-materialized exact manifest PASS. Full native/Android shader compile, relink/sign, package and handset test pending CI. No local glslang or Android toolchain. Next: verify owner-only Drive source checkpoint, then exactly one owner-dispatched build, share run URL without polling. Device QA: inspect both hands and shader RGB/alpha with landmark visible, compare 2D/ISO indexed approximations, audit Helys Leech totals versus HP/mana.

Deferred (following version): full depth-aware RGBA world renderer, per-frame forearm anchors/perspective fidelity, individual muzzle FX and Godlike T3 body armor item/equip-linked cyan/blue metal transform with independent 8-direction back thrusters for Warrior, Rogue, Sorcerer, Monk, Bard, Barbarian and future classes (see existing roadmap). No original game data or recreated proprietary sprites in distributable assets; generic procedural material/attachment system for authorized supplied assets only. Preserve existing Marine MK3 design, animations, native save and class rules. No flight in cosmetic stage.

## 0.9.19 — next candidate plan after 0.9.18 handset feedback (2026-12-27; design only)

The maintainer already supplied the focused 0.9.18 handset report and screenshots on 2026-12-27. The report provides runtime evidence, not full acceptance; do not repeat that exact test as a prerequisite to planning. This section supersedes the older "not yet tested / dispatch next" wording as a handoff for future work. The release/source pins remain 0.9.18; no new implementation, asset import, backup, CI dispatch or polling is authorized by this documentation update.

- **Universal materials:** implement reusable RGBA alpha blending for energy surfaces independently of the opaque metal frame, with an emissive energy mask and configurable `energyColor`. Investigate the persistent unwanted red/dungeon tint: distinguish the known sprite fallback channel issue, level palette conversion, and Vulkan shader/light application; the cause for 3D models is not yet demonstrated. Preserve dynamic brightness and intended material color, as well as native Diablo lighting behavior for native art. Horizon T1–T3 and Guardian Horizon retain cyan; Event Horizon uses the proposed golden energy transform on the same asset, geometry, transparency and motion, not a duplicated sprite set. Exact opacity is to be tuned for visibility.
- **Shield presentation:** compact standby, expanded full-body cover on block, eight facing directions and forearm anchoring in native 2D and ISO3D. Improve FPS placement and enlargement without obscuring the view. Keep the two standby/block states and their existing snap transition (maintainer accepts it); follow the actual block animation and retain native mechanics. Correct left-hand model orientation through the shared render transform. Preserve a steady crosshair and camera. No new collision or invulnerability based on appearance.
- **Life/Mana Steal:** investigate individual equipped-hand attribution and ordering after final eligible damage modifiers; symptoms reported, root cause not confirmed. Add bounded diagnostics distinguishing resolved damage, actual target HP loss, requested/awarded HP and MP, hand/item, and resource cap. Test a surviving target versus an overkill case, then alternating leech/non-leech hands with passive regeneration and block mana accounted for. Do not silently change the native eligibility/overkill policy or approved Godlike mechanics.
- **Godlike Tier 3 body armor (all native classes):** keep each class's existing heavy armor silhouette, geometry, shading, details and animation; recolor metal into the Helys cyan/blue palette and add two back thrusters as visual layers. No redesign. Support all Diablo and Hellfire classes (Warrior, Rogue, Sorcerer, Monk, Bard, Barbarian), including all enabled native hidden classes, with eight directions and visual parity in 2D, ISO3D and FPS. Activate only while the matching Godlike T3 chest item is actually equipped; removal restores the ordinary appearance. Do not recolor every ordinary Heavy armor or replace the separate Marine MK3 contract. Thrusters are visual only; actual flight is separate/deferred. Use locally authorized game assets; do not distribute original game data.
- **Verification before a later separately authorized build:** isolate alpha/color against neutral and tinted scenes with a landmark behind the shield, compare legacy sprite and 3D material paths independently, exercise standby/block and all eight directions, verify the left/right presentation, armor equip/unequip and save/load, retain regression tests and diagnostics, and then document and back up the verified source before the usual separately authorized signed build. No new release pin or build now.

## 0.9.18 — authorized Android candidate (2026-12-27)

**Current source:** `cbd8896ce736c861939dcbd3bbdb95cfccd499b7` (tree `7f518886a3b5be59a84e33e9660a2f8e394f5d0b`), branch `helys-0.9-actor-relief`; CI `main/.github/workflows/android-public.yml`, versionCode 27, prepared manifest 8a5399e08821871ab85c39d4cd0a89c88d3bbb4068c81901f8e45ec7424629a4, 1858 files. Previous successful 0.9.17 Actions run [#14](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52086157079). This section supersedes earlier open WIP / do-not-build notes for the authorized scope below. Maintainer explicitly authorized one new signed build; no CI polling or additional automatic build is authorized.

**Implemented in source:** three standard Horizon tiers share cursor 244 and identical standby/block field assets across 2D, ISO and FPS. Standard shield enchant pool; base IDs 20015–20017, unique IDs 21030–21035; Guardian (Tamed) and Event (Godlike) profiles and packed/full-save reconstruction. Native combat integrates absorption, block mana credit, AC, attributes, and recovery; Event preserves Barbarian vitality damage bonus, not the unrelated native shield AC penalty. Warrior pistol/Horizon; Rogue sniper; Sorcerer Gatling; Barbarian pistol/Gatling; Monk Gatling/sniper; Bard pistol/sniper; Marine all, DEX/VIT 200 native heavy-shield talent retained. Godlike item bypasses its own class lock; Godlike firearm/shield pairing bypasses heavy-shield restriction; dual firearm combinations require both Godlike. Mixed sniper pairs disable zoom; two independent shot clocks, mana/damage/wear per actual hand, shared fire input. Multiplayer unchanged. Native IDs and packed layout retained. Unique roll pooled across eligible Helys types, 5% Tamed and 0.01% Godlike, not independent per unique. Ordinary firearm base drop entries and tier levels are preliminary tuning. Horizon base AC 4–8 / 12–18 / 24–32, STR 0/40/80, durability 60/80/100, min level 1/12/24; these initial balance settings are implementation choices, subject to maintainer review. Godlike requirement bypass.

**Verified host evidence:** 16 C++ portable tests, 7 CI Python tests, 4 catalog Python checks, 2 Java tests, 196 CMake assets, attribution verifier and independently materialized manifest PASS. Diagnostic schema 21 includes per-hand shots and shield block credit. Full Android compile, clean relink/sign, package verification and handset testing are not yet proven. Known limits: no separate fire inputs, a shared pistol recoil/audio channel, approximate shield pose / two frames (ISO billboard opaque), native non-Marine body weapon graphics still use native ranged art; no full directional shield animation. Native resistance cap and block probability cap unchanged. Other defensive armor/amulet unique designs are not runtime registered. Existing staged Marine MK2/MK3 art included. No claim of stable release or device acceptance.

**Next action:** verify owner-only Drive checkpoint containing exact refs, source and manifest before one owner-dispatched Actions run; record run and backup receipt. After dispatch, end turn without polling. On maintainer request, inspect CI first failure or verify APK and device diagnostics. QA priorities: equip permutations / both hands / both same-type guns, save/load, class and Barbarian damage, independent cadence/mana, shield standby/block across views, native item paths, install/update identity.

## Approved Helys equipment allowances and Godlike exception (2026-12-27, open WIP)

Standard, enchanted and Tamed Helys gear follow the same class matrix. Warrior: pistol/Horizon; Rogue: sniper; Sorcerer: Gatling; Barbarian: pistol/Gatling; Monk: sniper/Gatling; Bard: pistol/sniper; Marine: all four, preserving existing talents (DEX 200 + VIT 200 for heavy gun + shield). This affects Helys gear only, not native gear or original classes' native equipment. Horizon explicitly has three tiers, all with identical sprite, field appearance and animation in native 2D, ISO3D and FPS. Tier base stats remain to be specified.

Godlike can bypass the class restriction for that actual item; ordinary/Tamed partner items still obey their own class eligibility. Godlike firearm or Godlike Horizon permits the firearm+shield pair without the Marine heavy-shield talent, provided both items individually qualify. Any two firearm families, same or mixed, may be dual-wielded when **both** are Godlike. A mixed pair with a sniper disables sniper zoom; single sniper and same-family sniper pair are not disabled by that rule. Dual guns must own independently advanced per-hand cadence, mana cost, damage, reload/cooldown and Gatling spin/rotor; never wait for the other hand; no fixed alternation, no shared clock, wear/damage/selection must identify the actual equipped hand even if both items have the same item type. Ordinary dual firearm talents remain separate planned Marine work; no premature native activation. The Godlike Event Horizon must preserve the Barbarian's native vitality-based damage bonus while actually equipped and usable; normal shield behavior and staff/bow exclusions remain unchanged. The separate native shield AC penalty is not changed by this approval (clarify if desired). No class-lock changes to native items, no invented native save IDs or MP enablement.

Source staging `7cf12b41dc02678dcefc24c9bf505922e7c70135` (tree `e62d080fa8c68c91a032ea2e9f5d709a7bb7ce20`): `overlay/Source/two_fronts/equip_policy.hpp` provides explicit domain class allowance, pair policy, mixed gun zoom suppression, three-tier count and Barbarian damage-bonus predicate. `overlay/test/two_fronts_equip_policy_test.cpp` built with g++ C++17 -Wall -Wextra -Werror -pedantic and PASS; enumerates all seven classes, four Helys categories, all rarities, both gun hand orders, mixed/same Godlike combos, Marine talent boundary and Barbarian exceptions. This is a staged policy, not a native equip/combat implementation: existing Player::CanUseItem still blocks firearms for non-Marine and multiplayer, native inventory/equip and save validation, per-hand clocks, input/rendering and Barbarian damage hook are not wired. Horizon item registration is also pending. For integration, map actual HeroClass and unique identity explicitly; apply a common gate to pickup/equip, swapping, auto-equip, save restoration and attack dispatch; keep rejected combos safe and avoid enabling unsupported loadouts until native dual simulation exists. No Android build, no CI pin change, no fresh verified backup for this incremental WIP yet.

## Horizon family — maintainer design update (2026-12-27, open WIP)

**Approved:** The shield base name is **Horizon**. All its tiers, ordinary enchanted variants and both unique variants share the original cyan expandable shield appearance and inventory art, as an explicit exception to tier-specific equipment art. Native 2D and ISO3D use the same art identity, silhouette, body-relative size, colors and standby/block state; retain prior FPS parity and translucent visibility. Camera projection/orientation may differ, but tier/rarity/affix does not change the visual asset. Ordinary Horizon uses the native shield category and ordinary eligible shield prefixes/suffixes, not a separate firearm-style affix pool. This is additive: existing shields are unchanged. Godlike unique remains **Helys Event Horizon** with its previously approved powers. The tier count, base defense and requirements remain to be decided; do not infer them from armor or firearms.

**Maintainer-approved Tamed Unique: Helys Guardian Horizon**, standard unique, intended 5% pool (denominator and interaction with other Helys items TBD); +100% AC, +30 flat AC, +25 percentage points block bonus (final cap TBD), +100 all attributes, +50% all resist, +30 flat damage absorption, indestructible, Fastest Hit Recovery, Fastest Block, Omnidirectional Block, Energy Conversion at 25% of actual eligible blocked damage, capped at max MP once per accepted hit. Native successful block behavior is preserved; no separate Godlike Absolute Block extension. No Death Denial or set bonus. Maintainer approved name and numbers on 2026-12-27. Block/resistance caps, damage ordering, tier/base defense requirements and shared drop pool still need explicit contracts before creating IDs, drop rolls or renderer hooks. Do not duplicate the already staged asset. CI pin/version unchanged; no dispatch.

Source staging `d740a6331355c3cae59be1e19385484e6a692692` (tree `0a219e0009f7b92b667bcdd299bd18963f52f287`): original `overlay/Source/two_fronts/horizon.hpp` holds ordinary/Guardian/Event profiles, shared staged asset paths, standby/block frame contract and clamped once-per-hit conversion arithmetic (caller still responsible for eligibility and deduplication). `overlay/test/two_fronts_horizon_test.cpp` compiled with `g++ -std=c++17 -Wall -Wextra -Werror -pedantic` and ran PASS. No item registration, cursor mapping, native enchant wiring, collision/combat hooks, renderer hook, or drop logic yet; no full prepared-source or Android QA here. The previous owner-only art archive remains intact; matching backup for this incremental WIP source is pending. Build #14 / 0.9.17 run 52086157079 completed successfully; remains pinned to source `1a3d7abf36024df2b3fb6b65e514ae5a33bd1781`, before Horizon and armor WIP. Do not equate that build with this staging or promote a later release without verified backup.

## WIP — Helys Event Horizon original expandable shield

Source 8a395529b067aa5467236680691315972e0fc6a2, tree dfbe1cd3e3d241f6671b57507feb7fadbfb9d678; 1850 prepared files, SHA256 3a2e6f8510bb4b8954bb371b8b41466d9e4d53654baec16f7f438a3e745a4bf8. Maintainer approved original generated personal forearm-mounted silver/navy gravity emitter, translucent cyan pointed kite shield (not the Two Fronts Gravity Shield base facility). Standby = compact shield, block = rapid expansion to cover full crouched/standing character from above helmet to ground; retract after actual block animation; same simulation state/phase in native 2D, ISO3D and FPS. No new physical wall/collision or invulnerability based merely on visual expansion. FPS field translucent enough to preserve visibility; active animation synchronized with native block, not separate timed hit mechanics. Do not copy a third-party shield or replace regular shields.

Original standalone generated source PNG SHA256 e4552553bc156889ed1b6e1db29cbde1401764f4bbdfadb742cdae659b4521f3 retained in private checkpoint. `overlay/tools/import_helys_event_horizon.py <original-source.png> <output>` produces `overlay/assets/two_fronts/event_horizon/inventory.clx` (56x84), `field.clx` (frame 0 standby 28x42, frame 1 expanded 96x144), shared `palette.rgb`, and `field.png` (128x192 RGBA, subdued alpha on cyan interior and bright edge/metal more opaque) for the future native/3D renderer. CLX remains binary-alpha and needs runtime blending for translucency. These are source assets, not an eight-direction animated shield or a 3D model/renderer yet; attach the field to the existing forearm orientation and use projected body-relative sizing when implementing. Existing procedural shield-equipped actor motion remains unchanged. 196 asset inventory, deterministic conversion, exact CLX round-trip after resampling/quantization, 7 Python CI tests and attribution PASS. No cursor ID, item mapping, unique powers, visual animation hook, drop roll, or actual in-game rendering yet. No CI dispatch, 0.9.17 release pin unchanged.

Approved design concept **Helys Event Horizon** Godlike super rare, Diablo + Hellfire, intended 0.01% (pool TBD): +500% AC, +200 flat AC, +100% block chance bonus (final cap to define), +100 all attributes, +100% all resist, +200 damage absorption, indestructible; Fastest Hit Recovery, Fastest Block, Omnidirectional Block, Absolute Block (successful block absorbs 100% eligible damage), Energy Conversion (100% actually blocked damage becomes mana, capped at max MP, once per accepted hit). Preserve existing 200 DEX + 200 VIT shield talent for sniper/Gatling; no death prevention on shield, no set bonuses. Exact resistance/block cap, block eligibility and energy conversion ordering require implementation contract, and renderer needs same authoritative state from block animation and actual native combat. No new build requested.


## WIP — three Helys unique armors, original MK2/MK3 inventory art

Source 0bf379319c4e99fac4fc6a216af7e252e981458c, tree b4d7c2e16902826d59c9eb2f6b1b05f2b8496fea; 1845 prepared files, SHA256 a994de60b7553ae12d060af079f1251e7af53ac35d697d49f2d46984bb4c89c0. Maintainer approved import of original Two Fronts 0.94 inventory artwork: `Resources/Armor/Amphibious/inventory_2.png` SHA256 78fb888503a19ebb135226d7eadd148136e24e6d9d29bf65f7e59fa3d69903fd, `inventory_3.png` SHA256 43b968f5ce22fe66dc7b8c28333816e85f2ff229af7c993db6167ef6e90a63e3. Source images 320x200, visible bounds 52x95 and 49x103; 2x3 inventory format 56x84, common nearest-neighbor scale 82/103, bottom-centered, original proportions/colors. `overlay/assets/two_fronts/unique_armor/inventory.clx` contains exactly two frames: 0=MK2/Ion, 1=MK3/Gravity and Eternal, shared RGB palette. Reproduce via `overlay/tools/import_two_fronts_unique_armor.py <authorized-TwoFronts.zip> <output-dir>`. Deterministic output, lossless CLX round-trip after resize, 192 CMake assets, attribution and 7 CI Python tests PASS. **Asset staging only:** unique IDs, cursor mapping, actual item stats, powers, drops and death hook not yet implemented. Existing equipped MK2/MK3 walking skins unchanged; T3 flight remains deferred. No CI dispatch, 0.9.17 release pin unchanged.

Approved unique design, both Diablo and Hellfire, no set bonuses:
- **Helys Ion Bastion**: Tier 2 / Medium, inventory frame 0, original MK2 skin. **Helys Gravity Bastion**: Tier 3 / Heavy, inventory frame 1, original MK3 grounded skin. Same effects, T3 naturally higher base defense (base AC values still to specify): +100% AC, +30 flat AC, +100 all attributes, +25% maximum HP, +25% maximum MP, +25% HP regen, +25% MP regen, +50% all resist, indestructible. Adaptive Armor +5% AC per received hit, cap +100%; Fastest Hit Recovery for dual-wield; Emergency Protocol on lethal hit restores 50% HP/MP, 60s cooldown. 5% intended tame drop; pool/denominator TBD.
- **Helys Eternal Bastion**: Godlike super rare Tier 3 / Heavy, same inventory frame 1 and same original MK3 grounded skin as Gravity. +500% AC, +200 flat AC, +100 all attributes, +500% maximum HP, +500% maximum MP, +500% HP regen, +500% MP regen, +100% all resist, indestructible. Death Denial prevents lethal damage, restores all HP/MP, no cooldown. Adaptive Armor +10% AC per received hit, cap +500%; Absolute Stability (immune to negative attribute effects), Fastest Hit Recovery and knockback immunity. Intended drop 0.01% (pool TBD).
- **Supersedes earlier slot boundaries:** fastest hit recovery is approved for all three armor uniques so dual-wield is viable; Fast Block stays with shields. Lethal-hit prevention belongs to armor, including cooldown-limited Emergency Protocol on tame uniques and unlimited Death Denial on Godlike. Amulets have no death prevention. Resistance cap, damage order, adaptive stack lifecycle, lethal hook ordering, cooldown persistence, max HP/MP overflow clamp, exact base AC and drop pool interaction still need explicit implementation contracts. Do not silently add flight, set bonus, extra defensive mechanics or change save IDs.


## WIP — Helys defensive amulets (shared Psi Amp art)

Source c506526de6fe00cd49aa6e49166e56c664e628e4, tree e0e7ae1209e51954bca8feca21247fa96dc9dd61; 1842 prepared files, SHA256 4691ccfaacf34c598dad978e434a648e1f8d72a72354e1d363753b92d91acf20. Maintainer selected the original Psi Amp inventory image from their Two Fronts 0.94 prerelease archive, `TwoFronts/Resources/Equipment/Combat/STR_PSI_AMP_inv.png`, SHA256 04a226c2e9bce3f5b304c44cadcc33e7f6005f75194e039627ef73e7661718f5. One shared 1x1 (28x28) CLX and independent RGB palette in `overlay/assets/two_fronts/amulet/`; original visible 14x24 pixels preserved losslessly and centered, no resampling; reproducible with `overlay/tools/import_two_fronts_amulet.py <authorized-TwoFronts.zip> <output-dir>`. Asset registered in CMake (190 entries), deterministic CLX round-trip, 7 Python CI contract tests and attribution PASS. **Asset staging only:** no cursor ID, item mapping, unique powers, drop roll, starting inventory changes, save format or runtime integration yet. CI 0.9.17 unchanged, no dispatch.

Maintainer-approved concept for both Diablo and Hellfire, same sprite:
- **Helys Absolute Aegis** — super rare defensive counterpart to super rare firearms: +500% AC, +200 flat damage absorption, +100% all resist, 95% damage reduction, 95% chance ignore hit, +500% HP/MP regeneration, +100 all attributes, 500% damage reflection; immunity to knockback/curse as proposed, but fastest hit recovery and associated stagger immunity belong to shields. No Death Denial. Super-rare exact roll to align with weapon rarity only after deciding shared vs separate eligible pool.
- **Helys Guardian Aegis** — tame series: +100% AC, +30 flat absorption, +50% all resist, 30% damage reduction, 15% chance ignore hit, +25% HP/MP regen, +100 all attributes, 50% reflection, 5% intended drop. Fastest Hit Recovery reserved for shields, so original Harmony proposal must be reconciled with native hit recovery rather than silently stacking it on the amulet.
- **Hard boundaries:** death prevention/full HP/MP restore belongs to super rare armor, Fastest Hit Recovery and Fast Block to shields. All-resistance cap, damage application order, reflection recursion/eligibility and drop pool interaction need explicit contracts before implementing actual powers. No set bonus. Do not invent item IDs or change existing keys/CI until authorized.


## WIP — Marine native armor appearance

Post-0.9.17 armor WIP source dbc8d93c0ba85264193047a4d62942f11c74ce71, tree acfda6d2a9dc145ddc7384fcce72bb1e092d7b13; 1839 prepared files, SHA256 6745650d35bbba2400010029f2219b0c8660ab012bad9fef4663cc22e24df369. **Authoritative maintainer skin contract:** native Light (high nibble 0) = T1 Aqua amphibious personal armor (existing MK1); Medium (1, including Arkaine's Valor) = T2 original energetic/magnetic-ion suit (MK2); Heavy (2) = T3 original flying magnetic-ion suit with backpack thrusters (MK3), *ground walking animation*, not flight pose or flight mechanic. Do not recolor MK1 or add new armor categories, set bonuses or skin-selection save fields. Use the existing native usable chest category and independent weapon state, including cache invalidation/party portrait. Each original skin has its own CLX geometry, palette, 8 directions, 8 walk phases and all six weapon/shield variants. Existing T1 assets unchanged. T2/T3 assembled from maintainer-supplied TwoFronts_0.94_prerelease.zip with `overlay/tools/import_two_fronts_armor.py`: T2 `Resources/Armor/Amphibious/battle_2`, T3 first 283 entries of `UNITS/XTF_FLIGHT_ARMOR.PCK/.TAB`, never the subsequent flight-phase entries. Original P7a/P7c workflow recovered from private migration documentation; MK1 idle+walk assembly reproduced pixel-identical for all 72 frames. T2 torso bob uses original hip offsets rather than the MK1 bob; T3 uses corresponding T2 hips because thrusters are integrated into other layers. 42 sheets and 1600 frames each, 3200 new frames passed lossless CLX round-trip; idle and walk visually inspected, T2/T3 armed/combat/cast poses are derived using source arms, original weapon sprites and existing procedural shield; they are not an exact re-run of the retired full combat assembler, and combat pose/occlusion still needs device verification. Original MK1–MK3 art ownership/authorization was documented by maintainer in P7b/P7c; no third-party game data imported beyond the authorized project assets. 10 standalone Two Fronts C++ tests, 9 Python tests, CMake inventory 188 files and attribution PASS; unrelated GoogleTest suites could not run because headers are absent. Prepared tree verified from prior hashed WIP plus new overlay. No native Android compile/handset test. CI 0.9.17 pin and version unchanged; **no dispatch**. Next authorized build: test gear equip/unequip on device (including Valor, unusable chest, load/save, weapon switch and death), ensure T3 ground walk with both thrusters, all camera modes; then adjust derived pose details if needed. Flight-for-mana, armor unique inventory sprites and set bonuses are not part of this phase (no set bonuses requested).


## 0.9.17 — two Helys unique series and test kit

0.9.17 candidate, source 1a3d7abf36024df2b3fb6b65e514ae5a33bd1781, 1752 files, prepared SHA256 1d661bf2b400ad9c7b87cc7001932e4aedd16bf6d52182fba6226cdcb812192b, versionCode 26. 15 standard Helys uniques (mapping 21015–21029, exactly 500/10000 eligible ordinary Marine SP kills), 15 super rare (existing 21000–21014, 1/10000), common roll disjoint; no HF lock. Standard +100%/+30 damage, +50 hit with full armor penetration and pass-through, -30% cooldown, 5% direct physical life/mana steal, +100 all stats, 125% regen, +10 all 3 elements; super rare retains previous stats. Both Harmony, native 255 indestructible sentinel (250 ordinary durability cap), Devastation 5% x3 and Peril x2 on direct physical hits (native pre-class-bonus self-cost, min 1 HP, mana shield rules), combined x6, no multiplier on splash/elemental. Native flags remain 128 slots; custom uniques excluded from native unique roll, packed recreate uses UID offset 0 super / 1 standard, full-save mapping stable. New Marine has all 15 identified super rares plus existing buckler; DEV > RARE KIT in single-player town upgrades normal firearms in existing inventory/equipped slots in place, no duplicates or replacement of enchanted items, no general cheat UI. Test results 13 portable C++ + 9 Python + 2 Java (jdk.compiler module) PASS, 102 CMake asset entries and attribution PASS. Android compile/relink/sign and handset save/tooltip/cadence/RARE KIT pending. Explicitly authorized one Android build; no recurring monitoring requested. Existing 0.9.16 release remains verified until success.


## Helys Unique WIP acceptance
15 super-rare common-mode uniques and six custom powers implemented in source. Next approved Android candidate must validate rare loot, both mode catalogs, identification/tooltip and save reload, high-rate Gatling, pass-through and Gravity overlap, resistance, leech and regeneration. Future custom cheat UI and dual wield remain planned.

## Firearm category acceptance
Independent firearm type/affix pool prepared; verify old/new save load, magic generation, inventory/repair, Bashing and speed on handset in next authorized build. Firearm-exclusive uniques and novel affixes remain a later stage; ordinary bow pool stays unchanged.

## 0.9.16 impact acceptance
Handset checks for FPS aim-aligned hit sprites across different camera heights, aiming up/down and along a single wall tile, distance and occlusion; 2D/ISO must remain tile-based. Host regression and schema 17. Next dual wield/manual wind-up, enchants/uniques, armor tiers, then remaining Two Fronts. Defer shadows until Two Fronts is complete: cheap contact shadow pass then optional dynamic geometry shadows, native 2D untouched, existing lights and sprite-only actors, no Actor Maker revival. No shadow implementation in this build.

## 0.9.15 progression acceptance
Verify level 1/2/50 base stats, old save next-level catch-up, elixir cap, VIT 49/50/99/100/199/200/250 regen, all five tier sniper/Gatling shield equip in both orders, block, save/load; dual wield remains separate. Current build-only exception: hourly check/fix until success, no duplicate running build.

## Current 0.9.15 acceptance gate
Test shared tier fire, enemy and wall audio, spin-up/decay, pause/mute/equipment transitions, rapid-fire mixing, imported impact animations, RGB model/fallback and fixed-crosshair pistol recoil across FPS/ISO/2D. Dual wield and manual wind-up controls later.

## Future rendering systems — maintainer approved 2026-12-27 (design only)

After completing current Two Fronts gameplay integration and handset acceptance gates.
These are reusable engine modules, not a feature build authorization or a
commitment to a particular release number. Priorities are provisional within
this future rendering track.

- [ ] **P1 — Procedural Beam Generator:** one data-driven, original shader/geometry
  system for all weapon tiers, spells and future effects. Editable color,
  width, intensity, length, pulse, spread, lifetime, glow, particles and impact
  profiles. First reference profile: SonoLaser green/cyan beam with a bright
  near-white turquoise core, cyan inner sheath, emerald outer glow, energetic
  particles and a procedural impact flash. No external beam art required.
  Anchor to muzzle and authoritative hit point; stop at walls/valid impact,
  and preserve native cadence, damage, mana and hitscan in every view.
- [ ] **P1 — Dynamic Lighting:** shared world-space light registry feeding Vulkan
  Direct from native light positions/radii where available, plus original
  procedural emitters (torch, moving projectile, beam, muzzle and impact).
  Editable RGB, intensity, range, falloff, lifetime and shadow eligibility.
  Keep a bounded visible-light budget and stable legacy indexed lighting.
- [ ] **P2 — Dynamic 3D Shadows:** real geometry-aware shadow mapping, not baked
  sprite darkness or a fixed ground decal. Moving lights and casters produce
  moving shadows on terrain, walls and props. Start with one bounded light,
  then evaluate directional cascades and point-light shadows as warranted.
  Sprite-only actors remain the visible presentation; use generic untextured
  hidden capsule/primitive or authorized authored shadow-only proxies if
  validated. Do not reactivate Actor Maker/relief/warp, replace actors, or
  alter collision, AI, gameplay caches or native animation.
- [ ] **P2 — Adaptive Geometry / Texture / Shadow LOD:** screen-space size and
  distance-based mesh tiers (full, simplified, coarse, optional original or
  authorized billboard), mipmaps/texture filtering, shadow resolution and
  update-rate tiers. Use hysteresis, stable anchors and bounded transitions.
  LOD affects presentation only, never hitboxes, navigation or gameplay.
- [ ] **P2 — Visibility Culling:** frustum and conservative occlusion culling
  with shared scene ownership; retain correct depth, transparency, shadow
  casters and native visibility rules. Avoid per-frame rebuilds/uploads.
- [ ] **P3 — Animation / Light LOD:** reduce distant presentation update rates
  and simplify low-impact lights without changing native simulation or
  gameplay timing. Add per-device adaptive budgets and manual overrides.
- [ ] **Continuous — QA / diagnostics:** original generic test fixtures for
  beam clipping, impact, color, moving-light/shadow alignment, caster/proxy
  placement, LOD transitions, culling correctness and fallback. Extend automatic
  REPORT/Live Bench with active lights, shadow maps/casters/proxies, LOD counts,
  culled objects, draw calls, frame time, resource budgets and fallback reasons.
  Benchmark representative Android and Windows hardware; distinguish host
  contracts, compile/sign verification and physical device evidence.

Shared requirements: native Vulkan Direct, bounded CPU/reference fallback
(simplified effects where necessary, no false full-parity claims), one scene
for FPS and ISO 3D, legacy ISO 2D reference preserved, configurable quality
(Off/Low/Medium/High/Auto as feasible), stable saves and no unnecessary external
dependencies. Keep core modules independent of any specific game/weapon asset.
Introduce and validate incrementally; no version bump, source implementation,
CI dispatch or new APK solely for this planning entry.

## Future Psionic Marine talents (design only)
Dual pistols at STR 50; dual snipers at STR 100 + DEX 100; dual Gatlings at STR 200 + MAG 200. Two independent weapon slots, damage, reload/cadence, item-specific Swiftness and Gatling spin state. Dual pistols use separate fire controls; dual snipers use one shared trigger with independent readiness and no forced alternation. Dual Gatlings use shared fire (both concurrently) and a separate manual wind-up button. Planned FPS pistol model recoil (upward kick/recovery) and original rotor-synchronized procedural audio. Feasibility and save/equipment/input testing after basic weapon handset QA; see TWO_FRONTS.md. No build authorized for this stage yet.

## Current 0.9.12 test gate

NEW Marine test save, verify all 15 fit/equip/drop/reload; every tier compared in 2D/ISO/FPS, airborne shots, obstruction, crosshair aiming, zoom and held release, Gatling spin-up and decay, mana/damage/regeneration, REPORT. Armor tiers, flight, unique/enchanted bow affixes, sounds and special effects remain deferred.


## Current gate — 0.9.11
One authorized Android candidate for MK1 2x scale, original standard SonoLaser
pistol/sniper/Gatling and inventory/native fire, passive diagnostics schema 13.
Handset gate: size, equip/swap/drop/pickup, all modes, hold cadence/mana, LOS,
damage and save/reload. Then bow-compatible enchanted weapons and uniques;
new armor and special effects remain deferred. Actor Maker is still off.

## Current priority — maintainer decision 2026-12-26

Maintainer decision: **sprite-only actors**. Actor Maker / Actor Lab, visual
relief, warp and generation are disabled; implementation is retained dormant.
Do not implement visible reconstructed actors, full-model animation or
automatic gameplay generation. Native sprite animation and Live Bench remain.
Live shadows do not yet exist. Once a shared live-shadow pass is implemented,
evaluate a simple untextured, non-visible proxy (generic capsule/primitive or
authorized authored geometry) for casting shadows only. It must not replace
sprites, change collision or AI, or write gameplay cache. Test shadow alignment,
motion, resource budget and diagnostic reports before enabling it.
Two Fronts integration is active. 0.9.10 is the one authorized movement-only
Android test build: grouped class picker, original unarmed Marine sprites,
automatic movement diagnostics. Next build only after class, inventory,
weapons and actual shooting are integrated. See TWO_FRONTS.md.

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


## Historical 0.9 actor presentation plan — superseded; do not resume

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

### Historical Actor Workshop experiments (disabled)

- [x] 0.9.5 A: generic normalized sculpt operations, bounded deterministic field, undo/redo and recipe round-trip tests.
- [x] 0.9.5 B implementation: Android detached workshop tools, local save/load and editable synthetic fixture.
- [ ] 0.9.5 B validation: compile/sign, handset edits/replay and exit restoration. Windows controls and generic author input remain pending.
- [ ] C: shared replay in runtime, async validated cache and fallback.
- [ ] D: benchmark-based 32/64/128/256 quality tiers (subject to resource ceilings), independent mesh LOD and manual override.

- [ ] Record and replay deterministic carving/refinement recipes; save generated models locally and distribute reviewed recipes only.
- [ ] First-encounter asynchronous generation, persistent versioned cache, native sprite fallback, targeted invalidation and resource limits.
- [ ] Validate replay, provenance, texture projection and later rig/animation mapping; see DEVELOPMENT.md for the full contract.

## 0.10 — Vertical Movement (priority to be confirmed)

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


### Historical Live Bench gate (superseded by current priority)

Maintainer clarification for 0.9.8: Actor Lab / Blank Canvas must be usable as
a live test bench, including a real spawn catalog, real-time native
animation/AI, free camera, actor-only freeze/step/resume, and automatic
performance/phase evidence. Candidate uses the existing isolated native QA
runtime, current-level loaded types, and a presentation-only grid. Full
cross-level catalog, flat simulation arena, and generic custom asset animation
playback remain follow-up work. Do not treat static authoring/import results or
successful signing as live Actor acceptance. No Two Fronts integration yet.
