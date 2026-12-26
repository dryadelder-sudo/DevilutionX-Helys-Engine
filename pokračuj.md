# Pokračuj — Helys Engine / Two Fronts

**Kanonický rozcestník pro nový chat a externí AI.** Aktualizuj ho po každém
skutečném checkpointu. Datum stavu: 2026-12-26. Pokud je aktuální GitHub stav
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

- [Zdroj 0.9.13](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/d62a7c378b42d6a5ac9d7f53e63bc1aa4733fd78). VersionName 0.9.13 / versionCode 22; 1692 souborů; hash `f5cb1e3cc5e8b3df8cfab1372b78a4de8c4c4fe058c425be420ac69397681bcb`.
- 0.9.12 na telefonu blokovala spuštění: `misdat.tsv` chyběl koncový TAB na dvou stock řádcích (Diablo 69, Hellfire 109). 0.9.13 obnovuje přesně oba prázdné sloupce; nový test skutečného nativního tokenizeru v obou režimech chybu reprodukuje a po opravě prochází. 11 C++ + 4 Python + 2 Java testy prošly. Jeden build autorizován; bez pollingu.
- [Build #9](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51983838332) a [ověřená záloha hotfixu](https://drive.google.com/file/d/1_MM5zg9tE5Pq0tfvDSdJLEAkKXffA0oC/view). Telefon 0.9.13/versionCode 22 již prokazatelně vstoupil do hry; 26 368 snímků VK_DIRECT, průměr 105,284 FPS, 150 výstřelů ze čtyř Gatlingů, 129 projektilů + 21 hitscan, 5 zásahů. Záměr testu a přesnost míření neznáme. Start opraven. Detaily a neověřené kroky v PROJECT_STATE.md.
- 0.9.12 jinak obsahuje 15 standardních zbraní, 4 tier projektilů, Conventional hitscan, FPS crosshair, zoom, spin-up, schema 14. Nový Marine má celý arzenál + buckler. Staré savy zachovány. 0.9.11 uživatel potvrdil měřítko, střelbu, kadenci odstřelovačky a automat Gatling.
- 3D minigun, sniper, pistol připravené soukromě na Drive v `Helys-Weapon-Asset-Prep-2026-12-26.zip` (samostatný rotor, UV, GLB; CC BY kredity). Nepatří do tohoto hotfixu; textury, integrace a relativní měřítko později.

## 3. Další kroky

1. Start a vstup do hry u 0.9.13 potvrzeny. Červený objekt je Gatling (dočasný hand-sprite). Nová specifikace: všech 15 zbraní hitscan, efekty pouze na zásahu, výjimka Gravity plocha 3×3 u místa zásahu; parametry plošného poškození ještě doladit. FPS barely nyní nefungují jako cíl: trace hledá jen monstra a barel je posuzován jako překážka. Implementovat společnou klasifikaci prvního zásahu (zeď, rozbitný objekt, monstrum), nativní BreakObject, Gravity 3×3 a vizuály. Pak kontrolované testy ve všech pohledech, FPS crosshair, zoom, spin-up, mana, inventář/drop/save/reload a REPORT. Kód/CI pin zatím beze změny. Žádný nový build bez souhlasu.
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
