# Two Fronts — Helys integration roadmap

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


## Super-rare Helys Unique catalog (latest WIP)
15 names Photon Fang/Lightbreaker/Solar Fury, Blood Debt/Final Verdict/Iron Reaper, Coreburn/Starpiercer/Meltdown, Echo Fang/Silence/Cataclysm, Event Horizon/Nullpoint/Singularity. Independent Diablo/HF common catalog, six Helys effects and full profile in PROJECT_STATE.md. 1/10000 eligible ordinary kill for any of the 15 (uniform), no cheat UI yet; standard gear and native unique pool unchanged. Identified equipped Marine only, save identity via existing native mapping and creation flags; no actual Android acceptance until next authorized build.

## Firearm durability balance (latest WIP)
New standard guns: 84 base, positive durability enchantments capped at 250, +200% reaches exactly 250. Original percentages and wear unchanged, 255 indestructible reserved, old saved durability preserved. Supersedes older durability values documented below.

## Firearm item/affix category (post-0.9.16)
Standard guns use independent native Firearm type and Firearm affix bit with explicit entries in base/HF tables; never change Bow eligibility. Preserve all stable item IDs, reuse native ranged animation, migrate full save type by mapping and preserve saved magic names. Piercing/Puncturing/Bashing native armor penetration; 100% unique and through-target hits deferred. Firearm-only future affixes and uniques can be balanced independently. Strongest attack-speed tier gives 10/20/30/40% cooldown reduction (no windup change). Direct physical damage modifiers, direct elemental hits, leech and knockback use existing flags, physical splash retains no additional elemental/leech. Native/device acceptance pending.

## Post-0.9.16 WIP combat fixes
Gravity triggers splash on physical wall/monster/object contact (including failed primary roll), not empty/range misses. Reachable 3×3 cells, visible-side wall origin, LOS/corner blocking, one full primary and half surrounding damage (failed center may take half), no self damage, native object break and immunity unchanged. Exact central FPS anchor plus neighboring tile-centered cosmetic sprites; native 2D/ISO tiles. Visual capacity failures counted, damage independent. Sniper shared model adds original 80-triangle stepped sleeve between body and barrel; credited asset retained. Newly created standard weapons have repairable durability 200; wear only accepted shots, probabilities 1/40 pistol, 1/14 sniper, 1/200 Gatling. Existing indestructible 255 items retained. Handset and native compile pending, no build authorized.

## Approved post-0.9.16 WIP standard firearm balance
Pistol and Gatling per-hit base damage (no cadence/mana/range changes): Conventional 1–4, Sono-Laser 3–7, Sono-Plasma 5–9, Sono-Resonance 10–15, Gravity 15–20. Sniper fixed 4×(pistol max−1): 12/24/32/56/76. Exact full name format: tier + space + Pistol / Sniper Rifle / Gatling. Stable registry order, IDs, short family labels and save format unchanged. Registry and native item TSV must agree for all 15; regression reads actual TSV. This supersedes provisional 0.9.12 bounds. No build authorized yet. Gravity wall/miss AoE and missing sniper geometry remain separate defects.

## 0.9.16 FPS impact alignment
DDA ray-depth metadata for cosmetic impact coordinates only, center-aligned camera-facing sprite on the aim ray in FPS, slight near-side bias for depth occlusion. Preserve 2D/ISO native grid visuals, stationary effect lifetime and authoritative hitscan/damage/Gravity 3x3; no floor/ceiling impacts or mesh-accurate decals. Test position and height first, then implement dual wield. Shadows after the rest of Two Fronts.

## Implemented 0.9.15 Marine progression / heavy shield
Base stats start 30, automatic 3–4 each per level reach 200 at level 50, native attribute cap 250 (packed unspent cap 255), elixirs for further growth; preserve existing bonuses, catch up underleveled stats at next level-up. Base DEX >= 200 and VIT >= 200 unlock sniper/Gatling with shield across tiers. Base VIT every 50 doubles Magic/25 MP/sec (x16 at 200, x32 at 250). Native inventory/block, no additional shield model, dual-wield/manual wind-up remain design-stage. Device QA required.

## 0.9.15 audio checkpoint
Approved 20 procedural sound designs: 5 motor previews; 5 shared tier-specific shots, 5 enemy impacts, 5 wall impacts/ricochets. Integration uses 15 unchanged combat WAVs and 15 derived motor loops from 5 previews, three pitch bands per rotor. Original Two Fronts animations for hit feedback; dual wield and manual wind-up remain later. See PROJECT_STATE.md.

## Planned Psionic Marine dual-wield talents — 2026-12-26

Maintainer's design request, subject to native equipment/input feasibility; not implemented. Stat gates are in-game attributes:
- STR ≥ 50: Dual Pistol Wield. Equipped left and right pistols shoot independently. Each uses its own weapon damage; no averaged/shared or automatically doubled damage.
- STR ≥ 100 AND DEX ≥ 100: Dual Sniper Wield. One shared fire button for both snipers, with independent per-rifle fire/reload/cooldown and item-specific Swiftness. While held, fire whichever rifle is ready without waiting for the other; stagger equal-speed rifles between reloads, but never enforce strict alternation or synchronize timers when their speeds differ. Each shot uses its own rifle damage, affixes and mana cost.
- STR ≥ 200 AND MAG ≥ 200: Dual Gatling Wield. One shared fire button and a second, dedicated manual wind-up button for both Gatlings (also offer manual wind-up for a single Gatling). Hold wind-up to prepare the rotor(s) without firing; releasing it without firing allows spin-down. Hold fire to fire both Gatlings concurrently when their respective spin/cadence gates allow it, maintaining spin while firing. Each weapon retains independent cadence, item-specific Swiftness, damage, mana and rotor state; no forced synchronization or alternation. Exact hold/release behavior to be validated on device.
- Design goal: left/right fire controls individually address the corresponding equipped pistols (touch, then keyboard/controller bindings); dual snipers and dual Gatlings use shared triggers, Gatlings have a separate manual wind-up control; separate per-hand timing and mana debit, hold-to-fire and reload. Preserve each item's tier, affixes, damage, hitscan/Gravity effects and individual diagnostics; no automatic double shot from one trigger for pistols; shared-trigger sniper/Gatling schedules use readiness independently per hand. Test unequal Swiftness in both hands and verify the faster rifle can fire again before the slower rifle is ready. Dual-model foreground positions and shield/two-handed equipment conflicts need design/test.
- Clarify talent unlock persistence, base vs gear-adjusted stats, mixed-family pairing and save/load behavior before implementation. At first preserve single-weapon fire controls and add the requested Gatling wind-up control; prototype only after 0.9.14 handset gates and standard weapons are stable. Do not start a build for this documentation.

- FPS pistol recoil effect: on each accepted shot, briefly kick the firing weapon model upward then recover smoothly to its rest pose; independent recoil for each hand in dual wield. Maintainer explicitly rules out crosshair jump: visual-only weapon motion, no forced camera/crosshair movement or recoil-induced aiming displacement; tune on handset.
- Future original audio: procedural motor pitch follows rotor speed, shot effects follow individual shot events, spin-down follows rotor decay and impacts have positional audio. User approved combined procedural/original generated effects; keep imported unlicensed reference audio out of distributed packages. Five existing weapon tiers get distinct audio identities; original audio now integrated for standard single weapons in 0.9.15; dual-wield audio awaits dual wield.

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


## ACTIVE — 0.9.11 standard weapons (2026-12-26)
Source `9f69a27c41d4358d5a72526e6cc9da1a51b65a93`. The user approved 2x scale and native standard
weapons/inventory/firearms, then one 0.9.11 build. Details and tests:
PROJECT_STATE.md. Prior movement-only exception below is historical.
Three starting firearms and buckler; new Marine save; standard item types
only, retain Bow affix category but no enchanted firearm generation yet.
No added armor, unique or special effects. Next stage: native bow affixes
and uniques after handset validation.

2026-12-26: standalone DevX-DiabloForGamers is retired. Helys Engine is the sole development target. Preserve all existing Helys functionality, attribution and native Diablo/Hellfire compatibility.

## ACTIVE — movement test exception (maintainer authorization 2026-12-26)

Single 0.9.10 movement test build explicitly authorized. Source `b05b06fa037a5e489ac1eb0aa52f29ca13f539a0`.
Activate Marine only for full non-vanilla single-player testing, empty
starter inventory, original unarmed MK1 sprites. Grouped class selector:
Diablo 0–2, Hellfire 3–5 (while Hellfire active, including Bard/Barbarian),
Helys 6+ (Marine ID 6). Existing IDs preserved, no custom multiplayer class.
Original menu portrait is temporary; native MK1 body in game. Actor Maker off.
See PROJECT_STATE.md for diagnostics schema 12, exact test results and
device acceptance. Next build only after class, inventory, weapons/firearm
execution are integrated; do not generate intermediate APKs. Earlier A/B
checkpoints below are historical, not current activation status.

### Migration checkpoint A (partial; not device tested)
- Ported original standalone registry, weapon cadence/ammo/range, regeneration
  and MK1 motion contracts; their three portable tests passed.
- Native player STR armor, DEX hit, VIT/MAG damage, skill level/bitmask,
  unspent cap and regeneration/tick hooks are gated by both class ID 6 and
  exact new class folder `two_fronts_marine`; the class is not registered yet.
- Automatic passive diagnostics sample phase, frame, path, tile/future tile,
  action, focus, pause, control device, mana and transition state every second
  for a Marine; one bounded warning for a pending native path with no progress
  for at least 3s when active, unpaused and non-modal. Fourth portable
  MotionWatch test passed. Native actual integration/handset tests pending.
- Old source was DevilutionX 1.5.5; Helys now uses data-driven class/item TSVs,
  different input/control, animation loader and stable save mapping. A patch
  audit found 19 rejected files and retired locations; **do not apply the
  partial reject tree or overwrite Helys files**. Original assets remain
  archived separately; stage only reviewed user-authorized original assets.
- Next: implement class TSV profile and ID/name validation, stable item
  mapping (modern mapping IDs, not blind old numeric indices), original CLX
  loaders/portrait/anchor and inventory placement. Complete native shooting
  and diagnostics for accepted/rejected shots, mana/regen, aim/LOS, save/load
  and raw motion request versus simulation progression. Then validate base
  classes and Marine in both modes; do not dispatch an APK without instruction.

### Migration checkpoint B (inactive, source-only)
- Source `5c60de62234366c49c4759462e6dec7387408e96`, tree
  `fcd78c8b76953508222d73f43b2a5b69a3f7d76e`.
- Staged all 53 user-authorized original Two Fronts CLX/palette files under
  `overlay/assets/two_fronts/`; SHA-256 per-file equality against the archived
  source verified. Added explicit asset packaging entries in the current
  CMake layout; no extracted proprietary game content.
- Staged five new class TSVs under `assets/txtdata/classes/two_fronts_marine/`
  with stats 30/250, Warrior block +30, no innate fast recovery. The class
  is intentionally absent from classdat.tsv until its starter item identities
  are valid; placeholder names for three firearms are not parsed yet.
- Added native MK1 motion/portrait loader, eight-direction frame/dimension
  validation, runtime global logical palette conversion, frame counts and
  headless sprite width. Original 32x40 scale retained pending handset QA.
  No equipment visual switching, item cursor/floor or combat execution yet.
  No engine build; only the 4 A portable tests and asset-byte checks verified.
- Next: use current item mapping registry (stable mapping IDs), custom cursor
  and floor sprite paths with bounds-safe caches, inventory placement and
  equipment visual/cache transitions; then port shooting and diagnostic counts.
  Do not enable class or advance CI pin before these gates.

## Source and reproducibility
- Historical Two Fronts source pin: ab022870423db066ae7492df92c3eba65d902c6f, based on official DevilutionX 1.5.5 (7223eeac9e8274fbf665b4de86fda26d3b22c52f).
- Maintainer retained the exact source snapshot and a separate migration package containing historical ROADMAP, DEVELOPMENT, PROJECT_STATE, BUILD, original authorized input assets, conversion procedure, regression patch and test results. These are private maintainer backups; no credentials or private keys belong in this repository.
- Helys 0.9.9 overlay foundation starts from 0a4c119cbab2c85375406dda72d46a4d167523ef; run existing prepare.py against the pinned upstream archive and selectively port the Two Fronts feature delta. Do not copy the other project's Android identity or replace Helys engine-wide changes.

## Integrate in this order
1. Establish Helys native 2D reference gameplay and movement; test existing Warrior and Hellfire classes first. Preserve 3D FPS/ISO, Vulkan/CPU paths, diagnostics, input and World Editor; Actor Maker remains dormant.
2. Port Psionic Marine class ID and data without moving existing class IDs, starting stats 30 each, maximum 250, 5 allocatable points per level (245 total from levels 2–50), unspent cap 255; Warrior base block, no innate fast recovery. DEX hit and block, STR armor, VIT/MAG damage, passive mana regen Magic/25 per second. Native psionic abilities at level 15, with free casting as agreed in the historical design.
3. Port the original MK1 eight-direction motion, native palette/CLX, starter SonoLaser equipment and approved original artwork only. Provisional sprite scale currently 32x40: handset image is too small; verify bottom-center anchor and compare sizes on native 2D before changing scale. Keep archived originals. Do not copy proprietary game assets.
4. Port weapon-owned cadence and mana, pistol 1–4 damage, 0.5 s/shot, 2 mana, range 12; Gatling 1–4 damage, 0.1 s/shot, 1 mana, range 12; sniper 12 fixed damage, 1.5 s/shot, 10 mana, no fixed range cap but no shots through walls. Sniper guaranteed one-shot special case remains unapproved/unimplemented; higher tiers, drop tables, affixes and balancing deferred. Starter inventory three weapons and native buckler.
5. Native regression: path and actual player ticks passed 224 combinations in old source (Diablo/Hellfire, run/walk, Warrior and six Marine equipment states, 8 directions); handset movement was broken despite this. Test real Android touch input, focus/pause, joystick, player idle/walk and save/reload first. No resolved handset bug is claimed. Verify gameplay and native graphics before 3D integration; separately test 3D camera/rendering routes.
6. Sign only through existing restricted Helys CI, never copy private keys into public sources. Application ID org.helys.engine; preserve certificate fingerprint ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a, increment versionCode for actual release. The original password-protected key was recovered and cryptographically verified on 2026-12-26. CI uses its existing secret; independently verify APK signing and exact source pin. No unchanged build. When dispatched, send Actions link; do not monitor unless explicitly requested.

Do not mistake this roadmap for completed integration or a verified Android build.
