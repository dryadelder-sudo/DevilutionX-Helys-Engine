# Kayo world producers — source staging

Pinned upstream: [d626d156](https://github.com/Kayo-b/DevilutionX1p/tree/d626d1563d1d8b2e28f81511e1b701db52bab89b), licensed under the bundled Sustainable Use License 1.0. See the modification notice.

This is the actual upstream source, not a Helys reimplementation of individual
geometry equations. The source set contains the dungeon, catacombs, hell,
generic building, material, door, raycast and world modules. The building
source has the modifications described in MODIFICATION-NOTICE.txt. No stock
game-level placement or assets are included; no external-game material ramp
or sky data, and no upstream controls, weapon, sky or presentation
implementation replaces Helys.

**Staged, not linked**: the directory is intentionally outside overlay and
CMake's production source list. Dependencies on the upstream engine state,
view/control symbols and software draw passes have not been retargeted.
`BuildCleanGeometry` in the complete dungeon source generates structure
quads, torch stand cells and floor holes, not an entire scene. The floor,
ceiling and wall passes are separate source functions. Town geometry uses
its own building/prop data and software submission path. No default
world-generator behavior or release artifact changes by source staging.

The source is intended for integration of generic geometry using
authorized scene inputs. The existing Helys renderer remains the output
target, and the previous direct-scene interface is the integration boundary.
Do not pass a partial structure stream to the complete-world producer.
