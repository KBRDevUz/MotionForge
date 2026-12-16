# MotionForge programmable Extension SDK 4 (development draft)

> **Legacy SDK 4 VM compatibility:** SDK 6 still accepts bounded numeric VM packages. These interfaces are not the native C ABI. SDK 6 retains exact older project pins when the matching verified publisher/version is retained; an update alone need not invalidate a pin. See [current native SDK](sdk-platform-v6.md) and [migration guide](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/migration).


SDK 4 is not an application release. It adds an original, bounded numeric interpreter to the SDK 1–3 data contract. The build/release guards are unchanged.

## Runtime and package

Release asset: `motionforge-plugin.mfplugin` (UTF-8 JSON, schema/API 4). `runtime.modules` has up to eight named source modules; `runtime.actions` declares named native target contributions. Source languages:
- `mfs-1`: .mfs stack instruction source.
- `js-subset-1`: .js numeric subset (let, assignment, if/else, while, return;, arithmetic, comparisons and intrinsics). No full JS, TypeScript, Python, Java, Rust, Lua, C# or WASM runtime. Any language may generate supported modules outside the host.

`PluginRuntime.hpp` compiles both syntax forms to a bounded program. No OS, heap objects exposed to source, file/network/process access, dynamic evaluation, external DLL, raw engine handles, GPU APIs or arbitrary host calls. Source, lexical/syntax depth, instruction/step, stack/local, numeric, output-field/frame and package limits are independent. Runtime locals are ephemeral. Read-only public snapshots are copied before dialogs; absent values trap. Host input and output names are verified when installing the package. Output is independently validated by `PluginCatalog.hpp` before GML receives it. Engine context is rechecked at commit.

See [runtime contract](sdk/runtime.json), [native channels](sdk/channels.json), [examples](sdk/examples) and the [website source and publishing docs](https://github.com/KBRDevUz/MotionForgee/tree/main/docs). The site validator performs syntax/capability preflight without executing arbitrary source.

## Project isolation

`PluginProjectProfile.hpp`: schema 1, exact ID/version/SHA-256 pins (maximum 128), saved under `project.motionforge_plugins` as an encoded JSON string by normal project serialization, including recovery backups. New/legacy projects default to no project pins; built-in particle presets and explicit local preview remain available. Installation is global, but editor visibility and execution require a globally enabled package with an exact pin. Missing/disabled/mismatched packages never auto-install or execute. Valid project metadata can select an already installed pin but does not grant permission to automatic execution. Each code action requires explicit consent and generated native scene edits require explicit apply confirmation.

Home Marketplace supports explicit local SDK 2–4 installation. Local origin is identified separately; a local developer package cannot silently overwrite a marketplace ID. Checksum changes invalidate old pins, even if the version text is the same. Project Plugins controls which exact installed package is selected. Project reset clears pins and the runtime snapshot; code/action dialogs check project revision. Save/reopen restores pins without executing code. UI appearance applied from a project is transient; global static appearance is still managed from Home. Original native scene edits remain independent of installed packages.

## Native integration

| Runtime target | Output and host transaction |
|---|---|
| camera, timeline, camera-effect, material, light, environment | Program-generated native keyframe rows; compatible track/effect/channel, interpolation, bounds and conflict checks shared with SDK 3 |
| physics | Program-generated complete 11-field profile; native history, explicit bake |
| render | Program-generated bounded sparse 23-field profile; native history and sample invalidation |
| audio | Program-generated volume/pitch on exactly one selected native sound keyframe; original resource and timings preserved |
| particle | Program-generated native emitter via Particle Studio |
| ui | Program-generated twelve-role palette, validated contrast, approved native shortcuts; session-only for project code |
| tool | Numeric report; no scene mutation |
| render-output | Per-completed-image bounded RGB transform and gamma stage |

The render-output stage is independently selected by the user for a still-image or PNG sequence export in the full edition; no runtime code executes without an explicit selection. The provider receives an export-start snapshot and per-image frame and dimensions. `PluginRenderOutput.hpp` transforms native RGBA8 bytes, preserves alpha and uses bounded identity defaults. Native `Surface::ToImage` and QSaveFile perform atomic output. Failure stops export without silently writing the unfiltered replacement or a success toast. No trial watermark bypass, arbitrary paths, custom GPU shaders, mesh rendering, viewport, encoded-video or complete 3D backend replacement. No auto extension on native startup, project open/save, or continuous editor frame events.

## Verification

- `g++ -std=c++17 -Wall -Wextra -Werror tools/systems/test_plugin_runtime.cpp -o /tmp/mf-runtime-test && /tmp/mf-runtime-test`: native compiler, VM budgets, unsafe-input rejection and RGB transform tests.
- `g++ -std=c++17 -Wall -Wextra -Werror tools/systems/test_plugin_contract.cpp -o /tmp/sdk-contract && /tmp/sdk-contract`: native contract.
- `node tools/systems/test_plugin_runtime_examples.js`: execute exact documented source examples in the standalone native VM and check generated data with representative context.
- `node tools/systems/test_plugin_sdk_plan.js`: mocked GML planning and mapping (not native rendering/history replay).
- `test_plugin_catalog.cpp` exercises native Qt manifest/project-pin/adapter validation when Qt5 dev headers are available.
- Website Node semantic tests and structural schema checks.

Before release: Windows C++/GML generation and compile, exact project save/reopen plus recovery, plugin pin mismatch/disable/remove, local dev installation, cancellation, runtime execution and undo/redo, DX11 and OpenGL still/PNG export and pixel comparison with alpha, output provider failure/cancellation, full/trial behavior, particle and UI QA, license gate. The isolated worker, complete renderer and AI provider APIs are still future work.
