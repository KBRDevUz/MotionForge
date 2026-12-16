# MotionForge extension platform — stable service roadmap

> **Current SDK 6.0.0 status:** The native isolated worker and dependency/provider resolver are implemented in merged source, with Windows integration QA pending. The tables below describe the earlier SDK 4 baseline and staged goals: do not treat unimplemented rows as API endpoints. See [current architecture](sdk-platform-v6.md).


Goal: make extensions a first-class part of the editor instead of letting packages access implementation details or unrestricted process memory. This is an architecture and staged implementation proposal, not a list of supported APIs. Existing SDK 4 runtime services are described in [plugin-runtime.md](plugin-runtime.md).

## Service ownership and boundaries

- **Host/core** owns the scene, GPU/graphics context, file dialogs, resource lifetimes, project serialization, history, subscription entitlement and editor UI.
- **Plugin catalog** owns identity, explicit installation, checksum validation, API/version negotiation, global permission state, project-specific pinning and enable/disable.
- **Runtime** executes supported numeric code under budgets, returns typed proposed operations, and cannot reach raw OS or engine handles.
- **Transactions** validate target identity, data bounds, conflicts and user authorization before a single logical edit. Native project data remains usable after plugin removal.
- **Future isolated workers** should use a versioned typed IPC contract, explicit capability grants, cancellation, timeout, memory/CPU limits, error isolation, allowlisted IO and revocation. Do not load DLLs or arbitrary Python/Node executables in the editor process.

| Service family | SDK 4 implementation | Next contract to implement |
| --- | --- | --- |
| Project lifecycle | exact project pins, safe save/reopen metadata | explicit per-project grants, schema migration, plugin-owned namespaced data |
| Scene and object graph | selected native channel snapshots | stable object handles, object create/delete, hierarchy, reference validation |
| Timeline, keyframes | generated clip preflight, Undo/Redo | atomic multi-track transactions, key editing, markers, interpolation plugins |
| Camera/work camera | native camera clips | custom camera controllers, procedural constraints without input drift |
| Materials/texture | native color and surface channels | safe texture slots, imported assets, material nodes |
| Lights/environment | editable native channels | typed scene environment/weather providers, volume support |
| Physics | complete native rigid-body profiles | independent solver providers, colliders, constraints, simulation cache |
| Particles | programmable emitter profiles | per-particle module API with bounded workloads |
| IK/FK and rig | no runtime solver | bone/constraint read/write, rig solver providers, weight painting transactions |
| Geometry/modeling | no runtime mesh mutation | typed validated meshes, topology/UV and import/export adapters |
| Asset/import pipeline | native import remains host-owned | declared file extensions, content validation, isolated importer service |
| Audio | sound keyframe volume/pitch | sample processing, mixer slots, bounded offline audio providers |
| Render settings | native profile application | pipeline descriptors, feature negotiation and lifecycle |
| Render output | RGB stage on still/PNG output | additional color/LUT stages, encoded-video export API, preview comparison |
| Complete 3D renderer | not implemented | separate renderer provider interface: immutable scene snapshot and asset references; capability negotiation (DX11/GL/CPU), progress/cancel, frame/depth outputs, resource and GPU ownership, fallback explicitly selected by user |
| UI/theme | runtime palettes/density, native shortcuts | declarative custom dock panels and layout, structured controls/actions and safe accessibility |
| Tools and commands | named numerical code actions | typed tool arguments, progress, settings forms, structured results and history transactions |
| Keyboard/input | no general plugin bindings | scoped command IDs, conflict resolver, accessibility settings |
| Preferences | global installed enable flag | namespaced schema-validated configuration, secret references outside files |
| Media/export | still/PNG output provider | declared export formats, encoder provider, import asset permissions |
| AI/inference | numeric tool actions only; no model runtime | isolated model/provider workers, per-project permission, approved user-selected scene snapshot, local/remote provider negotiation, key vault, explicit consent before data transfer, user-reviewed scene mutations |
| Events/automation | explicit invocation, explicit per-export frame hook | opt-in lifecycle hooks with quotas, safe scheduler and reentrancy guards |
| Marketplace | checksum, identity, local installs and pins | publisher trust/signatures, compatibility ranges, dependency solver and rollback |
| Diagnostics/testing | standalone runtime tests and validation | structured errors, sandbox audit, deterministic fixtures, Windows GPU and integration suite |

## Compatibility and release gates

Do not mark planned services as implemented until the runtime host, actual engine connection, documented contract and tests exist. Avoid breaking SDK 1–4 packages. For executable extension evolution, add a separately reviewed worker protocol and explicit capability permissions before exposing full general programming languages, AI models, third-party renderer binaries or networking. Ensure licenses and redistribution rights before shipping dependencies. A user may author plugins in other languages, but SDK 4 executes only its two bounded source forms.

A replacement renderer needs a real scene-to-frame pipeline (geometry, textures/materials, cameras, lights, animation, shadows, safety and resource lifetime); the current color-output provider is only a post-render stage. Do not advertise full backend replacement yet.
