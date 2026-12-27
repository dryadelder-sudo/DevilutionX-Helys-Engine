# Pokračuj — Helys Engine / Two Fronts

## Horizon family — maintainer design update (2026-12-27, open WIP)

**Approved:** The shield base name is **Horizon**. All its tiers, ordinary enchanted variants and both unique variants share the original cyan expandable shield appearance and inventory art, as an explicit exception to tier-specific equipment art. Native 2D and ISO3D use the same art identity, silhouette, body-relative size, colors and standby/block state; retain prior FPS parity and translucent visibility. Camera projection/orientation may differ, but tier/rarity/affix does not change the visual asset. Ordinary Horizon uses the native shield category and ordinary eligible shield prefixes/suffixes, not a separate firearm-style affix pool. This is additive: existing shields are unchanged. Godlike unique remains **Helys Event Horizon** with its previously approved powers. The tier count, base defense and requirements remain to be decided; do not infer them from armor or firearms.

**Tamed proposal (awaiting maintainer approval): Helys Guardian Horizon**, standard unique, intended 5% pool (denominator and interaction with other Helys items TBD); +100% AC, +30 flat AC, +25 percentage points block bonus (final cap TBD), +100 all attributes, +50% all resist, +30 flat damage absorption, indestructible, Fastest Hit Recovery, Fastest Block, Omnidirectional Block, Energy Conversion at 25% of actual eligible blocked damage, capped at max MP once per accepted hit. Native successful block behavior is preserved; no separate Godlike Absolute Block extension. No Death Denial or set bonus. These are design proposals, not item data or implemented mechanics. Confirm name, numbers and block/damage ordering before creating IDs, drop rolls or renderer hooks. Do not duplicate the already staged asset. No source/CI pin/version change or dispatch in this design note.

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


**Kanonický rozcestník pro nový chat a externí AI.** Aktualizuj ho po každém
skutečném checkpointu. Datum stavu: 2026-12-27. Pokud je aktuální GitHub stav
novější než tento dokument, nejdřív načti nové dokumenty a nespoléhej na starý chat.

## 1. Načti v tomto pořadí

Jediný vývojový repozitář: [DevilutionX-Helys-Engine](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine).
Větev `main` je kanonická dokumentace a CI; skutečné zdroje overlay jsou
na existující větvi `helys-0.9-actor-relief` (historický název, Actor Maker
už je vypnutý). Nezaměňuj hlavní CI větev za zdrojový pin.

1. [AGENTS.md](AGENTS.md) — závazný postup, práce s repozitářem, testy, podpis, zálohy.
2. [PROJECT_STATE.md](PROJECT_STATE.md) — poslední ověřený stav, nevyřešené věci.
3. [TWO_FRONTS.md](TWO_FRONTS.md) — migrace, parametry Marine, zbraní a pořadí integrace.
4. [ROADMAP.md](ROADMAP.md) — priority a akceptační brány.
5. [DEVELOPMENT.md](DEVELOPMENT.md) — opakovatelný postup, diagnostika, regressions.
6. [BUILD.md](BUILD.md) — jediný Android workflow, verze, LGPL relink a trvalý podpis.
7. [ACTOR_WORKSHOP.md](ACTOR_WORKSHOP.md) — oddělený Native Live Bench, Actor Maker vypnutý.
8. [LICENSE.md](LICENSE.md), [CONTRIBUTIONS.md](CONTRIBUTIONS.md) — licence a původ vlastních assetů.
9. [CI manifest](ci/android/manifest.json) a [workflow](.github/workflows/android-public.yml) — ověř přesný zdrojový pin.

V novém chatu si otevři výše uvedené soubory z aktuálního main na GitHubu.
U zdrojového kódu použij přesně pin z manifestu, nikoli náhodný starý fork.
Při obnově z Drive nejdřív ověř archiv a manifest. Nepoužívej legacy
Diablo-fps-android ani smazané DevX-DiabloForGamers repozitáře.

## 2. Kde jsme skončili

Verified owner-only Marine armor WIP checkpoint [Drive](https://drive.google.com/file/d/1HQzZrpcQRWv5rdqQd7H4k9zXsVtHQjJH/view?usp=drivesdk), SHA256 c9526d894343054eac3f168bef1d7efa67291e5751d0af28d992f74bdfbd38cb, 21383262 bytes, exact main cf2c9f3d2106fbb6a22aa0fe974bec9a84cc969b, full history equivalent refs and prepared WIP manifest. Routine receipt only; no dispatch.


- **WIP — Marine armor skin:** Post-0.9.17 armor WIP source dbc8d93c0ba85264193047a4d62942f11c74ce71, tree acfda6d2a9dc145ddc7384fcce72bb1e092d7b13; 1839 prepared files, SHA256 6745650d35bbba2400010029f2219b0c8660ab012bad9fef4663cc22e24df369. **Authoritative maintainer skin contract:** native Light (high nibble 0) = T1 Aqua amphibious personal armor (existing MK1); Medium (1, including Arkaine's Valor) = T2 original energetic/magnetic-ion suit (MK2); Heavy (2) = T3 original flying magnetic-ion suit with backpack thrusters (MK3), *ground walking animation*, not flight pose or flight mechanic. Do not recolor MK1 or add new armor categories, set bonuses or skin-selection save fields. Use the existing native usable chest category and independent weapon state, including cache invalidation/party portrait. Each original skin has its own CLX geometry, palette, 8 directions, 8 walk phases and all six weapon/shield variants. Existing T1 assets unchanged. T2/T3 assembled from maintainer-supplied TwoFronts_0.94_prerelease.zip with `overlay/tools/import_two_fronts_armor.py`: T2 `Resources/Armor/Amphibious/battle_2`, T3 first 283 entries of `UNITS/XTF_FLIGHT_ARMOR.PCK/.TAB`, never the subsequent flight-phase entries. Original P7a/P7c workflow recovered from private migration documentation; MK1 idle+walk assembly reproduced pixel-identical for all 72 frames. T2 torso bob uses original hip offsets rather than the MK1 bob; T3 uses corresponding T2 hips because thrusters are integrated into other layers. 42 sheets and 1600 frames each, 3200 new frames passed lossless CLX round-trip; idle and walk visually inspected, T2/T3 armed/combat/cast poses are derived using source arms, original weapon sprites and existing procedural shield; they are not an exact re-run of the retired full combat assembler, and combat pose/occlusion still needs device verification. Original MK1–MK3 art ownership/authorization was documented by maintainer in P7b/P7c; no third-party game data imported beyond the authorized project assets. 10 standalone Two Fronts C++ tests, 9 Python tests, CMake inventory 188 files and attribution PASS; unrelated GoogleTest suites could not run because headers are absent. Prepared tree verified from prior hashed WIP plus new overlay. No native Android compile/handset test. CI 0.9.17 pin and version unchanged; **no dispatch**. Next authorized build: test gear equip/unequip on device (including Valor, unusable chest, load/save, weapon switch and death), ensure T3 ground walk with both thrusters, all camera modes; then adjust derived pose details if needed. Flight-for-mana, armor unique inventory sprites and set bonuses are not part of this phase (no set bonuses requested).


Verified owner-only pre-CI checkpoint: [Drive](https://drive.google.com/file/d/1BqB3poNTrLFXHNEqcN15S8WvDdnVT6_T/view?usp=drivesdk), SHA256 e0f58d0f7401011fa7310e187e5549d58524904f855677cbc8fc6e3d81f5edb0, 21369941 bytes, exact main 70804becb6bf8c2faa8408c057feb4e81d68a8bb, full history equivalent refs and prepared manifest. Not an APK. Routine receipt only.


- **0.9.17 kandidát:** 0.9.17 candidate, source 1a3d7abf36024df2b3fb6b65e514ae5a33bd1781, 1752 files, prepared SHA256 1d661bf2b400ad9c7b87cc7001932e4aedd16bf6d52182fba6226cdcb812192b, versionCode 26. 15 standard Helys uniques (mapping 21015–21029, exactly 500/10000 eligible ordinary Marine SP kills), 15 super rare (existing 21000–21014, 1/10000), common roll disjoint; no HF lock. Standard +100%/+30 damage, +50 hit with full armor penetration and pass-through, -30% cooldown, 5% direct physical life/mana steal, +100 all stats, 125% regen, +10 all 3 elements; super rare retains previous stats. Both Harmony, native 255 indestructible sentinel (250 ordinary durability cap), Devastation 5% x3 and Peril x2 on direct physical hits (native pre-class-bonus self-cost, min 1 HP, mana shield rules), combined x6, no multiplier on splash/elemental. Native flags remain 128 slots; custom uniques excluded from native unique roll, packed recreate uses UID offset 0 super / 1 standard, full-save mapping stable. New Marine has all 15 identified super rares plus existing buckler; DEV > RARE KIT in single-player town upgrades normal firearms in existing inventory/equipped slots in place, no duplicates or replacement of enchanted items, no general cheat UI. Test results 13 portable C++ + 9 Python + 2 Java (jdk.compiler module) PASS, 102 CMake asset entries and attribution PASS. Android compile/relink/sign and handset save/tooltip/cadence/RARE KIT pending. Explicitly authorized one Android build; no recurring monitoring requested. Existing 0.9.16 release remains verified until success.


- **WIP po 0.9.16 — 15 super rare Helys Unique:** ea2fc973230d37829c804b1d74bc7574044d4383, 1752 souborů, digest 13a9595d33b698bb7e1504e09f8b5ecdbec8c700665f325a9a0b839a50821ac2. 6 vlastních kombinovaných sil, stejných v Diablo/HF, stable mapping 21000–21014, native unique/ID save a 1:10000 roll za způsobilý běžný kill (všechny 15 rovnoměrně, žádný cheat). Damage +500%/+200, hit +200/100% armor penetration + průstřel, -80% cooldown/indestructible/Harmony, 50% HP/MP leech direct physical, +100 všechny staty/6x HP/MP regen, +100 fire/lightning/magic. Gravity physical splash dedup, native walls/objects stop. Schema 19; 13 C++ a 9 Python PASS; Java beze změny, zde nedostupný compiler. Bez buildu; stávající CI pin 0.9.16. Před schváleným buildem nový pin/verze, kontrola packaged unique TSV a skutečné Android QA (save/drop/tooltip/cadence).

- [Ověřená owner-only záloha Helys Unique WIP](https://drive.google.com/file/d/1JbPjEc3EXrHjQTBnV9xer1W4LqEUCagy/view?usp=drivesdk), SHA256 0e0b9fc921a71e6999bf5dfb5d24ccca5ba6eb318a26d62c0ebb7f5336034bc0; nezaměňovat WIP manifest s aktuálním release CI pinem.

- **WIP po 0.9.16 — nový durability balance:** 18fdebfb2bc3a0fb62f4f4083928cb452bc6c4a7, 1749 souborů, digest 6fbf191ae1e3aef658d48e7f6001be04406767867050c1eb440f58e1c46fa18a. Nové Firearm 84 základ, cap 250, +200 % = 250, původní procenta a wear beze změny. 255 indestructible i staré savy zachovat. C++ cílený test, 9 Python, 102 assetů a attribution PASS. Žádný nový build. Nahrazuje starší hodnoty durability níže.

- [Ověřená owner-only záloha durability WIP](https://drive.google.com/file/d/1fY16ObrsIVPCn6a0pwBzDLT3G0xz4X7s/view?usp=drivesdk), SHA256 9662943d5dbca21af3c6d507b4d7a6eaa1f162a3769f480329fd1f056bbddcb2; nezaměňovat WIP manifest s aktuálním release CI pinem.

- **WIP po 0.9.16 — samostatná kategorie Firearm:** c8f91a62d622c51aede4540109935b6ac51434bf, 1749 souborů, digest 371906b0b834795a3be84d27307af75f4834a12ce9afead4b1f21231841277d6. Všech 15 zbraní vlastní typ a affix bit, vlastní explicitní prefix/suffix eligibility (base/HF), Bashing pro Firearm, Bow nedotčen. Stabilní ID a migrace plného savu, native ranged animace sdílená. Damage, pierce, elemental/steal direct hit, speed 10/20/30/40 %, durability cap 254/indestructible 255. 12 C++ + 9 Python + 2 nezměněné Java testy prošly. Android runtime a save round-trip pending, žádný build. Před schváleným buildem přesný pin a verze.

- [Ověřená owner-only záloha Firearm WIP](https://drive.google.com/file/d/1-NhBybnhX6fK5wEkcDaNeX4IOgZCKF2P/view?usp=drivesdk), SHA256 430330d24a084603ec022382574e41d615e005c3637d64cec73805909804782b; nezaměňovat WIP manifest s aktuálním release CI pinem.

- **WIP po 0.9.16 — Gravity AoE, sniper a durability opraveny ve zdroji:** 344a23eea735d8ed8052925ffff59828eb07ebc6, 1748 souborů, digest c9c4d7abf7b6c931e288986221d35646d8df84f857569828d2f9b93c8f688acd. Gravity fyzický dopad i na stěnu/failed roll, 3×3 dostupné buňky se splash vizuály, 50% damage okolí, stěny chrání; centrální hit přesná ray pozice. Sniper přidáno 80 spojovacích trojúhelníků (2095 celkem). Nové zbraně 200 durability, očekávaný wear 1/40 pistol, 1/14 sniper, 1/200 Gatling; staré indestructible 255 zachovány. Schema 18; 12 C++ + 7 Python + 2 Java prošlo. Bez buildu; aktuální CI pin stále 0.9.16. Před schváleným buildem nová verze a přesný pin; test telefonu (AoE/occlusion, model/zoom, durability/repair).

- [Ověřená owner-only záloha combat WIP](https://drive.google.com/file/d/1F5tnDpSC_zffln2tIMD3Rk94MoFExRcR/view), SHA256 f8009fd484f08b2e12908cf01cb966feda3c0a43b3280df5665a9f80a258034d; nezaměňovat WIP manifest s aktuálním release CI pinem.

- **WIP po 0.9.16 — damage a názvy schválené uživatelem:** zdroj cff47cf973c0e5268e0b00c22b013c2593edf7b1, digest 842eefe18775d84e8692d83ef4370f7da0c03428a24a1324bc3d3f82e5d18d03, 1747 souborů. Pistole/Gatling: Conventional 1–4, Sono-Laser 3–7, Sono-Plasma 5–9, Sono-Resonance 10–15, Gravity 15–20; sniper 12/24/32/56/76. Názvy s pomlčkou a mezerami shodné v tabulce a registru. 12 C++ + 7 Python + 2 Java prošlo. CI pin zůstává na ověřeném 0.9.16, žádný nový build. Před dalším schváleným buildem aktualizovat verzi a přesný pin. Další opravy: Gravity AoE i při fyzickém zásahu stěny/neúspěšném rollu, skutečný vizuál 3×3 a spojovací geometrie sniperky. Detaily diagnostiky v PROJECT_STATE.md.

- [Ověřená owner-only záloha damage WIP](https://drive.google.com/file/d/1G9SSA3W47eGmyuiG9rGSZYNamvGXm5_a/view), SHA256 ae8ec6699a2ad4f57d72278d5124fd9330c6271224e02f0ea824adfb89514620; nezaměňovat WIP manifest s aktuálním release CI pinem.

- **0.9.16 build #13 ÚSPĚCH** — [run 52037976696](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52037976696). ARM64 org.helys.engine 0.9.16/code 25, původní podpis, přesný zdroj, APK a LGPL relink ověřeny; artifact 17947551398, source/kit 17946519849, relink 17947850504. Samostatný APK uložen do Library. Přesné hashe v PROJECT_STATE.md. Další krok je test FPS hit anchor na telefonu, žádný nový build.

- Ověřená owner-only záloha 0.9.16: [část 1](https://drive.google.com/file/d/18rD25NTuGL8qLIDfQqWz0rUth7i7NdSa/view) a [část 2](https://drive.google.com/file/d/1Q9OsFDE2d72N5YxgTL_nFfixagB3jR8V/view), přesná SHA256 a checkpoint main v PROJECT_STATE.md. Hodinová automatizace pozastavena.

- [Build #13](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52037976696) spuštěn jednou v 02:27 CET, main da15588d0fa41663a83c40769b52ad14f812d67f, [ověřený restricted checkpoint](https://drive.google.com/file/d/1w-I_SaZYgXDG27GzVNPGYycZmRsRfKyd/view) SHA256 c3644350e1e63810ebed63a41949e598d3ff706db50d76eca8f9ad5a356a4316. Historický dispatch, úspěšně dokončen; neopakovat.

- **0.9.16 testovací kandidát** — oprava FPS hit efektů: přesná ray pozice XYZ s korekcí výšky středu spritu, kamera a hloubka, 2D/ISO beze změny. Pozice enemy je přibližná rovina spritu, zeď hranice tile; žádný mesh decal. Source `77a5a90f9cac8bff74e6cee57e9a6337e8c8bd69`, prepared 1747, digest `717877da54a177317b83d585254a07c206d96a2708f567920f6c810a57a5c4be`. Version 0.9.16/code 25, schema 17. Host testy 12 C++ + 7 Python + 2 Java prošly, 102 assetů i attribution ověřeny, CI prošlo, telefon pending. Uživatel schválil jeden build a hodinovou kontrolu/opravné buildy pouze při skutečném selhání až do úspěchu. Potom APK a vypnout sledování.
- 0.9.15 na telefonu běží, 34078 Vulkan Direct snímků, 0 dropped, 180 shots/92 impacts, 0 audio load fails. Uživatel vidí grid snap a chybnou výšku. Opravujeme pouze vizuální anchor; další Two Fronts před stíny.


- **0.9.15 build #12 ÚSPĚCH** — [run 52023747052](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52023747052), dokončeno 00:29:57 CET 27.12.2026. APK ARM64 org.helys.engine, code 24, původní podpis, kontrolní součty, assety a nezávislý LGPL relink ověřeny. Artifact 17941822052; source/kit 17942220608; relink 17940634944. Přesné hashe v PROJECT_STATE.md. APK uloženo v Library. Hodinová výjimka končí, žádný nový build. Další krok je test na telefonu, nikoli nová implementace.

- Ověřená owner-only záloha hotového buildu: [část 1 (zdroj/historie/APK/relink)](https://drive.google.com/file/d/1Yp3gpSjlNN0ZDHZuRDr4_NFhbHi5hBnz/view) a [část 2 (odpovídající zdroj/recipient kit)](https://drive.google.com/file/d/1kxtrpysZFai8qEwULUcFzHK5VEAA8UY7/view); SHA256 a checkpoint main v PROJECT_STATE.md. Automatizace pro 0.9.15 prokazatelně pozastavena.

- Aktuální [build #12](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52023747052), jediný opravný dispatch 00:17 CET, main c22c19e3942452f348218c3e51412b43991a5712, [ověřený restricted checkpoint](https://drive.google.com/file/d/1W8gag6MBaR5dW5EnQFzf22UYb0Pi9Yzr/view). Historický dispatch; úspěšně dokončen, neopakovat.

- Build #11 selhal po úspěšné ARM64 kompilaci na chybějícím impact0.clx v APK. Příčina: CMake/Assets.cmake vynechal 37 nových assetů. Doplněny všechny cesty, přidána časná kontrola 102 Two Fronts assetů; beze změny gameplay a podpisu. Opravený pin `5d078f7fd64ef667f51e4663309aa61f5ef4bef6`, digest `0e115b0d8520d8bd3a564052d60da36777039134d77e6c87acd598d1d082bbb6`, version 0.9.15/code 24. Přesně jeden opravný build po testech a owner-only checkpointu.


- Předchozí neúspěšný [build #11](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/52018296430), spuštěn jednou, fronta 23:29 CET; [ověřený restricted checkpoint](https://drive.google.com/file/d/1fsvRaTF565VmuXExjXunLYPz3_uF0Qhi/view). CI main e99f7c2da8e799350a39a7019c078ee44750a951; hodinová kontrola pouze pro tento build.

- Marine: automatický růst 30 → 200 všech statů v lvl 50 (+3/+4, bez dalších volných bodů), cap 250, nevyužité max 255, elixíry nad 200. Každých 50 základní VIT zdvojnásobí regen, VIT 200 x16, VIT 250 x32. Talent DEX 200 + VIT 200 umožňuje sniper/Gatling a štít všech tierů. Staré savy dorovnají minimum při příštím level-upu; dual a manual wind-up stále plán.

- Předchozí neúspěšný pin 0.9.15 / versionCode 24: zdroj `c2fa2cee12112e27fff54b55ae126085aeefee5e`, 1747 souborů, hash `d0bf206811b5bd516c1eeeaf21633ab3a6fe8e3593f2f1726ff2a82edf245654`. Schválené originální zvuky (15 fire/impact WAV + 5 motor návrhů, 15 odvozených smyček), tři pitch pásma navázaná na spin clock; původní Two Fronts impact animace, wall feedback, RGB fix a vizuální recoil. Host testy prošly, telefon/Android compile/sign/relink teprve ověřit. Dual a samostatný WIND-UP stále plán. Schválený build s hodinovou kontrolou do úspěchu; neopakovat běžící build. Níže starší stav 0.9.14.

- [Zdroj 0.9.14](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/a29ed7561f629e8455c87c96ef5066f5e2f49ae5). VersionName 0.9.14 / versionCode 23; 1706 souborů; hash `e93bf26bb7a3e7b8f8037b5be63bf89a1cd6873ac97cd96967f7f5711132a6a5`.
- Uživatel schválil odlehčené modely, zásahy barelů/rozbitných objektů a JEDEN Android build. Pistol 1800, sniper 2015, Gatling 1302 trojúhelníků, oddělený rotor. FPS předkamerová geometrie, Direct GPU raster / CPU reference, provizorní barvy a pózy. HWM1 assety s CC BY kredity. Detaily/textury později, 2D/ISO a inventářové sprity zůstávají.
- Společný hitscan všech 15 zbraní; FPS camera DDA, 2D/ISO nativní tile trace, nativní BreakObject, Gravity jediná 3×3 od zásahu (okolí provizorně poloviční damage, bez přímého self-damage, nativní výbuch barelu nezměněn). Energetické efekty zatím stojící krátký kosmetický sprite, žádné letící střely. Conventional efekt a finální art později. Schema 15. 12 C++ + 4 Python + 2 Java + notice a fresh manifest prošly, Android compile/sign/relink a telefon teprve ověřit.
- 0.9.13 hotfix potvrzen na telefonu (106 FPS přibližně); historické výsledky, zdroje, backupy a limitace v PROJECT_STATE.md. Staré savy a stabilní ID zachovány.

- [Build #10](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51991109969) dispatch potvrzen; [ověřený restricted checkpoint](https://drive.google.com/file/d/1vb2th5Pm24UwgrET3MPdoMmcuGoApIod/view). Nepollovat.
- Budoucí talent dual wield (zatím pouze návrh): STR 50 dual pistole; STR 100 + DEX 100 dual sniperky (druhá může střílet při reloadu první); STR 200 + MAG 200 dual Gatlingy. Pistole mají vlastní tlačítko pro každou ruku; dual Gatling má společné FIRE (obě zbraně současně) a druhé ruční WIND-UP bez střelby, vlastní kadence/rotor každé zbraně; dual sniper má pouze jedno společné tlačítko, obě pušky střílejí samostatně podle své připravenosti, Swiftness jedné nikdy nečeká na druhou ani na pevné střídání. Každá zbraň vlastní damage, mana, cooldown/spin-up/reload; viz TWO_FRONTS.md. Pistole: FPS vizuální recoil, zvednutí modelu po výstřelu a plynulý návrat, u dual každá zvlášť. Zvuky později vlastní procedurální/generované, motor podle otáček, bez distribuce cizích neověřených zvuků.


- Nový handset shot: polygonální pistole viditelná, stále červený tint. Konkrétní chyba GPU sprite fallbacku: DrawViewItem posílá paletový index jako červenou RGB složku. U nových modelů zvlášť prověř DrawFirearmModel (kvantizace do level palety), použij nezávislé RGB GPU materiály a korektní CPU paletový fallback; ověř shader a diagnostiku. Recoil pouze model, crosshair ani kamera nikdy neskáčou. Neopraveno, bez dalšího buildu; detaily PROJECT_STATE.md.

## 3. Další kroky

1. Build 0.9.15 je úspěšný; hodinová výjimka ukončena, žádný další dispatch. Telefon: zkontrolovat zvuky, rotaci, splash, RGB a recoil, low-poly zbraně, rotaci Gatlingu, zoom, barrel/crux hit, řetěz, Gravity 3×3, hitscan v FPS/ISO/2D, REPORT, save/load, inventář.
2. Potom unikátní a očarované zbraně (bow affixy), další tier brnění, efekty, zvuky a létání časem. 3D weapon art zatím samostatná příprava.
3. **Výjimka z no-auto-build:** potvrzená chyba, která nepustí uživatele do hry, znamená po opravě, testech a backupu automaticky přesně jeden opravený build; nemusíš žádat další souhlas. Ostatní buildy jen na výslovný pokyn. Po dispatchi žádný polling ani smyčky.
4. GitHub = ověřená owner-only Drive záloha.

## 4. Technické kotvy

Ve zdrojové větvi čti zejména `overlay/Source/DiabloUI/hero/selhero.cpp`,
`overlay/Source/player.cpp`, `overlay/Source/player.h`,
`overlay/Source/items.cpp`, `overlay/Source/engine/render/first_person.cpp`,
`overlay/Source/engine/render/first_person_auto_diagnostics.hpp`,
`overlay/Source/two_fronts/`, `overlay/assets/txtdata/classes/`,
`overlay/assets/two_fronts/`, `overlay/CMake/Assets.cmake`.
Přesné moderní položky řeší aktuální registry, ne kopie starého číslování.
Při obnovení žádný z historických reject tree neaplikovat naslepo.
