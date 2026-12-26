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

- [Zdroj 0.9.10](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/b05b06fa037a5e489ac1eb0aa52f29ca13f539a0)
  = `b05b06fa037a5e489ac1eb0aa52f29ca13f539a0`.
- [Přesný CI commit](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/commit/6e6ea5c67f9e329287abd981796f2d463c93d786)
  = `6e6ea5c67f9e329287abd981796f2d463c93d786`.
- [0.9.10 ARM64 Actions run #6](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/actions/runs/51952308298).
  Dispatch byl potvrzen, naposledy stav **queued** (26. 12. 2026 14:09 CET).
  Výsledek kompilace, LGPL relink, podpis a instalace zatím nebyly ověřeny.
  Kontroluj pouze na explicitní žádost uživatele; žádné polling nebo automatické rebuildy.
- VersionName 0.9.10, versionCode 19. Připravený zdroj 1679 souborů;
  SHA256 kanonického stromu `ee27fd26d7f4dc1df20d7dbdbdf64f60767a18e1d6caf104451d68c139ee50f8`.
- [Owner-only Drive checkpoint 0.9.10](https://drive.google.com/file/d/1qXNDU5yZhSQU18UmkBONmdwr3zqPhvHf/view).
  `Helys-0.9.10-movement-checkpoint.zip`, SHA256
  `b7415f1cbc21f58431a7f58ef990c5945b71ed51e936d26d990784355481f85c`.
  Ověřeno: úplný git bundle, main dokumentace a CI, připravený zdroj, manifest,
  vnitřní kontrolní součty a shodný Drive SHA256. Bez podpisových tajemství.
  Tento archiv zachycuje kód a CI před dispatch; pozdější docs-only handoff
  je samostatný checkpoint.

Hotové zdrojové změny:
- New Hero → Diablo (Warrior, Rogue, Sorcerer), Hellfire (Monk, Bard, Barbarian
  v Hellfire režimu), Helys (Psionic Marine v plné single-player hře,
  ne multiplayer/shareware/vanilla). ID 0–5 zachována, Marine ID 6.
- Původní autorizované MK1 unarmed sprity a nový class profil. Provizorní
  portrét v menu; úmyslně prázdný startovní inventář; scale 32×40 k ověření.
- Actor Maker/relief/warp vypnuty; viditelné postavy zůstávají sprity.
  Proxy pro budoucí live shadows pouze jako oddělený budoucí úkol.
- Autodiagnostika schema 12, `MOVEMENT` totals a `MOVE` events:
  třída, view, input/capture, joystick, pause/modal/process, tile/future,
  path, mode, frame, FPS fractional position a suspected stall po >=3 s.
  Vzorkování každých 100 ms / event přibližně 1 s; nejde o důkaz závady
  bez testu ve volném prostoru. Agregáty přežívají přetočení event ring.
- Host testy: 8 C++ kontraktů, 2 Java, 4 packaging; attribution a čistá
  materializace přesně ověřena. Není to důkaz fyzického pohybu ani signed APK.

## 3. Další kroky — přesné pořadí

1. **Nejdřív reálný test pohybu.** Když uživatel požádá o stav běhu #6,
   jednorázově ověř přesný CI commit, build, nezávislý LGPL relink, podpis
   a existenci jediného `INSTALL-APK` artefaktu. Nedávej debug/unsigned
   candidate ani nepoužívej jiný run. Neměň trvalý klíč. Pokud selže, uveď
   první skutečnou chybu, nečekej ani nererunuj samovolně.
2. Na telefonu nový testovací Marine save a pro srovnání Warrior, případně
   Hellfire class: 8 směrů touch, idle→walk→idle, pause/resume, stěny,
   2D→ISO3D→FPS, kamera, save/reload; export REPORT a analyzuj vlastní
   *.txt autodiagnostiku. Starý save nestírat; rozlišit input, skutečný
   nativní pohyb, kolizi a pouhou vizualizaci. Před opravou zjistit příčinu.
3. Po výsledku otestovat/dodělat třídu, inventář a itemy: stabilní ID v moderním
   item registry, originální autorizované cursor/floor ikony a výměna
   equipment animací/cache. Tři SonoLaser zbraně a Warriorův shield do
   startovního inventáře. Úmyslně prázdný testovací loadout pak nahradit.
4. Implementovat skutečnou střelbu podle [TWO_FRONTS.md](TWO_FRONTS.md):
   weapon-owned cadence, mana, range/LOS, zásah, damage, animace, save/load
   a diagnostika pokusů, zamítnutí a důvodu. Pistole 0.5 s, 2 mana, 1–4 dmg,
   range 12; Gatling 0.1 s, 1 mana, 1–4 dmg, range 12; sniper 1.5 s, 10 mana,
   základ fixed 12 dmg (4×(max pistole−1)), žádný pevný range cap, ne přes zdi.
   Přesný design dalšího balancu a dropů až později. Nezaměňovat portable
   weapon testy se skutečnou runtime implementací.
5. **Další build až po ucelené integraci třídy, inventáře, itemů a střelby**;
   nekompilovat průběžné experimenty. Zachovat Helys 2D/ISO3D/FPS, vanilla/HF
   kompatibilitu, diagnostiku, stálé ID a podpis. Před novým buildem regresní
   testy, přesný pin a manifest; jeden owner-dispatched job build+LGPL
   relink+sign. Po spuštění poslat odkaz a nepollovat.
6. **GitHub checkpoint = Drive backup.** Aktualizovat PROJECT_STATE,
   ROADMAP, DEVELOPMENT, relevantní *.md a tento rozcestník.
   Nezavírat checkpoint bez ověřené owner-only zálohy. Záloha klíče odděleně;
   klíč ani heslo nikdy nevypisovat, nekopírovat do veřejné historie.
   Chráněná data hry/distribuce assetů zůstávají oddělená; používat pouze
   licencovaný engine a vlastní nebo autorizované nové assety.

## 4. Technické kotvy

Ve zdrojové větvi čti zejména `overlay/Source/DiabloUI/hero/selhero.cpp`,
`overlay/Source/player.cpp`, `overlay/Source/player.h`,
`overlay/Source/items.cpp`, `overlay/Source/engine/render/first_person.cpp`,
`overlay/Source/engine/render/first_person_auto_diagnostics.hpp`,
`overlay/Source/two_fronts/`, `overlay/assets/txtdata/classes/`,
`overlay/assets/two_fronts/`, `overlay/CMake/Assets.cmake`.
Přesné moderní položky řeší aktuální registry, ne kopie starého číslování.
Při obnovení žádný z historických reject tree neaplikovat naslepo.
