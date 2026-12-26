# Two Fronts — Helys integration roadmap

2026-12-26: standalone DevX-DiabloForGamers is retired. Helys Engine is the sole development target. Preserve all existing Helys functionality, attribution and native Diablo/Hellfire compatibility.

## BLOCKED — Actor first (maintainer decision 2026-12-26)

Do not resume, merge, activate or build Two Fronts until the existing Helys
Actor milestone (0.9 roadmap) is finished, validated and accepted by the
maintainer. The original source, procedures and phase A WIP remain archived
independently. The following roadmap is deferred, not a task to execute now.
For current priority and exact resume point see ROADMAP and PROJECT_STATE
on main.

## Source and reproducibility
- Historical Two Fronts source pin: ab022870423db066ae7492df92c3eba65d902c6f, based on official DevilutionX 1.5.5 (7223eeac9e8274fbf665b4de86fda26d3b22c52f).
- Maintainer retained the exact source snapshot and a separate migration package containing historical ROADMAP, DEVELOPMENT, PROJECT_STATE, BUILD, original authorized input assets, conversion procedure, regression patch and test results. These are private maintainer backups; no credentials or private keys belong in this repository.
- Helys 0.9.6 overlay branch starts from cda7119f75ede640259eb8d5e97cb0c7038df9f2; run existing prepare.py against the pinned upstream archive and selectively port the Two Fronts feature delta. Do not copy the other project's Android identity or replace Helys engine-wide changes.

## Integrate in this order
1. Establish Helys native 2D reference gameplay and movement; test existing Warrior and Hellfire classes first. Preserve 3D FPS/ISO, Vulkan/CPU paths, diagnostics, input and World/Actor Workshop.
2. Port Psionic Marine class ID and data without moving existing class IDs, starting stats 30 each, maximum 250, 5 allocatable points per level (245 total from levels 2–50), unspent cap 255; Warrior base block, no innate fast recovery. DEX hit and block, STR armor, VIT/MAG damage, passive mana regen Magic/25 per second. Native psionic abilities at level 15, with free casting as agreed in the historical design.
3. Port the original MK1 eight-direction motion, native palette/CLX, starter SonoLaser equipment and approved original artwork only. Provisional sprite scale currently 32x40: handset image is too small; verify bottom-center anchor and compare sizes on native 2D before changing scale. Keep archived originals. Do not copy proprietary game assets.
4. Port weapon-owned cadence and mana, pistol 1–4 damage, 0.5 s/shot, 2 mana, range 12; Gatling 1–4 damage, 0.1 s/shot, 1 mana, range 12; sniper 12 fixed damage, 1.5 s/shot, 10 mana, no fixed range cap but no shots through walls. Sniper guaranteed one-shot special case remains unapproved/unimplemented; higher tiers, drop tables, affixes and balancing deferred. Starter inventory three weapons and native buckler.
5. Native regression: path and actual player ticks passed 224 combinations in old source (Diablo/Hellfire, run/walk, Warrior and six Marine equipment states, 8 directions); handset movement was broken despite this. Test real Android touch input, focus/pause, joystick, player idle/walk and save/reload first. No resolved handset bug is claimed. Verify gameplay and native graphics before 3D integration; separately test 3D camera/rendering routes.
6. Sign only through existing restricted Helys CI, never copy private keys into public sources. Application ID org.helys.engine; preserve certificate fingerprint ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a, increment versionCode for actual release. The original password-protected key was recovered and cryptographically verified on 2026-12-26. CI uses its existing secret; independently verify APK signing and exact source pin. No unchanged build. When dispatched, send Actions link; do not monitor unless explicitly requested.

Do not mistake this roadmap for completed integration or a verified Android build.
