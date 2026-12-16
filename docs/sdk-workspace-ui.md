# Workspace UI · SDK 6 (development source)

The optional `ui/layouts/workspace.json` resource makes a signed native SDK 6 plugin visible inside the editor without changing the manifest, C ABI, or `MFW1` worker protocol. Existing plugins remain compatible. Alpha.7 does not include this host surface; it is in the workspace draft PR.

## Build an example

```sh
mfplugin create LensStudio --language cpp --template workspace
cd LensStudio
mfplugin build
mfplugin validate
mfplugin keygen
mfplugin package
mfplugin install motionforge-plugin.mfplugin --host MotionForge.exe
```

Install and explicitly pin the plugin in the open project. Select one unlocked camera, then click Lens Studio in the editor toolbar. If it does not fit in the toolbar, open Extensions and select the workspace entry. The host displays the custom form; after Continue, it asks for execution approval and reviews the generated native clip before applying. Cancel applies nothing. Save the project to retain the pin and resulting keyframes. Native actions do not run on Home or while the UI is being drawn.

## Contract

The resource's schema is 1, independent of the SDK API version (6). Maximum 32 KiB, 12 buttons, 3 toolbar buttons per package, 16 controls per modal, 12 options per select. The editor displays up to 3 toolbar buttons overall when space allows, ordered by plugin ID and resource order. All compatible workspace entries remain reachable via Extension Studio. Each button has unique `id`, `label`, `placement` (`toolbar` or `workspace`), and `action` matching a declared native action of the same signed package. `modal` is optional; without it the action goes to normal approval.

Modal options: `title`, `description`, `columns` (1 or 2), `size` (compact or wide), `submit`, and `controls`.

| Control | Properties | Worker input |
|---|---|---|
| heading / text | label | none |
| separator | type only | none |
| number | id, label, min, max, default, step; finite within ±1,000,000 and up to 3 decimals | `ui.<id>`, double |
| switch | id, label, boolean default | `ui.<id>`, 0 or 1 |
| select | id, label, options, default (zero-based index) | `ui.<id>`, index |

Numeric inputs are transient, not persisted. IDs are lowercase ASCII with digits/hyphens after the first letter. C++ handlers use `r.get("ui.duration", 24)`. Worker output still has to satisfy declared action/channel bounds; the host checks exact pinned digest, project revision, selected object/playhead, and safe mode before applying. Text is displayed literally. The layout cannot request network/file access, load HTML/JS/QML, or create arbitrary in-process widgets. It cannot bypass the AppContainer worker or review.

Supported targets: camera, timeline, camera-effect, material, light, environment, render, audio, physics, ui, tool. Particle and render-output provider actions retain their dedicated entry points; they are not valid workspace button targets. For theme palettes, use the existing UI action contract; custom modal control layout is independent of the palette.

- [Layout schema](sdk/workspace-v1.schema.json)
- [Example layout](sdk/examples/workspace.json)
- Host source: `CppProject/Plugins/PluginWorkspace.hpp`, `CppProject/Gml/PluginFunc.cpp`, `GmProject/scripts/toolbar_draw/toolbar_draw.gml`.
- CLI validation: `tools/mfplugin-cli/workspace.js`.
- Windows interactive validation remains pending. The development worker protocol is tested separately from the Windows host.
