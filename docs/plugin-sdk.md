# Extension SDK 3 — native integration (development draft)

> **Compatibility reference for legacy SDK 1–3 and static settings.** The current native developer CLI is SDK 6.0.0 / Plugin API 6. For real native code see [current platform](sdk-platform-v6.md) and [developer documentation](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/sdk). New static settings use SDK 5 .mfsettings; earlier JSON examples remain compatibility samples.


This document describes the original SDK 1–3 data contract, retained by SDK 4. For bounded programmable source and project-scoped activation see [SDK 4 runtime integration](plugin-runtime.md). The MotionForge 1.0 branch is still a Draft PR. Windows C++/GML generation, interactive DX11/OpenGL render and project persistence QA are release gates, not claimed results.

## Architecture

1. Marketplace reads the GitHub Pages registry and validates stable IDs, release versions, capabilities and HTTPS hosts.
2. It downloads only the fixed release asset, checks size and SHA-256, parses the SDK 1–3 schema, checks every contribution and atomically stores the validated package. SDK 1 particle presets remain supported. A publisher repository change under an installed ID is blocked.
3. Extension Studio filters enabled SDK 2/3 contributions by native editor context. Camera effects also need the exact existing effect type. The user confirms a plain-text description. Local developer preview accepts an explicitly chosen bounded JSON file using the same validation; it is transient and not installed.
4. `motionforge_plugin_choose` serializes a normalized validated command into the C++/GML bridge. The plugin never supplies a callback, path, script, pipeline code, or numeric enum ID.
5. `plugin_sdk_apply` rechecks the object's identity, selection, locks, supported native channels, physics eligibility, frame counts and timeline conflicts before writing anything.
6. `action_plugin_sdk_clip` inserts ordinary native keyframes. Its history stores only the created positions and stable channel values for exact Undo/Redo; original keyframe objects, resources and hierarchy remain intact. Physics profiles update the native settings array in one history entry. Baking and chain linking remain explicitly invoked native actions.
7. Preview/export and project serialization consume normal native scene data. Removing a plugin never removes previously applied scene data.

## Contract

[Machine-readable channel map](sdk/channels.json) is the public list of 89 supported clip channels, 11 physics fields, 23 render fields, 2 audio fields and 12 UI palette roles. It corresponds to `CppProject/Plugins/PluginContract.hpp` and `GmProject/scripts/plugin_sdk/plugin_sdk.gml`. Public names are stable, even if engine enum IDs change.

- SDK 3: schema 3, api_version 3, kind editor-extensions, eleven capabilities. New release asset `motionforge-plugin.mfplugin` is plain UTF-8 JSON. Authoring languages are unrestricted, but no language runtime is loaded.
- SDK 2: schema 2, api_version 2, kind editor-extensions, exact capabilities array.
- Maximum 256 KiB, 32 combined contributions, 16 channels per clip, 128 rows, at most 3600 frames from the marker. Frame offsets start at 0 and strictly increase.
- Transform clips are local-position/rotation offsets, scale multipliers, or absolute bend. Camera FOV and lens squeeze are absolute. Material and effect properties are absolute; colors are #RRGGBB and normalized to the engine's packed color.
- One selected, unlocked, compatible track. An occupied interval or incompatible constraint refuses the whole operation. Unlisted channels copy the evaluated starting pose. Existing keys are preserved, but interpolation adjacent to newly inserted keys can change.
- Physics profiles require all 11 settings, eligible root bodies and the native bake length limit. The profile does not itself bake or simulate, change links, or replace existing animation. When invoking the native bake, all enabled bodies participate, including unselected colliders.

See [SDK reference and sample manifests](https://github.com/KBRDevUz/MotionForgee/tree/main/docs), including the browser-local semantic validator, schemas, channel ranges, publishing and troubleshooting. Site source and application contract must stay synchronized. SDK 3 public registry listings must wait until a compatible editor release.

## SDK 3 native extensions
- Environment: one environment track; 24 native channels, the existing clip transaction and native save/reopen. No retired weather simulation.
- Render: 23 sparse project fields, explicit read/write dispatcher, one history entry, renderer sample invalidation. Effect toggles and renderer selection are separate native settings.
- Audio: exactly one selected existing sound key on an unlocked audio track; bounded volume and pitch only; no resource changes.
- UI: global twelve-role palette, base/density, up to six approved action shortcuts. Installed exact ID/version/command is persisted only on user confirmation; local preview is transient. On reset, built-in theme selection, disabled/removed or changed installed version, restore native base after resync. No project mutation or arbitrary widget injection.
- The C++ parser and site semantic validator reject unknown fields, old API versions using new capabilities, out-of-range data, invalid contrast, and unapproved action names.
- Particle contributions are still installed via Marketplace and opened in Particle Studio (local Extensions preview covers commands).

## Validation

Available standalone checks:

- `g++ -std=c++17 -Wall -Wextra -Werror tools/systems/test_plugin_contract.cpp -o /tmp/sdk-contract && /tmp/sdk-contract`
- `node tools/systems/test_plugin_sdk_plan.js` — production GML preflight functions executed with mocked editor state; not a native editor test.
- `g++ -std=c++17 -fPIC -Wall -Wextra -Werror tools/systems/test_plugin_catalog.cpp $(pkg-config --cflags --libs Qt5Core) -o /tmp/sdk-catalog && /tmp/sdk-catalog` — requires Qt5 development headers.
- Website test: `node docs/test-sdk-validator.js` in MotionForgee.

Release QA must verify actual Windows native code generation and compilation, conflict/cancel/undo/redo, save/reopen after plugin removal, selected-object filtering, native render output for camera FX and materials, physics bake after profile application, particle presets and plugin installation/update/offline behavior. Keep build/release workflow guards paused until authorized.

## Not implemented by SDK 3

Automatic callbacks, arbitrary shaders, model/texture imports from plugin assets, custom audio processing, dynamic code, native DLLs, IPC, arbitrary UI widget injection and multi-track transactions. These require separately reviewed capability boundaries and host APIs. Do not advertise these as already supported.
