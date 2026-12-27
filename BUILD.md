# DevX - Helys Engine 0.8 (Build #8 public WIP pre-release)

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

## WIP asset packaging — distinct Marine suits

The next authorized build must package explicit CMake entries for mk1/mk2/mk3 motion (188 Two Fronts assets total); run `python3 ci/android/check_asset_inventory.py <prepared-engine>`. The release manifest remains pinned to 0.9.17 until the maintainer authorizes a new build. No dispatch for this WIP.

## 0.9.17 — two Helys unique series and test kit

0.9.17 candidate, source 1a3d7abf36024df2b3fb6b65e514ae5a33bd1781, 1752 files, prepared SHA256 1d661bf2b400ad9c7b87cc7001932e4aedd16bf6d52182fba6226cdcb812192b, versionCode 26. 15 standard Helys uniques (mapping 21015–21029, exactly 500/10000 eligible ordinary Marine SP kills), 15 super rare (existing 21000–21014, 1/10000), common roll disjoint; no HF lock. Standard +100%/+30 damage, +50 hit with full armor penetration and pass-through, -30% cooldown, 5% direct physical life/mana steal, +100 all stats, 125% regen, +10 all 3 elements; super rare retains previous stats. Both Harmony, native 255 indestructible sentinel (250 ordinary durability cap), Devastation 5% x3 and Peril x2 on direct physical hits (native pre-class-bonus self-cost, min 1 HP, mana shield rules), combined x6, no multiplier on splash/elemental. Native flags remain 128 slots; custom uniques excluded from native unique roll, packed recreate uses UID offset 0 super / 1 standard, full-save mapping stable. New Marine has all 15 identified super rares plus existing buckler; DEV > RARE KIT in single-player town upgrades normal firearms in existing inventory/equipped slots in place, no duplicates or replacement of enchanted items, no general cheat UI. Test results 13 portable C++ + 9 Python + 2 Java (jdk.compiler module) PASS, 102 CMake asset entries and attribution PASS. Android compile/relink/sign and handset save/tooltip/cadence/RARE KIT pending. Explicitly authorized one Android build; no recurring monitoring requested. Existing 0.9.16 release remains verified until success.


## Next authorized build — Helys Unique WIP
Add `txtdata/items/two_fronts_unique.tsv` to exact packaged catalog byte-equality checks, alongside `two_fronts_sono.tsv`; new common asset is already listed in source CMake/Assets.cmake. Run unique portable regression and validate both Diablo/HF runtime catalogs and save roundtrip. Do not modify the existing versioned 0.9.16 workflow/pin until maintainer explicitly authorizes next test build.

## 0.9.16 FPS impact alignment test
VersionName 0.9.16 / versionCode 25, same permanent application/signing identity. No asset or packaging changes. Host ray/sprite center tests and schema 17 counters; one authorized Android dispatch with hourly confirmed-error correction exception (AGENTS.md). Exact CI manifest, independent recipient-kit relink and permanent key unchanged.

## 0.9.15 packaging-only correction (2026-12-27)
Build #11 passed compile, failed APK asset integrity: CMake explicit list omitted 37 original combat effect/audio files. Corrected source list and added an early exact 102-file Two Fronts inventory regression, leaving final APK byte checks intact. Use same versionCode 24, permanent identity and one-job relink/sign; no release was signed in #11.

## 0.9.15 build-specific monitoring exception
Maintainer authorized the combined audio/progression/shield candidate and hourly checks until success. Only on a confirmed build failure correct the actual cause, test and re-pin with a verified owner-only backup, then dispatch once. Stop on success or signing/access blocker; retain permanent signer; no repeated builds of stale inputs.

## 0.9.15 combat audio checkpoint
VersionName 0.9.15 / versionCode 24; permanent application/signing identity unchanged. CI validates exact asset bytes including 30 WAVs and impact CLX. One maintainer-authorized build, independent LGPL relink and signing, no polling.

## 0.9.14 Android weapon models and hitscan test
VersionName 0.9.14 / versionCode 23; same package ID and permanent signing key. One maintainer-authorized workflow dispatch. Includes portable HWM/ray checks and byte-for-byte packaged model/credit asset verification. Compile, independently relink, sign, verify; no polling. No public promotion before gates.

## 0.9.13 startup hotfix Android test
VersionName 0.9.13 / versionCode 22, same permanent application/signing identity.
One owner-dispatched job only, using the exact reviewed source/manifest. Native
missile TSV regression (both base/HF) runs before compile; APK base missile TSV
bytes must match prepared source. Permanent signer and independent LGPL relink
unchanged. Confirmed game-entry blocker: one corrected build is authorized after
fix and checks per AGENTS.md. Do not poll after dispatch.

## 0.9.11 authorized Android test
VersionName 0.9.11, versionCode 20; same org.helys.engine package and permanent
certificate. Exactly one owner-dispatched main workflow job Build + LGPL
Relink + Sign with pinned source and manifest. CI verifies the new TSV along
with original art and 10 portable C++ contracts. No intermediate APK or
automatic rerun. Do not monitor; send run link only after dispatch.

This repository publishes source modifications and the [signed Android ARM64 0.8 WIP pre-release](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/releases/tag/v0.8). The exact compiled source, independent LGPL relink kit and checksum files are attached.
The public overlay includes the attributed CC BY-NC 4.0 clay geometry catalog,
but no proprietary game data or private signing keys.

## Prepare

1. Obtain the original Plops first-person 0.3.2 source archive from
   [the upstream project](https://forge.plops.io/t/diablo-first-person-devilutionx-mod-for-windows).
   The expected SHA-256 is
   `9cae7ba13a467371235a8d3563dd41db27cfc8f0c3424016dcddbc5c39d80857`.
2. Run `python3 prepare.py path/to/Diablo-First-Person-Source-0.3.2.zip engine`.
   The script checks the archive and applies the overlay to a fresh directory.
3. Install JDK 17, Android SDK 35, build tools 35.0.0, NDK 29.0.14206865,
   CMake 3.31.0, gettext and glslang tools. Set Android SDK environment variables.

## Local Android build

```sh
cd engine
bash android-project/gradlew -p android-project :app:assembleRelease
```

The public application ID is `org.helys.engine`, versionName is `0.8`,
and versionCode is `8`. Production builds use the permanent release certificate
in [signing/DevX-Helys-Engine-public-signing-cert.pem](signing/DevX-Helys-Engine-public-signing-cert.pem).
Every public release **must reuse the exact same permanent signing key from
0.1 (Build #1)**, retain application ID `org.helys.engine`, and increment
versionCode. Expected DER certificate SHA-256:
`ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a`.
Verify the key certificate before signing and the signed APK certificate after
signing; stop on mismatch or missing key. Never generate a replacement or use
a debug/preview key for updates. Preserve the private key in restricted
maintainer storage; only its public certificate and fingerprint are committed.
See [AGENTS.md](AGENTS.md) and [DEVELOPMENT.md](DEVELOPMENT.md) for the mandatory
release and recovery process. The first public installation is separate from
private preview installations. Local Gradle builds use a debug key unless
separately signed; they cannot update a production-signed installation.

## Local tests

From the prepared engine directory, compile the portable contract tests with
a C++17 compiler (assertions enabled):

```sh
for t in first_person_world_core_test first_person_scene_test first_person_world_probe_test; do
  c++ -std=c++17 -O2 -ISource "test/$t.cpp" -o "/tmp/$t" && "/tmp/$t" || exit 1
done
```

The supplied ARC1 catalog is installed by prepare.py at
`android-project/app/src/main/static-assets/architecture/local-models.arc` and
packaged through the Android static-assets source set. It contains 14 meshes
and 31,020 triangles; the accompanying attribution and license must remain.
SHA-256: `3d419eb0ed8165bb4614fddb25afe8790395de1794d977d1f955534f87a57113`.
Fallback geometry remains available when no valid catalog is supplied.

Before binary redistribution, collect and verify notices and matching source,
including static LGPL library relink materials. See REDISTRIBUTION.md in the prepared tree.

## Build status

Build #1 (0.1) has passed Android ARM64 compilation and signed-package checks.
The exact built source is pinned at [`build-1`](../../tree/build-1), commit
`7443054e826a749215983b3ccfc94641b211d40a`.
Initial Android device diagnostics received; a public binary is not yet published.
Independent LGPL recipient-kit rebuild/relink verification passed.

Build #2 (0.2): Android ARM64 build, permanent signing identity and matched
source/package verification passed for source commit
`5fbe017644a1d7d0d9ae48fccfde49f42a0eadee`. Independent LGPL relink passed. Initial handset diagnostics received;
collision/prop ownership, catalog consistency and full device acceptance remain open. See [PROJECT_STATE.md](PROJECT_STATE.md)
for exact run/artifact identifiers and acceptance status.

## Development and export locations

The public release line is the primary development target. Personal experiments
remain in a separate private project and must not enter the public distribution.

In 0.2, Android 10+ diagnostic TXT/ZIP and world-editor
exports use `Download/DevX-Helys-Engine/`; screenshots use
`Pictures/DevX-Helys-Engine/`. Debug builds use a separate
`DevX-Helys-Engine-Dev` folder. On older Android, exports use the system file
picker or app-specific storage as appropriate. Existing exports remain where
they were saved. The production package ID, save/config storage and signing
identity are unchanged. The shipped 0.1 APK still uses the old export folder.

Host-side export identity check (from the public repository root, JDK 17+):

```sh
test_out="$(mktemp -d)"
javac -d "$test_out" \
  overlay/android-project/app/src/main/java/org/diasurgical/devilutionx/ExportIdentity.java \
  tests/ExportIdentityTest.java
java -cp "$test_out" org.diasurgical.devilutionx.ExportIdentityTest
```


## 0.2 ISO 3D V1 and model collision

In 0.2/0.3 the single control cycled FPS -> ISO 3D -> legacy 2D; 0.4 separates these controls. ISO 3D uses
the existing Vulkan SceneFrame with an orthographic 2:1 ground projection
(45-degree azimuth, 30-degree elevation), native tile projection/zoom, a
visible local actor and open-top dungeon geometry. CPU or unsupported devices
retain legacy 2D. New gameplay collision is rasterized from the transformed
model faces within actor height into a shared single-player town navigation
grid. Only validated architecture-origin cells can release native solids;
objects, special cells, triggers, stairs and NPC positions retain native
rules. Blank editor camera remains detached and collision-free. Native
pathfinding is tile-based, not continuous triangle physics. Existing model
IDs and save/config storage are unchanged.

Device acceptance: check movement, selection and screen/world alignment;
place the well using CAT PROP; compare FPS and ISO geometry, move/scale/rotate,
delete, save/reload and verify navigation; test multi-view switching, dungeon
ceilings, UI panels, CPU fallback, and Android update installation. Exact
occlusion handling and elevated-surface GPU picking remain follow-up work.


## 0.3 generated scene ownership

Android reads the built-in ARC1 catalog directly from the APK AssetManager,
validates byte count, fingerprint and 14-model count, and logs
`ARCH BUILTIN` with origin and validation result. It does not delete or
rewrite legacy external files; the built-in catalog cannot be shadowed by
generic game asset overrides. Desktop asset lookup also validates the same
built-in bytes. Existing placements retain the same model IDs.

Generated town navigation releases source cells for all successfully generated
models, including suppressed/moved instances. Visible mesh surfaces within
actor height contribute tile occupancy. Transformed authored model envelopes
suppress intersecting procedural scenery, clip native fallback contributors
inside the footprint, and release residual native solidity not backed by a
visible native fallback. Native fallback collision remains where native art is
still visible; protected objects, unknown specials, actors, trigger/stair
cells and void/bounds retain native authority. Legacy 2D reference remains
native. FPS and ISO share the generated occupancy grid; the FPS camera still
moves continuously, but its collision sampling is tile-based, not precise
continuous mesh physics. Rebuild ownership when the model editor changes,
including movement, deletion, rotation, scaling and map preview refresh.
Blank Canvas is detached and bounds-only. Inspect `ARCH SCENE COLLISION`
counts and validate restoration when an overlapping building is moved away.

Host regression tests cover footprint intersection, open interior versus
wall occupancy, foliage, vertical separation and stale catalog bytes. CI
and handset validation remain separate. Test 0.3 updating 0.2 without
uninstall, 14 catalog entries/well, residual collision, overlapping rocks
and trees, native 2D fallback, FPS/ISO movement, editor transforms and
persistence.


## 0.4 collision, view controls and editor safe area

Build #3 passed the signed ARM64 and independent LGPL relink gates; initial
device evidence and exact IDs are in PROJECT_STATE.md. In 0.4 authored model
faces within actor height additionally rasterize their projected surface into
all intersected navigation tiles, closing thin-wall gaps between tile centers.
Generic procedural props retain their previous radius-based sampling. Preserve
native protected interactions and sufficiently wide openings. This remains
tile navigation, not continuous triangle collision.

The compact menu has independent camera (FPS/ISO 3D or remembered selection
while in 2D) and mode (GO 2D / GO 3D) controls. On direct desktop builds,
F10 selects perspective and F11 toggles legacy reference; separate controller
actions are available. An unsupported ISO path retains native fallback;
GPU/CPU remains an independent control.

On Android the World Editor uses horizontal display-cutout insets in logical
UI coordinates for drawing and hit testing, without reducing the main Vulkan
surface. Test in both landscape orientations and inspect ARCH EDITOR SAFE.

## 0.5 facing, doorway geometry and local models

The public release version remains on the original package identity and
signing key. The 0.5 build adds a continuous facing-to-eight-directions
conversion and transfers facing at FPS/ISO switches. Actor-height projected
geometry keeps solid wall edges while checking the actual free-motion
circle and ISO center-to-center movement rather than blocking a whole
supercover tile. The prior coarse occupancy overlay remains diagnostic.
Pepin's doorway and other handset paths require physical acceptance.

The custom GLB parser is dependency-free except for the existing SDL PNG
decoder and uses fixed catalog slots and private copies. Android uses the
system document picker; Windows-DIRECT adds F12 editor access and resolves
the actual Documents folder. See [MODEL_IMPORT.md](MODEL_IMPORT.md).
Android CI passed the same three C++ tests and existing Java export test;
the world-probe test now covers GLB parsing, invalid inputs, yaw wrap and
doorway/wall passage. Java/native package compilation, signed ARM64 package verification and independent LGPL relink passed. Windows desktop compilation and physical Android acceptance remain separate pending gates. See PROJECT_STATE.md for the exact build source, run and artifact identities.

## 0.6 surface authoring

The same host world-probe test now covers original water/bridge navigation,
water height and bank geometry, cache invalidation and bounded metadata IO.
The permanent Android signing identity, application ID and existing saves are
unchanged. 0.6 Android CI, package verification and independent LGPL relink passed. Exact source and release SHA-256 sums are recorded in PROJECT_STATE.md. Physical Android testing and Windows build/runtime remain pending.

## Helys attribution (0.7 candidate)

The source tree contains `HELYS-NOTICE.txt` and its matching Windows
`Packaging/resources/LICENSE.HELYS-NOTICE.txt`. Android packages the full
notice in `assets/engine-notices/` and the redistribution collector also
copies it to `assets/redistribution/` and the recipient kit. The in-app Show
Credits section includes Helys attribution without discarding existing authors.

Run `python3 tools/verify_helys_notice.py` in the prepared tree before building.
Verify packaged APK, exact source archive, recipient kit and any Windows ZIP
with the documented options before delivery. The prior pinned 0.6 artifacts
do not include these later notice changes.

0.7 portable host tests passed under the CI C++ warning flags. Android package,
Java contract, notice archive verification, independent LGPL relink and physical
Android acceptance are separate gates; 0.6 remains the previous verified build.

0.8 host C++ contracts (including height easing) and Java export identity (local
JDK 21) passed. Signed Android CI uses the pinned JDK 17 workflow and permanent
signing key; independent relink remains required before public promotion.


0.8 public WIP release: Android build and independent LGPL relink succeeded, exact prepared source and kit checksums verified, permanent signing identity retained. Tag v0.8 points to the built source commit. Device acceptance and Windows runtime verification remain pending.

## 0.9.7 internal candidate
VersionName 0.9.7 / versionCode 16, same application ID and permanent signing
certificate. Existing 0.8 published release stays unchanged. CI must also
compile/run ActorWorkshopInputTest alongside ExportIdentityTest. Native
compile/sign and physical handset validation are separate from host tests.

## Helys-native CI (2026-12-26; supersedes legacy CI procedure)

Use this public repository's Actions workflow `.github/workflows/android-public.yml` from `main`, manual dispatch by the owner only. Legacy `Diablo-fps-android` is retired and remains untouched. `ci/android/manifest.json` pins the previously published baseline source ZIP at v0.8, the exact reviewed candidate overlay commit, every required baseline file SHA-256, prepared file count and canonical prepared digest. `materialize.py` was locally verified to reconstruct the exact 0.9.7 pin (1609 files). Files replaced by the overlay need not be sourced from baseline. Do not fetch or copy the legacy CI tree.

Historical three-job migration: `build` (tests, actual ARM64 compile, source/recipient kit/notices and package verification), independent `relink` (offline rebuild of modified LGPL libraries and both embedded markers), then `sign`. Superseded by the one-job procedure below. `HELYS_SIGNING_P12_B64` and `HELYS_SIGNING_PASSWORD` are environment secrets; never put values in Git or logs. The key certificate and signed APK certificate must match the permanent fingerprint above. Historical 0.9.7/first 0.9.8 runs used an encrypted internal envelope and exposed a debug-signed candidate. That confusing output is superseded by the maintainer-approved sole public installable artifact procedure below. Earlier encrypted artifacts remain unchanged.

No build, signature or relink result is inferred from creating the workflow. Verify actual run and preserve exact CI pin/Drive checkpoint.


## 0.9.8 candidate

Helys native Android workflow uses source pin `284dceb2d1fe9296316fb982a8bed44a430c2dfa`, versionCode 17,
versionName 0.9.8; permanent certificate, application ID, protected sign
environment and mandatory independent LGPL relink are unchanged.


## Android APK delivery correction — 2026-12-26

The maintainer confirms 0.9.7 is installed and 0.9.8 installation fails, and
explicitly approves the direct permanently signed APK in public Helys Actions.
The exact signed 0.9.7 (CI 51910891677, APK SHA-256
`5a74be8a888a66701cc955b1f7b3a240f07316071d6e5f42985807397643d4d8`) and
0.9.8 (CI 51916216741, APK SHA-256
`356be876eb9a1c41a02ae06f2a30e295626aab31f150cead1d9175fd48e9f210`)
both have the expected permanent v2/v3 certificate; AndroidManifest.xml
differs in exactly two bytes (version name 0.9.7 -> 0.9.8 and code 16 -> 17).
This rules out a changed certificate or package in these CI artifacts, not
a differently signed package already installed on the actual handset. The
specific PackageManager rejection is still unknown.

Keep the unchanged reviewed 0.9.8 source pin and versionCode 17 for this
packaging-only rebuild. Build locally in CI using Gradle, verify package,
notices and ARM64, strip all previous APK and JAR signatures from the staged
inter-job package, verify each non-signature entry's compression and payload,
and retain that unsigned input only on the runner; never publish it as an artifact. Independently rebuild
and relink the recipient kit before protected signing. Sign with the original
key only after zipalign (-P 16, 4), verify permanent certificate, v2 signature,
package/version, unchanged payload, and final zip alignment; never modify
the APK after signing. No new key, secret rotation, or source-code change.

Exactly three Actions artifacts on successful owner-dispatched sign run:
- `DevX-Helys-Engine-0.9.8-CI-SOURCE-KIT-NOT-INSTALLABLE` — matching source,
  recipient kit, checksums and NOT-INSTALLABLE notice. No unsigned .bin is uploaded.
- `DevX-Helys-Engine-0.9.8-LGPL-RELINK-EVIDENCE` — independent relink evidence.
- `DevX-Helys-Engine-0.9.8-INSTALL-APK` — the sole standalone permanently
  signed `DevX-Helys-Engine-0.9.8-ARM64.apk` and SHA256SUMS.txt. Extract the APK
  from GitHub Actions' normal ZIP wrapper and install without renaming or
  decryption. No debug-signed APK or .apk.gpg is published by this workflow.
  Public test artifact delivery is not tagged release promotion.

Tests: `python3 -m unittest discover -s ci/android -p 'test_*.py' -v`.
The original exact 0.9.7 and 0.9.8 signed APKs both passed local unsigned
staging and unchanged payload comparison. Actual Android signing/alignment
tools and device installation must still pass on CI/handset respectively.
If the new APK still fails, do not rotate key or uninstall: obtain the exact
PackageManager INSTALL_FAILED_* result and installed package certificate
before another build. Keep the 0.9.7 install/data intact.


### One job — maintainer correction (2026-12-26)

Maintainer stopped run 51919663458 and explicitly requests one workflow run,
one job if possible, with no separate signature job. The only job
`Build + LGPL Relink + Sign` runs owner-only from main in the protected
`helys-signing` environment. In order:
1. Materialize pinned source, run contracts, compile original ARM64 APK,
   check architecture, catalog, notices and identity, retain a genuinely
   unsigned local APK with a SHA-256 check. Upload source and matching kit
   only (no candidate APK or unsigned-package .bin).
2. Extract the exact recipient kit into a fresh `unpacked/` tree and rebuild
   modified LGPL dependencies with native offline sources and a new Gradle
   user home, no build cache and no daemon. Verify both markers and source/kit
   checksums; upload relink evidence. This relink is independent by clean
   source/dependency tree and isolated compilation caches, not a second VM.
3. Recheck the unsigned input hash and relink evidence; align, sign with the
   original key, verify payload, final alignment, signer, package and version.
   Only then upload one INSTALL-APK artifact containing the APK and checksum.
   Signing secrets are scoped to this step alone. The protected job shares
   a runner with earlier steps, so runner isolation is no longer a separate
   security boundary; maintain owner-only pinned dispatch and no secret
   exposure to build/relink steps. Do not upload debug or unsigned candidates.

Three artifacts remain, all from one job. No game-source change or versionCode
increment for this packaging-only revision. Keep 0.9.7 installed; the phone
test is pending. Do not dispatch automatically; wait for maintainer's explicit
go-ahead after reviewing this correction.


### 0.9.10 movement candidate

VersionCode 19, source `b05b06fa037a5e489ac1eb0aa52f29ca13f539a0`, 1679 files,
prepared tree SHA256 `ee27fd26d7f4dc1df20d7dbdbdf64f60767a18e1d6caf104451d68c139ee50f8`.
Exactly one build/relink/sign job as above, three artifacts named 0.9.10.
CI now runs eight host C++ contracts and verifies packaged Marine/class TSV
and all authorized Two Fronts assets byte-for-byte before signing. Keep same
application ID and original permanent key. No build monitoring after dispatch;
device install/movement acceptance remains independent. Next build only on
the integrated class/inventory/shooting milestone.

## 0.9.12 Android candidate

VersionCode 21 / versionName 0.9.12; same signing identity. Source pin and canonical materialization are in PROJECT_STATE.md and ci/android/manifest.json. One owner-dispatched build, no polling.
