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

- [Zdroj 0.9.12](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/3ad327673f36c90d9c897ebebe5a37c5756ddec1).
- VersionName 0.9.12 / versionCode 21; 1691 souborů; hash `ffc5e53d372114b86a1ebadc47d8d787a986e67fffd6e32571acc1fc169e6709`.
- 0.9.11 uživatel potvrdil měřítko, střelbu, kadenci odstřelovačky a automat Gatling; report 51440 snímků, Vulkan Direct, 161 výstřelů.
- 0.9.12: 15 standardních zbraní, původní Two Fronts sprity, 4 tier projektilů, Conventional hitscan, FPS crosshair, zoom, spin-up, schema 14. Nový Marine má celý arzenál + buckler. Staré savy zachovány. Host testy prošly; Android/telefon až po ověření buildu.
- Jediný build autorizován; po dispatchi žádný polling. Podrobnosti PROJECT_STATE.md.

## 3. Další kroky

1. Na požádání ověř build/apk; trvalý signing cert a matching LGPL kit.
2. Nový Marine save, inventář, test všech 15 zbraní ve všech pohledech, projektily/kolize, FPS crosshair, zoom a spin-up, mana, REPORT.
3. Potom unikátní a očarované zbraně (bow affixy), další tier brnění, efekty, zvuky a létání časem. Žádné automatické buildy.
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
