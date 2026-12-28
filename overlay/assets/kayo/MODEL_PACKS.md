# Kayo community replacement model packs

Maintainer-approved noncommercial community replacement meshes and associated materials; upstream Kayo-b/DevilutionX1p revision d626d1563d1d8b2e28f81511e1b701db52bab89b. Ed The Russian's forum/Nexus release and Kayo's export are credited in CREDITS.md, retained unmodified. The comparison screenshots provided by the maintainer on 2026-12-28 show distinct exterior and dungeon treatments compared with the original game art. These four files are byte-identical to upstream; no original game archive, Daggerfall assets or BTSX sky bundle is included by this change. Retain all notices and noncommercial conditions. The player's original game files remain external.

| Pack | Format | Bytes | SHA-256 |
|---|---|---:|---|
| houses.bin | FPH1 | 748617 | b5a088bf32c054a35eea363dda3c4da2d1d31dcaba287c3836c63c4db95dd05e |
| housemesh.bin | FPM1 | 180084 | 51e1b08977cb30307f5aea942d67566c1d9421142a102f4abb70bcad59f0804f |
| landmarks.bin | FPL2 | 6522338 | 9fe3a16bdcd3f559fc6fa7a75a827313d33952c9b56fc599075e4f61aba7c8e4 |
| dungeonkit.bin | FPL2 | 2908384 | 7f19f9250c279fb95378cdef2fc27c384c3f9c99bb4bc9cde7896f553d5ae534 |

FPL2 dungeonkit's 'surfaces' record is material-only (3 zero-area triangles), not a displayable model. Runtime keeps its texture table; editor split skips this record. FPH/FPM geometry is used in the semantic town path; textured compatible landmarks participate in the same path. Cathedral columns may use kit meshes on native semantic pillar cells. Other landmark/kit objects remain catalog entries until gameplay-specific placement and interaction bindings are tested. This is not a claim of complete Kayo scene parity. No build or CI dispatch; Windows Vulkan is the next requested platform before Android.
