# Issue #14 — Alpha.6 draft regression review

This is an implementation and focused-test record, not a release certification. It follows [issue #14](https://github.com/KBRDevUz/MotionForge/issues/14). The owner-requested build pause remains active.

## Changes

- The extracted source tree is allowed to be inside the conversion output; case-insensitive exact paths and unique basenames are resolved within that tree. Old generated conversion snapshots cannot compete with a standalone source's media or referenced clips.
- Audio resources are registered once by canonical file path. Linked audio is processed before orphan media. A missing reference can be explicitly associated with a bundled asset; declining leaves an editable unassigned track. The chooser caches decisions and is bounded to 24 prompts. Unlinked assets remain available to assign manually, without invented clip timing.
- Native audio playback and seek offsets use the same pitch-aware source-seconds calculation, exclude expired clips and guard zero-length data. Actual decoder readiness and playback require runtime QA.
- Both startup surfaces expose Mine-imator, Prisma3D and Blockbench source workflows. Project opening preserves the unsaved-project guard; asset insertion uses native import. No second browse for the converted scene is introduced.
- Rainbow geometry uses the daylight anti-solar 40–42 degree cone, with horizon clipping and liquid-moisture/cloud gates. Residual ground wetness is only a humidity proxy. Particle caches incorporate effective temperature.
- The updater retries authenticated asset errors on their validated public download URL instead of requesting anonymous API JSON as binary. Existing credential scope, byte-size checks and checksum validation remain.

## Three review passes (2026-12-16)

1. Source and data-flow audit: Prisma paths/resources, native project import and startup routing, clip playback, weather/sky, updater, installer and recovery contracts. Fixed the regressions listed above.
2. Focused importer, audio, weather, work-camera, serializable-channel, installer and recovery tests: passed. The owner-supplied private Prisma reference bundle was opened and checked via the repository's C++ document, geometry and animation parsers.
3. Expanded regression checks: passed the production GML integration checks (264 unchanged old value IDs; 278 total channels; 40 registered feature scripts; 89 static UI labels; 12 native bridges), 46/46 project-flow scenarios, 7/7 installer contract tests, 13 loading/fullscreen action scenarios, 90 native interface-scale combinations, cinematic/work-camera checks, weather/climate/rainbow/audio timing checks, rig/secondary-motion/physics tests and document/geometry/animation/skin tests.

Private reference structural results (no project, media, or private file names are included in the repository):

| Entry / parser result | Count |
| --- | ---: |
| Project documents | 1 |
| Object documents | 14 |
| Animation clips | 19 |
| PNG files | 11 |
| MP3 files | 2 |
| Other archive entry | 1 |
| Camera component records | 4 |
| Material records | 75 |
| Animation channels in the clip documents | 346 |
| Animation keys in the clip documents | 7,144 |
| Tagged audio placements | 1 |
| Document/geometry/animation parser failures | 0 |

A synthetic Qt scene-conversion regression was added for nested/case-mismatched audio paths, stale snapshots, repeat references, explicit mapping, declined mapping and unlinked sound assets. It remains **unexecuted** on this environment, which lacks Qt development headers and the full native dependency toolchain. The Qt shell-open test also could not compile here because its Qt headers are unavailable. The other focused checks above ran in a Linux source snapshot, not in the Windows editor.

## Still required before issue closure or release

- Build the exact reviewed commit and test original `.prisma`, `.proj`, and `.pobject` scenes in the Windows editor: editable texture/normal/color material inheritance, audio decoding and timing, camera pose and motion against source renders, native save/reopen, shader/effect render parity.
- Actual DX11/OpenGL frames, camera/user-input validation, rainbow/cloud/fog coexistence, rain/snow/hail, surface accumulation and seasonal changes. Precipitation collisions are still limited to the built-in ground plane; arbitrary model/terrain surface accumulation is not verified or implemented by this review.
- Native Qt converter, live updater download (public and authorized private release), real Windows installer upgrade/uninstall and recovery dialogs.
- Resolve inherited-source and dependency redistribution rights in LICENSE_AUDIT.md; the exact-release-commit artifact gate must pass before publishing.

Keep issue #14 open pending these checks. No build, merge, tag or release was initiated for this review.
