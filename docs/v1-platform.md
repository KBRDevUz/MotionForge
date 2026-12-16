# MotionForge 1.0 preparation — development source

The current source is a platform foundation, not a published 1.0.0 release. The [Alpha.8 candidate](releases/0.1.0-alpha.8.md) can be published only after its exact-commit SDK and Windows release gate passes. The final 1.0 release remains a separate milestone; interactive and distribution issues below remain open.

## Source changes
- Single interactive editor per user, local file-open forwarding, visible startup splash and no unsolicited updater popup.
- Always-present Home, Home preferences (including controls), update and marketplace buttons, About/licensing links; editor Home/Resume keeps the active project.
- Prisma conversions use `Projects/prism/prism-*` rather than the input's directory. New projects default to `Projects/saved`. A marked import workspace is removed on confirmed close/reset or successful Save As after its complete content has been copied; failed saves keep the working files. Crash recovery remains enabled. Explicit custom saved-project paths remain supported.
- Native ZIP projects are opened as unsaved imports; missing external assets are reported together while available resources continue loading. Missing models cannot be recreated from paths alone.
- Prisma importer now preserves project dimensions and chooses the first visible authored camera in source order instead of sorting by arbitrary UUID. This is a fallback when source active-camera metadata is unavailable, not a claim of matching every Prisma3D version.
- Dynamic Weather is retired from runtime drawing, lighting and UI; serialized fields remain as inactive compatibility data so historical scenes can still be loaded. Particle Studio now creates editable native emitters (plume, fall, rise, ring, random, rain/snow examples). Original MotionForge deterministic sampling and bounded reference pool use no third-party ParticleSimulation code. The native renderer and existing timeline integration render the emitted particles; a separate GPU-accelerated simulation pool is not yet implemented.
- Update checker continues to use GitHub's releases REST API and existing manifest/asset integrity validation. Release notes fetch the selected tag's `docs/releases/<version>.md` via the contents endpoint, with release body fallback and a safe GitHub-flavored Markdown viewer. Runtime never creates releases or embeds publisher credentials.
- SDK 6.0.0 native CLI and API 6 support signed isolated DLL/EXE worker actions, dependency/conflict resolution, two registered provider services (completed RGB output and editable particle emitters), exact per-project pins, version retention, explicit rollback and safe mode. SDK 1–5 formats remain compatible. No unrestricted DLL loading in the editor, full GPU renderer, custom timeline or total conversion. See [current platform](sdk-platform-v6.md) and [website source](https://github.com/KBRDevUz/MotionForgee).

## Required before 1.0 publication
- Windows native compile, single-instance + shell forwarding, cold startup and Home settings QA; check both DX11/OpenGL.
- Visual comparison with complete original (private) Prisma3D and Mine-imator projects, including camera, material inheritance, texture and audio, keyframes, save/reopen. No private projects or assets stored in this branch.
- Verify workspace cleanup after discard, failed save, save/reopen, and recovery; inspect existing portals, project archive compatibility and missing-resource behavior.
- Verify new particle presets during timeline playback, scrub, save/reopen and actual rendered frames, plus plugin install/update/remove/disabled/offline flow and Pages publication.
- Check exact-commit Setup, portable ZIP, checksums, update manifest, update installation, and unresolved third-party redistribution issues in LICENSE_AUDIT.md.
- Verify SDK 6 native worker compilation/AppContainer restrictions and SDK 4 legacy runtime generation, project profile save/reopen, timeline/history, physics, render-output image/PNG, environment, audio and appearance integration in the real editor. Future extensions to asset imports, multi-track operations and scoped IPC require review; no unrestricted native executable plugin loading in the editor.


