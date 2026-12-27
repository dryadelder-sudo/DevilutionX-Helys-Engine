# Development and release workflow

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

[Run #17](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52152820874), job 161267483318: the materialization step failed with `ValueError: Prepared tree mismatch`. The workflow still checked out 0.9.19 source `31134673ca95b6ceacbc966645b8b6de31e1faa3`, while the manifest correctly pinned `4ba8a81d52df9dc96640c352087b10c37b67ef72` (1876 files, unchanged digest). No C++/Android compile, relink, sign, or APK occurred. Corrected workflow reads the single full SHA from `ci/android/manifest.json` using `ci/android/source_pin.py`; passes that exact SHA to checkout, verifies checked-out HEAD, and supplies it to the recipient-kit generator. Three regression tests reject invalid pins and check workflow consistency. Added existing Resonance host tests and all four new item tables to CI package verification. No gameplay or source-overlay changes; retain version 0.9.20/versionCode 29 because no installable artifact was produced. Permanent signing certificate and guarded owner workflow unchanged. Maintainer confirmed every authorized signed build should publish the regular GitHub Actions public install artifact after relink, not a separate release promotion. Corrected candidate still needs native compile/sign and real device verification. Prior checkpoint remains preserved.

Source `4ba8a81d52df9dc96640c352087b10c37b67ef72`, tree `868131edccc15a28694ca0e02fb37eecec98b220`, versionCode 29, manifest `32810962faf2bc13004d4d3b46752c8bdc44d4421ba5e12b5278210927099353` (1876 files). Maintainer authorized exactly one build. This supersedes historical design-only/no-dispatch statements about 0.9.20 below. Previous 0.9.19 (#16) handset verified; no polling or extra builds.

- Firearm steal from final eligible direct physical damage including overkill and enchant multipliers, cost/Peril before credit, actual per-hand pool caps; diagnostic schema 23 records resolved/target loss, nominal Peril, actual net self HP/MP cost, and requested/awarded HP/MP. Native melee 3%/5% is also amplified when wearing Resonance.
- New Marine starts with normal pistol and Buckler (normal non-equipment start state retained); existing inventories unchanged. DEV > Itemy in single-player town grants selected real, identified Helys unique to available inventory space, without equipping or deleting anything. 42 registered entries (30 guns, six Horizon variants, five defense, one ring). Menu labels rarity, horizon tier; firearm names distinguish them. Detailed class restriction labels and inventory-clear button are not implemented.
- Resonance Rare base mapping 20018, unique 21036, cursor 245, original approved PNG imported into CLX. One usable equipped ring gives +50% numeric equipment affix magnitude, two +100% additive from original item fields; not raw base damage/armor or recursive amplification. Protect equipped durability against normal wear/weapon decay without changing current/base durability; binary flags remain binary. Existing 5% pooled rare roll includes Resonance, equal share among eligible entries (not 5% per item); existing 0.01% Godlike pool. Native caps, spell/status behavior and some hard-coded native effects remain; full every-effect audit, effective tooltip values and device equip/save verification still pending. No new multiplayer behavior.
- Registered Ion Bastion, Gravity Bastion, Eternal Bastion and Guardian/Absolute Aegis using established original packaged inventory sprites, base mappings 20019–20023, unique 21037–21041. Initial medium armor AC 30–40 and heavy AC 50–70, zero requirements (implementation choices); equipment bonuses/defensive profiles, absorption, reduction, ignore, reflection, regen, adaptive defense, emergency restoration/death denial, knockback/attribute-loss protection wired. Emergency timer/adaptive state session-local; no flight; native stat caps remain. Individual loot odds depend on pool size. Eight independent procedural back-thruster views and conservative cyan neutral-metal palette mapping on worn Eternal Bastion for native non-Marine classes, preserving existing actor sprites and Marine art. These are approximate attachments, not new full character sheets or a per-frame metal mask; device visibility/order and palette fidelity pending. True world RGBA transparency remains deferred.
- Host checks: 18 portable C++ contracts (incl. missile tokenizer with Source/data/parser.cpp), nine Python catalog, seven CI Python, two Java, 201 Two Fronts CMake assets, notice verification. No local full native/Android build, shader toolchain or handset verification; unrelated GoogleTest suites unavailable. Next: verify restricted checkpoint, dispatch exactly one signed ARM64 CI run, send link without polling. Device QA on all class/loadout combinations, rings, armor, equip/unequip, death denial, save/reload and damage/steal diagnostic. Native compile/relink/sign and install evidence pending.


## 0.9.19 — authorized corrective Android candidate (2026-12-27)

Source `31134673ca95b6ceacbc966645b8b6de31e1faa3`, tree `bf3da5c7bbe793dae7e878e15280a497bfafd340`, manifest `f2f403ad75ffa4f150fa18fb19306bf160bd7860343a3c436d7b9aadc8067fe1` (1862 files), versionCode 28. Maintainer explicitly authorized one new build; previous 0.9.18 [Actions #15](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52118143565) completed build/relink/sign successfully and handset feedback reported red equipment, unreadable shield and possible leech issue. This supersedes design-only/no-dispatch statements below. No automatic polling or subsequent dispatch authorized.

Implemented: Vulkan Direct FPS foreground was sending packed RGB to the palette-index subpass (observed shader code, red-channel interpreted as index and alpha discarded). Move foreground quads/triangles into resolved RGBA subpass, premultiplied alpha, preserve viewport clip and touch order. Original Horizon field PNG decoded directly; cyan ordinary/Guardian, gold Event through energy mask, unchanged metal, shader-independent material transform and adjusted FPS enlarge. 16 native indexed direction/state projections derived reproducibly from original CLX (not hand-drawn views; projected width/mirror and dither holes for approximate transparent coverage), shared across tiers and rarity, gold palette approximation, direction-dependent 2D and world anchor. Rear draw behind player in 2D; world facing offsets approximate, not frame-accurate attachment. Paletted world/CPU path cannot retain true RGB alpha; true per-pixel RGBA depth-aware ISO/world materials remain next milestone. Direct overlay after native UI resolve can cover within-viewport native overlays; modal/FPS viewport and touch clipping retained, device verify. Left dual weapon screen geometry mirrored with common projection, independently timed pistol recoil. No new per-hand muzzle effects or control bindings.

Firearm leech: measure actual target HP loss after eligible final physical damage (incl. Peril/Devastation modifiers), cap overkill, apply after shot mana cost and native Peril self-cost, keep eligible nonweapon affixes but exclude other firearm's leech affix, per-hand fixed-point requested/awarded, resolved/loss/peril counters in diagnostic schema 22. Original native elemental/splash exclusion and all prior Godlike/class/Barbarian restrictions preserved. This instrumentation distinguishes actual award from regeneration and mana-shield/self-cost; handset symptom root cause not fully proven. No new game data or protected art imported.

Host results: 17 portable C++ tests including material/leech arithmetic and mirror; 7 CI Python + 6 catalog checks; 2 Java tests via jdk.compiler module; 197 CMake asset entries; notices and independently re-materialized exact manifest PASS. Full native/Android shader compile, relink/sign, package and handset test pending CI. No local glslang or Android toolchain. Next: verify owner-only Drive source checkpoint, then exactly one owner-dispatched build, share run URL without polling. Device QA: inspect both hands and shader RGB/alpha with landmark visible, compare 2D/ISO indexed approximations, audit Helys Leech totals versus HP/mana.

Deferred (following version): full depth-aware RGBA world renderer, per-frame forearm anchors/perspective fidelity, individual muzzle FX and Godlike T3 body armor item/equip-linked cyan/blue metal transform with independent 8-direction back thrusters for Warrior, Rogue, Sorcerer, Monk, Bard, Barbarian and future classes (see existing roadmap). No original game data or recreated proprietary sprites in distributable assets; generic procedural material/attachment system for authorized supplied assets only. Preserve existing Marine MK3 design, animations, native save and class rules. No flight in cosmetic stage.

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


## Helys unique contract (post-0.9.16)
`two_fronts_unique.tsv` common asset with six appended power types, IDs 21000–21014 and matching `TF_UNIQUE_n` base keys; never reorder. Explicit rare loot branch only; native random unique selection excludes firearms. Pack recreation by base+CF_UNIQUE, full load mapping validation. Do not expand 128 saved unique flags. Portable `test/two_fronts_helys_unique_test.cpp` checks catalog capacity/order, unbiased rare sampler, sub-tick paid cadence, regen and penetration ray/tile/corner. Diagnostic schema 19. Native runtime including actual input cadence, tooltip width and old/new saves still pending. Before release, include exact bytes of new TSV in CI APK catalog check alongside existing weapon TSV; CI remains unchanged until approved next pin.

## Firearm affix contract (post-0.9.16)
Append ItemType values; do not reorder legacy enums or mapping IDs. Explicit Firearm affix bit 1<<6 in base and HF prefix/suffix tables; preserve other eligibility flags. Run `python test/two_fronts_firearm_affix_test.py` in prepared cwd as well as native/portable tests. Keep saved firearm magic names/powers, normalize legacy saved type using catalog. Test old and new save roundtrip and name/power matching on Android; no claim of backward APK compatibility. 255 remains indestructible; new firearm base 84, positive durability affixes capped at 250 with original percentage formula (`FirearmDurabilityBonus`) and unchanged existing saved durability/wear. Test 26, 51, 75, 100, 101, 200 percent and cap/sentinel in the portable Sono registry test. Speed and damage modifiers evaluated on accepted hitscan shot; direct elemental resistance and leech after shot cost; standard physical Gravity splash only.

## Post-0.9.16 WIP Gravity / model / durability contract
`GravityWallCenter` selects near-side reachable wall blast origin; `VisitGravityReachableFootprint` defines both damage and visual tile selection. Snapshot eligible victims/objects pre-break, never duplicate direct and splash damage; immune/golem/waking gargoyle protection unchanged. Central precise FPS hit marker preserved; neighbor sprite world centers have same bounded height. Each physical burst has at most nine cosmetic requests; native capacity does not gate damage. Schema 18 reports gravity_bursts, gravity_cells, gravity_visuals, gravity_visual_drops, wear, broken. Native 255 indestructible sentinel preserved; new 200 durability and family-specific accepted-shot wear frequencies normalize expected wear by cadence. Sniper HWM repair script is deterministic against reviewed pre-repair blob; retain CC BY credit and original source. Host tests validate footprint/LOS, geometry/raster gap, table/durability/cadence and schema; Android/handset tests separate.

## Standard firearm tier balance contract (post-0.9.16 WIP)
Keep `overlay/Source/two_fronts/sono_laser.hpp` and `overlay/assets/txtdata/items/two_fronts_sono.tsv` synchronized. The portable `two_fronts_sono_laser_test` reads the actual TSV from prepared-engine cwd and checks all 15 full names and damage ranges against the registry and approved tier bounds. Do not reorder IDs (Laser first historically); sniper damage is 4×(pistol max−1). Short family labels remain intentionally compact. Re-pin/version only on authorized release build.

## 0.9.16 cosmetic hitscan position contract
TraceRayImpact returns native classification plus entry/exit depths and entry normal, while TraceTileImpact remains unchanged. PreciseImpactPosition is presentation only, fixed-point encoded into TF-only missile scratch vars with marker; centered billboard uses existing FPS projection and shared GPU/CPU scene. ISO and native 2D retain the original tile animation. Depth biased 0.035 world units toward firing camera; actor center-plane is approximate. Test ray position/height/negative pitch, corner and range, encode precision and centered sprite base with two_fronts_firearm_trace_test. Schema 17 counts precise/wall/tile/fallback and collected effects. Do not equate collection with actual visible pixels.

## Two Fronts asset packaging regression (2026-12-27)
When adding original assets under assets/two_fronts, also maintain explicit CMake/Assets.cmake entries. Run python3 ci/android/check_asset_inventory.py <prepared-engine> before native Android compile and python3 -m unittest discover -s ci/android -p 'test_*.py'; exact APK byte checks remain mandatory. Build #11 caught missing impact0.clx; regression rejects omitted, stale and duplicate entries.

## 0.9.14 foreground model and hit contract
Run the existing native/portable checks and `two_fronts_weapon_model_test` from the exact prepared root. The test reads all three shipped HWM1 assets, validates bounds/role/count/rotor pivot, projects and software-rasterizes visible faces, and rejects malformed records. `two_fronts_firearm_trace_test` now tests first object/wall/monster priority, camera DDA, corner/range and unique 3×3 offsets. HWM1 is decoded with a bounded nonfatal asset loader; fall back to the existing hand sprite if invalid/missing. The packer lives in `overlay/tools/pack_two_fronts_viewmodel.py`; keep private Blender source and authorized CC BY credits. This is a foreground geometry layer, not actor replacement. CI verifies asset bytes and permanent package/signing identity. No change to native table format.

## 0.9.13 native missile TSV regression
From the prepared tree, before Android build:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource test/two_fronts_missile_table_test.cpp Source/data/parser.cpp -o /tmp/helys_missile_table_test
/tmp/helys_missile_table_test
```
The regression uses the real native tokenizer over base and Hellfire missile/sprite tables. Empty final fields require their tabs; never use unrestricted `strip()`/`rstrip()` on TSV records. Original 0.9.12 base row 69 and HF row 109 both fail independently, fixed 0.9.13 passes. CI also checks packaged base missile TSV byte equality. Do not bypass the loader's fatal error. Host regression is not proof of device launch. Confirmed startup/game-entry blockers allow exactly one corrected build without additional approval, per AGENTS.md; no polling.

## 0.9.11 regression and native firearm contract
Run the prior 8 standalone C++ test binaries plus two_fronts_mk1_scale_test
and two_fronts_firearm_trace_test (C++17 -Wall -Wextra -Werror). Use current
manifest and CI workflow. Verify new item data, explicit assets, immutable
mapping IDs 20000–20002, custom cursor/floor indices and original CLX files.
Report schema 13 adds SONO and MARINE_SCALE/MARINE_VISUAL counters;
they are not handset fire proof. Validate save/load via fresh test Marine.
Do not treat CPU contracts as full Android compile or physical acceptance.

## Current actor contract — 2026-12-26

Sprite-only presentation; retain native actor gameplay and Live Bench. Actor
Maker is dormant; the old recipe/relief and warp plans below are historical.
Do not turn them back on to implement shadows. A future shadow-only pass will
consume simple generic/authorized proxy geometry independently of the visible
sprite pipeline. Future diagnostics must record shadow proxy count, fallback,
generation/cache timing and renderer cost. No live-shadow implementation yet.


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
2. Refresh `ci/android/manifest.json` in Helys for that exact public
   commit: hash every materialized base, overlay and notice file, check the
   prepared file count and compute the deterministic sorted path/SHA-256 map
   digest (compact canonical JSON). Update every pinned source reference in
   CI consistently; reject mismatches.
3. In the Helys-native, owner-dispatched release CI, checkout the pinned public commit, validate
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

### CI migration: Helys only

The active workflow lives on Helys `main`; the former private release CI is historical and must remain disabled/untouched. Use the source pin and baseline SHA in `ci/android/manifest.json`, materialize from the already published 0.8 matching source archive, and verify exact prepared digest before build. The independent LGPL offline relink is mandatory and runs before the final protected signing step. The previous separate-job structure has been superseded by the one-job maintainer decision in BUILD.md. No credentials in the build/relink steps, no PR/push signing triggers, no checkout of legacy CI, and no disclosure of signing material. The maintainer subsequently approved public direct delivery of the one production-signed APK after build, LGPL relink and package checks; see BUILD.md. Tagged stable release promotion still requires acceptance.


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


### Sole APK delivery contract (2026-12-26)

Use the INSTALL-APK artifact only, after verified LGPL relink and permanent
signing. CI source/kit/intermediate is explicitly non-installable; stage a
genuinely unsigned package with `ci/android/apk_package.py`, assert exact
non-signature payload bytes, then align before signing. Verify final alignment,
permanent certificate, signature and Android metadata; no GPG envelope or
debug-signed candidate in downloadable APK outputs. Keep prior versions and
data intact. Public direct archive is approved by the maintainer, while
device acceptance remains a separate gate. See BUILD.md for three artifacts,
regression tests and error escalation.


### Single-run / single-job contract (2026-12-26)

Maintainer explicitly requested one Actions job covering the original build,
independent recipient-kit relink and signature. Keep the final APK local
through the relink and signature checks, and publish only the final
INSTALL-APK. Relink is a clean archive-based build with isolated Gradle home,
native dependency source and no build-cache reuse; it does not replace the
original APK. Same protected runner, secrets only on the final signing step.
Corrected workflow awaits explicit dispatch; previous run 51919663458 was
stopped by the maintainer. See BUILD.md.


### Movement acceptance 0.9.10

Select New Hero > Diablo/Hellfire/Helys. Use Hellfire mode for its three
classes, including hidden Bard and Barbarian. Helys is full non-vanilla
single player. Test class chooser back navigation and creation of a fresh
Marine (empty loadout intentionally). Compare Warrior and Marine using touch
eight directions, idle/walk, pause and resume, wall collisions, view switch,
save/reload. Repeat in 2D/ISO3D/FPS. Use existing automatic REPORT export.
Schema 12 MOVEMENT totals survive bounded event rollover; progress, path,
input, animation changes, inactive and suspected stall counters split per
class and view. MOVE events include input/capture, action/animation and
position; FPS pos100 is centitiles. A stall may be a wall; do not call it a
bug without open-space evidence. Samples are observational (100 ms cadence,
1 s events), not per-device exhaustive input traces. No new movement
algorithm, no device acceptance claim. Do not perform further CI builds
until the next integrated class/inventory/combat milestone is authorized.

## 0.9.12 arsenal contract

See PROJECT_STATE.md for the pinned source, original sprite import, separate native missile data in both Diablo/Hellfire, stable inventory IDs, crosshair and spin-up implementation, test evidence and remaining handset QA.
