# MotionForge roadmap

> **SDK 6.0.0 update:** Kernel, native isolated DLL/EXE actions, signed packages, dependency resolution and two limited providers are in current source; see [implementation and remaining gates](docs/sdk-platform-v6.md). Earlier phases below are historical roadmap context, not current implementation status. Full renderer, timeline and workspace replacement, migrations, events and total conversion remain planned.


This is a **proposed development direction**, prepared from the audited native architecture and the project owner's stated goals. It is not a release schedule, a funded commitment or a list of existing features. No application changes are authorized or implemented by this document. Current capabilities and evidence levels belong in [FEATURES.md](FEATURES.md).

**Baseline:** main [`a7a51232`](https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585), 15 December 2026, including the updater merged through [PR #5](https://github.com/KBRDevUz/MotionForge/pull/5). Release and end-to-end update validation remain separate gates. The native GML → CppGen → C++/Qt architecture is retained as the planning foundation; a Rust rewrite is not a prerequisite.

## Priorities and sequencing

| Phase | Proposed outcome | Why it comes here | Evidence required before calling it complete |
| --- | --- | --- | --- |
| 0. Provenance and validation | A documented, reproducible and legally reviewed release candidate | New features cannot resolve missing distribution permissions or unverified runtime behavior | Resolved license/asset findings, exact dependency/build records, native build evidence and a real-project test matrix |
| 1. Stabilize current integrations | Predictable imports, animation, weather, physics and cameras | Existing systems provide the highest-value compatibility work | Round-trip save/reopen, undo/redo and reference-frame checks for the supported subsets |
| 2. Improve creation workflows | Better scene/model/timeline/material editing in the existing editor | Reduces friction without assuming another application's full feature set | Editing operations integrated with native history, selection, resource lifetime and serialization |
| 3. Extend architecture carefully | Documented extension and asset-management interfaces | A plugin label is not a substitute for a stable API and compatibility policy | Versioned extension contracts, limits, failure isolation, permissions and migration tests |
| 4. Broaden rendering and interoperability | More validated output quality and import/export options | Depends on trustworthy scene evaluation and resource handling | Measured performance, reference images, documented format subsets and licensing clearance |
| 5. Explore AI-assisted creation | Optional assistance for user-directed creative tasks | Depends on stable editor commands and explicit data handling | Opt-in behavior, previewable edits, undo, provider/data disclosures and tested failure handling |

No dates or performance promises are assigned. The maintainer should approve a concrete scope and acceptance criteria before each implementation effort.

## Phase 0 — Establish release confidence

### Provenance and distribution readiness

Resolve the inherited-code permission questions and the exact binary/source/asset obligations in [LICENSE_AUDIT.md](LICENSE_AUDIT.md). Record the license and source origin for each shipped dependency, shader, font, icon, bundled tool and asset category. Confirm relevant commercial, source-disclosure and relinking obligations for the exact configurations used. Preserve existing license terms; do not select a blanket project license as a shortcut around unresolved upstream rights.

The proposed output is a reproducible component inventory and a reviewed distribution decision, not a new ownership claim. A private engineering build can continue while this work is investigated; publishing or changing repository visibility remains a separate decision.

### Build and runtime validation

Keep translator checks, native compilation, packaging integrity and interactive runtime validation as separate gates. Test a representative existing native project on Windows x64 using the intended Direct3D/OpenGL paths, with actual output images, save/reopen and undo/redo checks. Track failures by source revision and environment. Validate macOS/Linux builds and required graphics capabilities before advertising those platforms as supported.

An installer signature, update signature or distribution channel should be introduced only after its trust model, keys, rotation/revocation and release permissions are defined. Existing checksum verification must not be described as an independent publisher signature.

## Phase 1 — Stabilize the features already added

### Import compatibility

Expand a rights-cleared fixture corpus for Blockbench and Prisma3D. Cover supported version boundaries, nested pivots, parent transforms, geometry, UVs, textures, materials, cameras, lights, audio, animation curves and skin deformation. Distinguish parser success, conversion success, native load/save success and visual parity. Include malformed and oversized inputs and verify that failed conversions leave source files unchanged.

For Blockbench, separately scope any additional interpolation/clip behavior, event channels, Molang evaluation, controller semantics, plugin geometry or texture timing. None of those follow automatically from accepting `.bbmodel`. For Prisma3D, investigate unsupported media, projection, material/shader and animation-mixer behavior with real fixtures and documented evidence. A native Prisma3D exporter or round-trip workflow needs its own format contract and tests.

### Weather, physics and cinematic controls

Validate weather sampling while scrubbing in both directions and during multi-sample exports. Test ground coverage/wetness alongside lighting and native material settings. Any extension from the built-in ground to arbitrary meshes should define the needed surface data and performance limits first.

Validate primitive physics bakes against the displayed scene and native history. Rotational dynamics, oriented collision shapes, deforming colliders, articulated joints, cloth or ragdolls require explicit solver and authoring work; they are not implied by the current distance-chain feature. Preserve deterministic baking and editable-keyframe behavior where appropriate.

For cameras, validate native path/tracking combinations, parented rigs, late-updated targets, shadow/culling consistency and projection squeeze across viewport/export. Improve preset editing and preview only after the existing transformations have reference tests.

### Updates and data compatibility

Exercise the integrated updater's authenticated GitHub checks and Windows Credential Manager under a real Windows account, then perform a full update between two compatible versions. Test interrupted downloads, cancellation, custom-file conflicts, settings migration, recent projects, external asset references and rollback. Schema changes need explicit migration/version policies; retaining an old directory does not by itself prove every new-version project remains compatible with an older application.

### Rig, shader and secondary-motion integration gates

Native experimental FK/IK, weight painting math, shader material definitions and deformable hair/cloth/chain simulation primitives exist, but are not a released visual editing workflow. Before claiming broad mob compatibility:

1. Add native bone/mesh adapters and explicit bind/inverse-bind matrices for Minecraft, Blockbench and Prisma3D source variants.
2. Validate independent rigs for biped, quadruped, winged, many-legged and arbitrary custom hierarchies, using real model files and reversible conversions.
3. Add an editor paint brush with per-vertex coloring, undo/redo, resource copies and a safe file format.
4. Integrate IK/FK handles, pole-vector and joint limits into the timeline, with rotation-space keyframes and deterministic export.
5. Bind hair strands to moving head/scalp bone matrices; support multiple strand sections, self-collision proxies, stable bends and renderer mesh updates.
6. Add cloth surface deformation and material/texture UV output, live previews and controlled baking to editable animation.
7. Connect shader presets to DirectX/OpenGL GPU programs with documented material settings, fallback modes and device reset validation.
8. Prove old project round trips, memory limits, importer behavior, GUI startup and Windows/GPU rendering before promoting prototype status.

## Phase 2 — Improve the creation workflow

| Proposed area | Work appropriate to the current architecture | Acceptance criteria |
| --- | --- | --- |
| Unified Minecraft scene editor | Make imported and native objects behave consistently in selection, hierarchy, transforms, history and resource lookup | Identical editing/save semantics for supported object types; clear diagnostics for unsupported data |
| Advanced model editing | Extend native geometry/pivot/UV editing deliberately rather than claiming the complete Blockbench toolset | Editable topology/UV operations with defined limits, undo/redo and native serialization |
| Animation timeline | Improve curve/keyframe manipulation, clip organization and predictable interpolation | No silent changes to existing key timing or hierarchy; regression tests for fractional frames and project tempo |
| Character and rigging tools | Strengthen the existing articulated-part/IK workflows and imported skin authoring/evaluation | Clear distinction between part bending, bone transforms, skin weights and physics; pose/save/playback reference tests |
| Materials and textures | Unify missing-resource diagnostics, texture/UV inspection and supported material mapping | Explicit color/alpha/normal conventions and repeatable viewport/export results |
| Asset management | Make resource paths, dependencies, import bundles, relinking and cache cleanup understandable | Projects can be moved or packaged under a documented policy without silently losing dependencies |

These are proposed workflow improvements. The presence of an importer does not mean its source application's full modeling, UV, rigging or material editor has been implemented.

## Phase 3 — Design extensions before promising plugins

A future plugin or extension system needs a deliberate boundary around editor commands, scene data, import/export providers and UI contributions. The current Qt plugin/dependency mechanisms are not evidence of an end-user MotionForge extension API.

Define an API version policy, resource ownership, thread rules, undo transactions, compatibility checks, failure handling and filesystem/network permissions before loading untrusted extensions. Decide whether extensions are data-driven, translated scripts, native modules or isolated processes. The choice should follow measured needs and maintenance constraints, rather than assuming a runtime scripting engine is already present.

A minimal first acceptance target is one documented sample extension that can be enabled, disabled, upgraded and removed without corrupting a project or leaving unmanaged resources. Security and license review are part of that proposed feature's implementation criteria.

## Phase 4 — Rendering, performance and export

Improve rendering through measured, scene-specific work. Capture a baseline with exact hardware, driver, graphics backend, resolution, sample settings, scene and source revision. Preserve output correctness while investigating caches, resource loading, CPU work and GPU passes. No numerical speedup should be advertised until a reproducible comparison supports it.

Advanced shadows, reflections, lighting, materials and post-processing are possible areas for investigation. Distinguish screen-space effects from full-scene ray tracing and from a path tracer. Additional graphics backends or platform support require new engineering and validation, not merely a build-script label.

For exports, document the existing image/video/native-format pipeline first. Consider additional interchange formats only with a scoped data model covering units, axes, transforms, animation, skinning, materials, cameras, lights and resource packaging. FBX, OBJ, glTF, Minecraft Java/Bedrock-specific output and native Prisma3D round-trip support must not be advertised until their individual implementations and licensing requirements are verified.

## Phase 5 — Optional AI-assisted creation

Possible future tools include user-directed scene assistance, animation suggestions, camera staging or help with supported import diagnostics. These are product proposals, separate from the AI assistance used to develop this repository.

Any implemented tool should show what it intends to change, operate through native undoable commands, preserve original assets, and clearly explain when data is sent to an external provider. Local/cloud execution, retention, consent, cost, attribution and output limitations require explicit design. The project should not claim that generated material is automatically original, legally cleared or suitable for redistribution.

## Roadmap governance

Maintain one evidence-backed status for each feature: supported behavior, partial implementation, import-only support, planned work or **UNVERIFIED**. Link completed claims to implementation, tests and any required runtime evidence. Update [FEATURES.md](FEATURES.md), [ARCHITECTURE.md](ARCHITECTURE.md), the relevant workflow guide and [LICENSE_AUDIT.md](LICENSE_AUDIT.md) together when a feature changes their conclusions.

The project creator/maintainer sets priorities and accepts changes; contributors and AI-assisted tools can help implement and review them. This roadmap neither reattributes upstream work nor establishes a promise that every proposal will ship.
