# DevX – Helys Engine: project continuity

**New chat handoff:** start with [pokračuj.md](pokračuj.md) for the exact
current source, run link, backup and next steps; then read the required docs.

This repository is the authoritative source of project memory for the public
DevX – Helys Engine development line. At the start of every session, read
[PROJECT_STATE.md](PROJECT_STATE.md), [BUILD.md](BUILD.md),
[DEVELOPMENT.md](DEVELOPMENT.md), [ROADMAP.md](ROADMAP.md) and
[LICENSE.md](LICENSE.md). Inspect the current main HEAD and release CI status;
do not infer the current state from old chat messages. Legacy `Diablo-fps-android` is retired and must not be used, enabled or modified for Helys builds. Active CI belongs to this public repository; signing is confined to the protected `helys-signing` environment.

## Mandatory Android release identity — never rotate for routine updates

- Public APK application ID: `org.helys.engine`.
- **Always sign every public release with the exact same permanent private
  signing key used for DevX – Helys Engine 0.1 (Build #1).** Reuse the existing
  maintainer-held signing material and signing workflow; never generate a new
  key, substitute the private-preview key or use a debug key for a public update.
- The authoritative public certificate is
  [DevX-Helys-Engine-public-signing-cert.pem](signing/DevX-Helys-Engine-public-signing-cert.pem).
  Its DER certificate SHA-256 is
  `ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a`.
  Verify the existing key's certificate BEFORE signing and the finished APK's
  certificate AFTER signing. If any mismatch occurs or the key is unavailable,
  stop delivery; recover the existing key securely. Never silently replace it.
- Only the public certificate and fingerprint belong in this repository.
  Never commit private keys, keystores, passwords, recovery secrets or private
  workspace material. Store and verify the public certificate backup and the
  restricted signing-key recovery backup separately.
- Increase `versionCode` for each new public release; keep the application ID,
  signing certificate and save/config identity unchanged. Test updating the
  previous installed release without uninstalling or losing data. A successful
  signing check is not evidence that the on-device update has been tested.

## Work and handoff rules

1. Confirm the current phase, source commit, pinned CI input and last build
   result before editing. Work from the current public overlay and materialize
   a clean verified source tree. Do not replay old private experiments.
2. Keep the scope of each change coherent. Preserve one shared world/scene,
   reusable geometry/material ownership, Vulkan direct rendering and CPU/native
   reference fallback. ISO 3D and legacy 2D use native tile-based movement;
   FPS uses continuous free movement. Preserve native gameplay authority,
   persistent editor records, stable catalog IDs and protected interactions.
3. Before starting CI, run the portable C++ and Java contract tests, review
   asset licensing, manifest hashes and the exact changed files. Inspect the
   actual first error in any failed CI build; change the real cause, add a
   targeted regression test when feasible, and rebuild the corrected pinned
   source, rather than rerunning stale code.
4. After every substantive code change, build result, diagnostic or device
   test, update PROJECT_STATE.md with current functionality, exact source SHA,
   version/build and run/artifact identifiers, separate test results, limitations
   and a concrete next action. Update DEVELOPMENT.md when a repeatable procedure
   or technical contract changes; update ROADMAP.md when scope changes;
   update BUILD.md for toolchain, packaging or signing changes. Keep public
   documentation focused on what exists and what is planned, not the history
   of superseded private attempts. Docs-only commits use `[skip ci]`; do not
   create a new APK version for documentation alone.
5. The public release line is the primary target. Personal experiments and
   reference material remain private. Never push private trees, archived
   game data, credentials or unsupported third-party assets to the public
   repository. Retain all required upstream and third-party notices.
6. Verify ARM64 build, exact signing identity, application/version metadata,
   asset catalog and dependency notices, matching source, checksums and
   matching recipient kit before private maintainer test delivery. Independent
   LGPL recipient-kit relink remains mandatory before public release/promotion.
   Separate host tests, compile/sign verification and real handset evidence.
7. Save a verified backup of the current source, documentation and release
   artifacts to the maintainer's designated restricted backup location.
   Record exact code SHA, build/run and artifact identities; keep prior
   successful release sources and backups intact.
8. Deliver the exact verified standalone signed APK directly, not a ZIP
   requiring manual extraction. Extract it from the successful CI artifact and
   verify its bytes and signature without alteration or re-signing. If direct
   delivery is unavailable, state that and provide the verified artifact
   location. Distinguish offered APKs from installed and device-tested APKs.

## External AI handoff and development priority

Main-branch documentation is the canonical external memory; branch copies
may describe a historical checkpoint. Read main AGENTS, PROJECT_STATE,
DEVELOPMENT, ROADMAP, BUILD, ACTOR_WORKSHOP and relevant feature documents
before changing code. Do not rely on chat memory. Record decisions and their
reason, exact paths, commands/procedures, source/CI pins, observed test/build
results and evidence, unresolved failures, work in progress, and the precise
next action while working. Separate verified results from assumptions,
planned work and untested behavior. Reconcile conflicting documents at each
checkpoint and keep historical evidence intact. Never record secret values.

Current priority: sprite-only actors; Actor Maker, relief and warp remain
disabled and dormant. Retain the separate native Live Bench for sprite QA.
Do not implement 3D actor replacement or animation generation. Live shadows
are a future milestone; reuse only generic/authorized non-visible shadow
proxies after a shared shadow pass is implemented. The maintainer has now
authorized Two Fronts integration into Helys, with automatic diagnostics.
Maintainer now explicitly authorizes one 0.9.10 movement-only Android test build.
Maintainer explicitly authorized the following 0.9.11 integrated scale/standard
weapons build on 2026-12-26. No further feature build until the maintainer authorizes it. See TWO_FRONTS.md for gates.

**Exception — startup/game-entry blocker (maintainer, 2026-12-26):** if a handset report shows a confirmed defect preventing the player from opening/entering the game, diagnose and correct the real cause, add/run the appropriate regression and existing host checks, update the source/CI pin and version, verify the restricted Drive checkpoint, and automatically dispatch exactly one corrected Android build without asking for additional approval. Send the run link and end the turn. No polling, speculative rebuild loops, feature bundling, or unrequested additional builds; ordinary non-blocking defects and feature stages still require explicit authorization. This specific exception overrides earlier general no-auto-build language.

Detailed repeatable steps: [DEVELOPMENT.md](DEVELOPMENT.md).

## CI monitoring — maintainer request

**0.9.16 only (maintainer 2026-12-27):** current FPS impact-alignment candidate explicitly authorized for one Android build and hourly check/correct/retry until success. Use confirmed first failure, test, exact pin and verified owner-only checkpoint before each single corrected dispatch. Do not dispatch while pending/running, stop on success or access/signing blocker; deliver verified APK or exact Actions link. No unrelated changes.

**0.9.15 only (maintainer 2026-12-26):** hourly checks and corrective rebuild are explicitly authorized until success. Do not duplicate queued/running builds; fix only confirmed failures with tests, exact pin and verified backup before dispatch. Stop monitoring on success or access/signing blocker; send verified APK or exact Actions link. This overrides no-polling only for this candidate.

After pushing a release build, send the maintainer the GitHub Actions run link and end the turn. Do not poll, monitor, or repeatedly check the CI status while it runs; this unnecessarily consumes the user's limits. Check the run, diagnose failures, verify artifacts and deliver the APK only when the maintainer explicitly asks. Never cancel a running build just because monitoring is stopped.

When the maintainer explicitly requests the APK, a successful signed ARM64 build may be delivered privately for internal device testing before the independent LGPL relink finishes, provided package identity, permanent certificate, catalog/notices, exact corresponding source, recipient kit and all checksums are verified and the matching materials are retained in restricted backup. Mark it **internal test APK — relink pending**; do not publish or promote it to a verified release until the relink succeeds. Deliver the actual standalone `.apk` directly and persist it in the maintainer's Library. If the build itself has not succeeded or any required integrity check fails, provide status and Actions URL only. Never re-sign, substitute another build, or poll CI. Check the relink only on explicit request; archive its result and update the status separately.

## Project attribution and packaging

Keep the root and overlay `HELYS-NOTICE.txt` copies byte-identical to the
Windows `Packaging/resources/LICENSE.HELYS-NOTICE.txt` resource. Maintain
`CONTRIBUTIONS.md` and the root/prepared modification notices without
removing upstream credits or altering upstream license terms. The next
versioned release must include the notice in source, Android engine and
redistribution assets, recipient kit, Windows packages, and the Credits view.
Use the prepared-tree verifier `tools/verify_helys_notice.py` before building
and after packaging with the appropriate archive arguments. Do not overwrite
previous successful release artifacts.

## GitHub = Drive backup (mandatory continuity)

GitHub is the authoritative live source and Google Drive is its independent,
owner-only recovery mirror. **GitHub checkpoint = Drive backup.** A checkpoint is a coherent, recorded
milestone or handoff, not every intermediate edit, experimental commit or
routine progress note. Every declared checkpoint (including a docs-only
checkpoint) must have a matching verified Drive backup before it is closed. Never consider a checkpoint archived
until both locations are verified. Preserve earlier versions; do not overwrite
known-good recovery packages or release artifacts.

- Capture the exact Git refs/commit IDs (full-history bundle or equivalent),
  all project documentation, the matching prepared source and CI manifest,
  and any corresponding release artifacts/checksums. If work is not committed,
  label its backup separately as WIP with its exact base SHA; it is not a
  release or part of the current GitHub tree.
- Keep signing keystore and recovery material in separate, owner-only Drive
  locations; never include private credentials in a public repo/bundle or
  source package. Retain the original permanent certificate and identity.
- Verify the local archive contents, SHA-256, Git bundle refs and Drive
  metadata/checksum; periodically restore to a fresh directory, validate the
  prepared-tree manifest, and test the original signing key without publishing
  secrets. Record the exact source pin and backup outcome in the handoff.
- If Drive backup fails or cannot be verified, explicitly report the mismatch
  and stop release promotion until the backup is repaired. No CI build is
  required for backup-only or documentation-only checkpoints.

## Actor diagnostic requirement
Every new Actor operation must report attempted action, outcome/reason, timing,
quality/profile, occupancy/mesh counts and relevant resource/cache/queue/transport
evidence in existing automatic diagnostics. Counters survive bounded event-ring
rollover. Never include private paths, source pixels, recipes or secrets.
Distinguish host evidence, successful compile/sign and real handset tests.

## Helys CI location (2026-12-26)

Only the workflow on this repository's `main` is used. It is owner-dispatched only, pins exact reviewed overlay and baseline release hashes. Maintainer explicitly requires ONE workflow run and ONE job, named Build + LGPL Relink + Sign. In that job independently rebuild from the archived recipient kit into a fresh source/dependency directory and a fresh Gradle user home with no build-cache reuse; verify both LGPL markers before permanent signing. Keep production credentials in the protected `helys-signing` environment, expose them only to the final signing step, never repository files, build/relink steps, push/PR workflows or logs. Public Actions artifacts are visible. On 2026-12-26 the maintainer explicitly approved public delivery of the sole permanent-signed installable APK in the INSTALL-APK artifact, after build, independent LGPL relink and all signing/package checks. Never upload an installable debug candidate or an encrypted envelope masquerading as an APK. Do not equate public test artifact delivery with a tagged stable release or handset acceptance. See BUILD.md.
