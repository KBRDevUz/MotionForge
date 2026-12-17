# MotionForge

MotionForge is a Minecraft-focused desktop scene creation and animation project built on the Mine-imator / Simply Upscaled (MI SU) codebase. It retains the inherited editor, timeline and native renderer while adding selected import workflows, environmental animation, physics baking and cinematic camera controls.

**Project creator and integration lead:** Khamroqulov Doniyor (**kbrdev**), as identified by the project owner and the repository's attribution. **Repository owner and current maintainer account:** [KBRDevUz](https://github.com/KBRDevUz). These roles describe MotionForge's direction and stewardship; they do not imply authorship or ownership of every inherited component. See [About](ABOUT.md) and [Attribution](ATTRIBUTION.md).

## Experimental rig and shader APIs (Alpha.2)

The Alpha.2 source also contains an **experimental native tool API** for future rigging, shaders, mesh weights and secondary motion. It is **not** a finished editor feature:

- C++ FK skeleton evaluation, IK/FK blending with position targets and an optional two-segment pole, and topology-independent initial skin weights.
- CPU 4-influence weight painting primitives and skin-vertex transforms.
- Procedural pinned hair/chain strands and cloth grids, deterministic position-based motion, gravity/wind and primitive collisions.
- Basic shader material presets (vanilla/smooth/stylized) and validated material parameters.

The native `motionforge_rig_evaluate(string)` entrypoint accepts bounded JSON requests, but there are no integrated visual paint brushes, live rigging handles, skin animation editors, production hair/cloth render meshes or new GPU shader packs in this release. These are infrastructure **for later features**, not a promise of full mob compatibility. See [the rig and shader technical guide](docs/rig-shader-secondary-motion.md).

## MotionForge 1.0 preparation

See [the current draft scope, testing and release gates](docs/v1-platform.md). The public [MotionForge website and plugin SDK source](https://github.com/KBRDevUz/MotionForgee) contains the marketplace and registry contracts. [Plugin SDK 6.0.0 development source](docs/sdk-platform-v6.md) extends the [SDK 5 native format](docs/sdk-native.md) and separates signed native DLL .mfplugin archives (isolated plugin host; optional EXE compatibility) from .mfsettings static JSON packs. It includes dependency/conflict resolution, two real registered providers (completed RGB image output and editable particle emitters), version history, manual rollback, per-project pins, safe mode, diagnostics, an mfplugin CLI, explicit action execution via AppContainer, and SDK 1–5 compatibility. Native Windows execution and GPU integration still require real Windows QA; no unrestricted DLL loading.

## Development status

MotionForge is an **early integration project**. The current development source version is read from [`VERSION`](VERSION); This source is the [Alpha.10 release candidate](docs/releases/0.1.0-alpha.10.md), retaining SDK 6 and adding the [Workbench Studio](docs/workbench-studio.md), [editing tools](docs/editing-studio.md) and [model tracking camera](docs/camera-tracking.md). [Alpha.9](docs/releases/0.1.0-alpha.9.md) is the preceding candidate; [Alpha.8](https://github.com/KBRDevUz/MotionForge/releases/tag/v0.1.0-alpha.8) is the previously verified release tag. Check [GitHub Releases](https://github.com/KBRDevUz/MotionForge/releases) for successful publication of this candidate; its exact-commit automated gate does not establish full interactive Windows QA. Windows x64 is the supported packaging target; macOS and Linux paths are unverified.

This documentation audits default-branch commit [`a7a51232`](https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585) on **15 December 2026**, including the GitHub updater merged through [PR #5](https://github.com/KBRDevUz/MotionForge/pull/5). Automated importer/system/updater tests and GML translation have passed for the audited source tree. Four narrowly scoped compilation/exit repairs were subsequently integrated, and Windows [run 49449597114](https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114) successfully compiled, linked, installed and packaged commit `894de2ff`, including clean `--version` exit, Windows x64, embedded-icon and ZIP checks. Full desktop interaction, graphics-backend parity and real-project compatibility require separate validation. Exact build evidence and its limits are recorded in [Architecture](ARCHITECTURE.md#validation-and-platform-status).

See the [Alpha.3 release notes](docs/releases/0.1.0-alpha.3.md) for Prisma import, media-path, texture-resource, camera and weather changes, the [Alpha.2 notes](docs/releases/0.1.0-alpha.2.md) for the preceding update, and [GitHub Releases](https://github.com/KBRDevUz/MotionForge/releases) for actual Windows downloads. A source branch or green unit test does not by itself establish that a new binary release has been published. Repository access remains subject to its existing visibility and permissions.

The repository was private and had no published MotionForge tags or releases when this audit began. A successful compilation or private CI artifact does not establish permission to distribute the application. **Public distribution is not cleared by this audit:** inherited-code permissions and dependency/asset compliance have unresolved findings in [LICENSE_AUDIT.md](LICENSE_AUDIT.md).

## What is implemented

The following capabilities are supported by source code and focused tests, within the documented limits. This list is not a claim of complete compatibility with another application.

| Area | Current implementation | Important boundary |
| --- | --- | --- |
| Scene animation | Inherited Minecraft scene objects, hierarchy, keyframes, cameras, lighting, audio and renderer workflows | Most of the editor and engine are inherited; current desktop behavior still needs application QA |
| OBJ / GLB mesh import | Editable native geometry, UVs, base color, normal and material maps with per-part timeline properties | Static meshes; GLB skins, morphs, animation clips and compressed extensions are not imported |
| Blockbench import | Convert selected `.bbmodel` geometry, textures, hierarchy and one numeric animation clip into editable native objects | No embedded Blockbench editor, Molang runtime, animation-controller engine or general plugin compatibility |
| Prisma3D import | Inspect and convert supported project/container/object/clip data, including selected geometry, materials, animation, cameras, lights, skinning and resolved audio | Partial compatibility; unsupported data is retained or diagnosed, not automatically reproduced |
| Particle extensions | Original native particle editor and editable .miparticles; signed plugins can contribute emitters | Custom particle simulator and built-in extra presets removed; legacy weather values remain readable |
| Physics baking | Gravity, primitive sphere/AABB collisions, static obstacles and distance-linked chains baked into editable position keyframes | Translational, bounded solver; no cloth, soft bodies, contact torque or articulated ragdolls |
| Cinematic cameras | Native camera paths/tracking, movement presets, deterministic shake and projection squeeze | Squeeze needs matching desqueeze; no claim of complete optical lens simulation |
| Export preview | Persisted controls for showing or hiding the export preview | No published numerical performance gain is asserted |
| UI scale and fullscreen | Auto, 75%–300% manual scale, reset to 100%, shared layout/render/input sizing, saved preferences and F11 fullscreen | Applied size is reduced to fit the main window; the loading card and native update dialog follow the editor theme; Windows GUI checks remain separate |
| Project recovery | Snapshots of unsaved scenes, checkpoints before opening/importing, a recovery chooser, checked restore workspaces, atomic native project writes and a native error/restart dialog | Snapshots retain scene JSON; external assets are copied when restoring, not versioned with every snapshot. Changes after the latest snapshot can be lost; see the recovery guide |
| GitHub updates | Integrated Stable/Beta checks, verified Setup for installed copies, separate version folder for portable copies | Full Windows credential, authentication and end-to-end migration validation remains unverified; alpha releases are offered through the Beta channel |
| Windows installation | Per-user Setup, Uninstall.exe and optional Open with registrations for ten native/import formats | Fixture install/uninstall passed on Windows; full editor-payload validation is separate. User data folders are retained, existing default applications are not changed |

See [FEATURES.md](FEATURES.md) for implementation statuses, evidence, supported extensions and limitations. The detailed guides cover [Prisma3D](docs/prisma-import.md), [Blockbench](docs/blockbench-import.md), [OBJ and GLB](docs/mesh-import.md), [weather](docs/dynamic-weather.md), [physics](docs/physics.md), [cinematic cameras](docs/cinematic-camera.md), [UI scale](docs/ui-scale.md), [project recovery](docs/recovery.md), [Windows installation](docs/windows-installation.md) and [updates](docs/updating.md).

## Relationship to other tools

**Mine-imator / MI SU is the code foundation.** The initial MI SU import reused an exact upstream source tree and preserved its ancestry. MotionForge extends that implementation rather than constituting an independently rewritten engine.

**Blockbench is an import-compatibility target.** MotionForge's converter reads a supported subset of `.bbmodel` data. That does not mean Blockbench itself, all of its tools or its plugins are included.

**Prisma3D is an import-compatibility and workflow target.** MotionForge implements adapters for observed native data structures. It does not embed the Prisma3D application or promise complete scene, video, shader or round-trip equivalence. Whether any adapter contains externally derived expression must be assessed separately from its filename or AI-assisted origin.

## Technical foundation

The production application combines **GameMaker Language (GML)** editor logic with **C++17** native components. **CppGen** translates the GML project into generated C++; **CMake** builds the executable with **Qt** and the native graphics, media and archive dependencies. Direct3D 11 and OpenGL rendering paths are present. The full dependency usage and platform boundaries are documented in [ARCHITECTURE.md](ARCHITECTURE.md).

Existing native formats such as `.miproject`, `.miobject` and `.mimodel` are retained. `GmProject/Mine-imator.yyp` is the inherited internal project name, while the native application target is `MotionForge` / `MotionForge.exe`. The present tree contains no Rust application runtime; early Rust experiments in repository history do not describe the current architecture.

## Windows hardware requirements (provisional support baseline)

The values below are support targets, not benchmark-measured requirements. Performance varies substantially with scene complexity, render samples, resolution and imported assets.

| Component | Minimum target | Recommended for animation |
| --- | --- | --- |
| OS | Windows 10/11 x64 | Windows 11 x64, current graphics driver |
| CPU | 64-bit dual-core | 6-core or faster |
| RAM | 4 GB | 16 GB or more |
| GPU | Direct3D 11 feature-level 11_0 or desktop OpenGL 4.3 | Dedicated GPU with 4 GB+ VRAM, updated driver |
| Storage | Space for Setup, application, project/assets and render output | SSD; 10 GB+ free for working projects, more for video |
| Display | 1280 × 720 | 1920 × 1080 or higher |

Setup enforces Windows 10+ x64 and checks installed physical RAM (3.5 GiB usable for nominal 4 GB). Inno Setup checks available space for the actual package. GPU/driver capability is checked by the native graphics initialization, not guessed by Setup; real GPU support and the recommended target require Windows QA. New installations default to `%LOCALAPPDATA%\Programs\MotionForge`. A detected installation is updated in its own folder; existing project/config/custom data files are preserved. See [installation](docs/windows-installation.md).

## Development and verification

Use [BUILD.md](BUILD.md) for the inherited/native build process and dependency setup. `CppProject/` is the native CMake project; `CppProject/Generated/` is translator output, not the authoritative place to edit application logic. [AGENTS.md](AGENTS.md) records repository development conventions.

Focused suites cover importer conversion, weather/camera math, physics and serialization contracts. The Alpha.6 historical release added project-name preservation, bounded resource relinking, climate-driven mesh snow coating and source-matched DX11 shader caching. Current 1.0 preparation retires Dynamic Weather; The custom Particle Studio runtime and presets are removed; original particles and the SDK 6 emitter bridge remain. See [follow-up QA](docs/qa/prisma-resource-snow-regression.md) for the validation boundary. See [Issue #14 regression review](docs/qa/issue-14-regression.md) for the Alpha.6 draft source checks, private reference parser results and remaining Windows QA. Clean CppGen translation checks GML parsing and resolution. A complete native build is another gate; neither of those gates alone verifies interactive editing, GPU output, authentication, every external codec or arbitrary third-party projects. No hardware-independent speed claims or invented benchmarks are made.

## Documentation

| Document | Purpose |
| --- | --- |
| [ABOUT.md](ABOUT.md) | Identity, purpose, creator profile and evidence boundaries |
| [FEATURES.md](FEATURES.md) | Detailed feature/status matrix and practical limits |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Source structure, execution flow, renderer, dependencies and platforms |
| [LICENSE_AUDIT.md](LICENSE_AUDIT.md) | Provenance, applicable licenses and unresolved distribution questions |
| [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) | Preserved existing notices and additional component attribution |
| [ATTRIBUTION.md](ATTRIBUTION.md) | Creator, upstream authors, contributors and AI-assisted development |
| [ROADMAP.md](ROADMAP.md) | Proposed future work with prerequisites and acceptance criteria |
| [SDK 6.0.0 platform](docs/sdk-platform-v6.md) | Kernel, native providers, package security, CLI, project pins and remaining QA |
| [Developer documentation source](https://github.com/KBRDevUz/MotionForgee/tree/main/docs) | Full native API, CLI, security, migration and example guides |

## Licensing and attribution

This README does not assign a new license to MotionForge or to inherited material. A license file for one dependency or shader does not license the whole application. Existing third-party notices remain applicable, and public availability of an upstream repository is not itself a general redistribution grant. Consult [LICENSE_AUDIT.md](LICENSE_AUDIT.md) before any public binary/source distribution or commercial offering.

Original Mine-imator is credited to **David Andrei and its contributors**; the Simply Upscaled codebase is associated with **YogaindoCR and its contributors**. Their code, artwork and other contributions retain their own provenance and terms. MotionForge is not presented as an official release of Mine-imator, Blockbench, Prisma3D or Minecraft, or as endorsed by their authors.

## Legacy SDK 4 compatibility

The legacy SDK 4 format runs bounded numeric MotionForge Script and a JavaScript syntax subset embedded in `motionforge-plugin.mfplugin`. A plugin can calculate dynamic native keyframes, profiles, particle emitters, UI palettes and numeric tools. Each project stores exact ID/version/SHA-256 pins, and a separately selected RGB transform provider can modify completed still images and PNG sequence output. SDK 1–3 remain compatible; unrestricted code, full 3D backend replacement, encoded-video processors and AI model workers are not implemented. See the [runtime integration guide](docs/plugin-runtime.md), [machine contract](docs/sdk/runtime.json) and [extension platform roadmap](docs/sdk-platform-roadmap.md). Read the [legacy integration guide](docs/plugin-sdk.md) and [developer website source](https://github.com/KBRDevUz/MotionForgee/tree/main/docs). This is draft implementation, not a released or Windows-validated feature.

### ReUI-inspired workspace and developer mapping

See [editor integration map](docs/editor-integration-map.md) for each public action, where it appears, what it changes, and what remains unavailable. The SDK version and native ABI are unchanged.

### Workspace UI extensions (development)

SDK 6 native plugins can define editor toolbar buttons and custom modal controls in a signed resource. See [Workspace UI and CLI template](docs/sdk-workspace-ui.md). Windows interactive QA is pending; these changes are included in the Alpha.10 candidate.

### Native editor UI refresh

See [ReUI-inspired editor surfaces and responsive timeline](docs/reui-editor.md) for the native component updates and source test command. Interactive Windows validation is pending.
