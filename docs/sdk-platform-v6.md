# MotionForge Plugin Platform SDK 6.0.0 — implementation and audit

**Merged development source, Windows x64 only.** CLI package 6.0.0; plugin API and native manifest schema 6; native C ABI v1 and MFW1 protocol 1; application VERSION 0.1.0-alpha.7. Earlier published Alpha.6 targeted 3290ec53795c694bc64964899c0ae60696628ad7, before this SDK implementation. This candidate is subject to the exact-commit [Alpha.7 release gate](releases/0.1.0-alpha.7.md); publication does not establish real Windows AppContainer or GPU QA. This phase extends the existing editor rather than replacing it; it is not MotionForge 1.0.

## Architecture map

| Existing subsystem | Source and ownership | SDK 6 integration / limits |
| --- | --- | --- |
| Startup, windows and native bridge | C++/Qt application; GML app_startup and app_event_step; CppGen translates GML and uses gml.json for native signatures | Approved plugin package and management requests; safe-mode option. Main lifecycle remains core-owned. |
| Editor shell, inspectors, timeline, viewport | GmProject scripts and objects; existing GML native command path | Native reviewed actions for keyframes, selected material/light, camera effects, audio, physics, appearance. No custom workspace/widget or timeline replacement. |
| Scene/object storage and undo | Existing GML object, asset and project model | Existing validated commands create native editable content; ownership and undo remain core-controlled. No raw process pointers. |
| Project persistence | project_save_project / project_load_project, PluginProjectProfile.hpp, Gml/PluginFunc.cpp | Exact ID/version/digest pins; retained version lookup; unknown profile text preserved; status warning. No plugin-defined serialization or migration execution. |
| Render pipeline | C++ surface/readback, DX/OpenGL renderers; GML export_start / render_save | Native render.output selects a validated RGB matrix and gamma for completed still and PNG sequence. Not a GPU alternative. |
| Particle Studio | Core GML emitter and native validated particle preset path | Registered particle.emitter providers create editable built-in emitters. No replacement solver. |
| Asset/import/export | Existing Mine-imator, Prisma3D, Blockbench code and project asset loader | No general importer/exporter registration in this phase. |
| Settings and marketplace | Qt plugin management, QSettings, reviewed HTTPS GitHub Pages registry | Enable/disable, filters, update channel, details, diagnostics, rollback. Keep existing settings/VM compatibility. |
| Native execution | PluginNative.hpp, PluginArchive.hpp, native host, C ABI, worker/job/AppContainer | Signed archives, bounded protocol, separate host. Explicit invocation, no arbitrary DLL in editor. |
| Build/release | Existing CMake/CppGen, Windows workflows, setup and portable packaging | The Alpha.7 candidate requires SDK source tests, the Windows exact-commit build and package/installer checks before automated publication. Interactive GPU QA remains pending. |

## Kernel and compatibility

`PluginKernel.hpp` contains pure resolution logic independent of UI, filesystem, or worker execution. `PluginPlatform.hpp` validates native SDK 6 metadata and maps existing contracts to permission and provider registration. `PluginCatalog.hpp` accepts SDK 6 native registry entries in addition to SDK 1–5.

The native ABI stays `mfplugin_run_v1` and the protocol stays MFW1. SDK 5 native archives remain valid under their original manifest; SDK 5 settings remain static JSON. SDK 1–4 legacy commands retain their existing behavior. SDK 6 is native-only. No project opens third-party executable code automatically.

- Extension: validated actions, no provider registration.
- System: at least one implemented provider; priority -100 through 100; deterministic ranking by priority, plugin ID and provider ID.
- Total conversion: intentionally rejected until a real replaceable shell and all necessary project compatibility paths are available.
- Compatibility: app numeric version interval [min, max), explicit prerelease eligibility, supported API interval.
- Dependencies: required dependency must be present, enabled, compatible and project-pinned; optional dependency is used for ordering when eligible. Conflicts block both, and cycles or downstream cycle-dependent packages are blocked. Do not auto-download dependencies.
- Permission list exactly matches supported actions; permissions never grant unrestricted filesystem, network or execution.
- Resolve eligibility separately by installed state versus per-project exact pins. Dependency order is deterministic; no artificial lifecycle hooks execute.

## Actual provider call sites

| ID | Selection | Host behavior | Fallback |
| --- | --- | --- | --- |
| render.output | Still/PNG-sequence export dialog (explicit provider or highest priority) | Signed worker runs once at export start; validated RGB matrix/gamma cached and applied to actual completed RGBA8 images. No alpha/geometry/depth/path change. | Built-in output can be selected; failed provider cancels export rather than silently writing a different image. |
| particle.emitter | Particle Studio (explicit provider or highest priority) | Signed worker generates bounded numeric fields validated by host and used to create editable emitter. | Built-in emitter presets. |

Machine-readable [extension points](sdk/extension-points.json) and [native manifest SDK 6 schema](sdk/native-manifest-v6.schema.json). The executable validators also enforce references, unique IDs, range ordering and permissions not expressible in the structural JSON schema.

## Transaction and recovery model

- Verified native bytes reside in Plugins/NativePackages/ID-SHA.mfplugin. Active records are plugin-ID.json; history records are Versions/ID/SHA.json. A QLockFile protects install/update/rollback/prune; QSaveFile commits data before active record switch. Retain the previous version and allow explicitly selected verified rollback.
- Reader verifies archived bytes/signature and record identity. Legacy static packs keep their bytes in the record. Invalid records are excluded, and diagnostics report the errors.
- Explicit prune protects the active record and the current open project's exact pin; other project files are not indexed. Uninstall may render other projects' pins unavailable. Installation enforces a 4 GiB aggregate storage budget, with a reserve for temporary atomic writes, and 64 retained records per ID. No automatic cleanup of failed-transaction orphan archives yet.
- Project data stores identity, version and hash only. An installed publisher must match retained version's publisher. Exact prior versions can still run if retained and globally enabled. Unknown saved profile text is preserved rather than erased. No implicit selection or migration of a plugin.
- Safe mode prevents plugin contributions and restores built-in appearance. `--safe-plugins` forces session safe mode. Diagnostics store last worker state/error/time/duration in settings.ini; invalid record/dependency resolution statuses are calculated on inspection. This is not persistent worker scheduling or automatic crash recovery.

## Developer workflow

Read [native package details](sdk-native.md), [complete CLI reference](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/cli), [public API reference](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/api) and [migration guide](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/migration); install SDK 6 CLI from this source:
```powershell
npm install -g ./tools/mfplugin-cli
mfplugin create WarmGrade --language cpp --template render-provider --id studio.warm-grade
cd WarmGrade
mfplugin doctor --host "C:/Program Files/MotionForge/MotionForge.exe"
mfplugin build
mfplugin validate
mfplugin keygen
mfplugin package
mfplugin inspect motionforge-plugin.mfplugin
mfplugin install motionforge-plugin.mfplugin --host "C:/Program Files/MotionForge/MotionForge.exe"
```
Templates: tool, camera, render-provider, particle-provider, audio. The CLI generates matching native C++ code and manifests; the compiler must produce Windows x64 PE. C ABI/EXE protocol may be implemented in another compatible compiled language but only C++ scaffolding is supplied. Use `mfplugin registry-entry` to produce metadata for a real GitHub release; never publish private keys.

`mfplugin enable|disable|uninstall ID --host ...` and `mfplugin test ID --action ACTION --host ...` create data-only requests for explicit confirmation by MotionForge. Test uses synthetic numeric context and validates the returned action without changing a scene. CLI process launch alone is not proof that the management action succeeded.

## Verification and completion gate

Standalone checks: kernel dependency/range/pin/conflict/cycle/priority/safe-mode tests; canonical archive and signature/tampering/path/PE-header checks; actual C++ ABI invocation and MFW1 parsing, including generated templates; existing GML preflight and channel contracts. These do not establish Windows compilation, valid Windows PE execution, process isolation, or actual rendered frame results. No Windows x64 AppContainer, DX11/OpenGL, setup/update, template projects, interactive project reopen or plugin manager QA has been performed by these tests.

Remaining: additional actual interfaces for commands, scene components, timeline/animation engines, raw GPU/viewport, asset and importer/exporter registration, project serializers, custom panels/workspaces/widgets, persistent plugin lifecycle/events, transactional settings/schema migrations, AI services, automatic crash rollback, performance benchmarks and total conversion. Do not add manifest categories or APIs without their actual host call site, security boundary, failure handling and tests. Inherited-source/redistribution licensing remains a release concern.

## Optional workspace UI (development)

Signed native plugins can declare editor toolbar buttons and modal forms without changing the SDK 6 ABI. See [Workspace UI](sdk-workspace-ui.md) for the layout contract, native inputs, and host integration. Not present in Alpha.7.
