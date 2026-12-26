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

- [Zdroj 0.9.11](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/9f69a27c41d4358d5a72526e6cc9da1a51b65a93).
- VersionName 0.9.11, versionCode 20. Připravený zdroj 1685 souborů;
  SHA256 kanonického stromu `ca6d8f20c140507a795c03075bc2ae95430d2c76e95114756aa6372dc53b6440`.
- Test 0.9.10: Marine se pohybuje v 2D/ISO3D/FPS, report bez podezření
  na zaseknutí. SHOT funguje dle uživatele. Malý Marine i v 2D.
- 0.9.11: 2x scale 64x80 z původních spritů 32x40, nový Marine startovní
  inventář tří obyčejných SonoLaser zbraní a buckler, vlastní ikony, šest
  vizuálů výbavy, nativní střelba, mana, dosah a překážky, stable mapping
  IDs 20000–20002, diagnostika schema 13. Bow item type pro pozdější affixy.
- Host 10 C++ testů, ověření dat/attribution, přesná materializace prošly.
  Android compile/relink/podpis a test na telefonu zatím nepotvrzeny.
  Jediný dispatch [run #7](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51957178527) potvrzen, při spuštění queued. Přesný CI commit `c1db6ba37ae92b8a71be51190cbd2ceade09c967`; bez průběžného polling.
- Drive checkpoint 0.9.10: [ověřená záloha](https://drive.google.com/file/d/1qXNDU5yZhSQU18UmkBONmdwr3zqPhvHf/view).
  0.9.11 recovery: `Helys-0.9.11-sono-checkpoint.zip` v [owner-only Drive recovery složce](https://drive.google.com/drive/folders/1MtzZXSS0MMqRgfUPucyVH94riKdfL_Vb). Ověř vnitřní SHA256SUMS a commit refs; SHA256 archiv je v metadatech Drive. Archiv je uzavřen až po potvrzení shody na Drive.

## 3. Další kroky

1. Na explicitní žádost ověř jediný autorizovaný build 0.9.11: přesný CI pin,
   ARM64, relink a trvalý podpis. Bez polling/rebuildů.
2. Nový Marine save (existující 0.9.10 save nedostane automaticky předměty);
   kontrola 2D/ISO3D/FPS velikosti, pohybu, idle, equip/swap/drop/pickup,
   pistol+shield, střelba, skutečná kadence, spotřeba a regen many, dosah,
   zavřené dveře/zdi, zásah, save/reload a REPORT s counters SONO.
3. Potom unikátní a očarované zbraně, použít bow enchanty. Nové brnění a
   efekty až v dalších etapách. Žádné automatické buildy.
4. Zachovat stálý podpis, ID, diagnostiku, licenční pravidla, původní artwork
   a Actor Maker vypnutý. GitHub checkpoint = ověřená owner-only Drive záloha.

## 4. Technické kotvy

Ve zdrojové větvi čti zejména `overlay/Source/DiabloUI/hero/selhero.cpp`,
`overlay/Source/player.cpp`, `overlay/Source/player.h`,
`overlay/Source/items.cpp`, `overlay/Source/engine/render/first_person.cpp`,
`overlay/Source/engine/render/first_person_auto_diagnostics.hpp`,
`overlay/Source/two_fronts/`, `overlay/assets/txtdata/classes/`,
`overlay/assets/two_fronts/`, `overlay/CMake/Assets.cmake`.
Přesné moderní položky řeší aktuální registry, ne kopie starého číslování.
Při obnovení žádný z historických reject tree neaplikovat naslepo.
