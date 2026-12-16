# Editor integration map (SDK 6.0.0)

SDK version, manifest schema, C ABI v1 and MFW1 protocol are unchanged. The native worker sends a bounded response; the host resolves context, validates action fields, obtains approval and applies the native operation. Internal functions below are source references, not callable SDK entry points.

| Target | Where users find it | Input snapshot | Reply | Actual change | Host reference |
|---|---|---|---|---|---|
| camera | Editor → select one unlocked Camera → Extension Studio | selected.camera.* | frame offset values; declared channels | Native camera keyframes / lens properties | plugin_sdk_apply |
| timeline | Editor → select one compatible unlocked timeline → Extension Studio | selected.timeline.* | frame offset values; declared channels | Native transform/bend keyframes | plugin_sdk_apply |
| camera-effect | Editor → select one camera-effect timeline → Extension Studio | selected.camera-effect.<effect>.* | frame; matching effect + channels | Selected effect keyframes, not arbitrary new effects | plugin_sdk_apply |
| material | Editor → select one material-capable timeline → Extension Studio | selected.material.* | frame; declared material channels | Tint, opacity and supported material value keyframes | plugin_sdk_apply |
| light | Editor → select one light-capable timeline → Extension Studio | selected.light.* | frame; declared light channels | Supported color and strength keyframes | plugin_sdk_apply |
| environment | Editor → select Environment timeline → Extension Studio | selected.environment.* | frame; declared environment channels | Sky, light, fog and supported wind values; retired weather not revived | plugin_sdk_apply |
| physics | Editor → select one eligible unlocked timeline → Extension Studio | selected.physics.* | field name value | Existing physics profile; baking remains separate | plugin_sdk_apply |
| audio | Editor → select one unlocked audio timeline and one editable keyframe → Extension Studio | selected.audio.* | field volume / pitch | Existing audio keyframe values | plugin_sdk_audio_apply |
| render | Editor → Render extension / Extension Studio | render.* | field name value | Native project render settings; no custom GPU pipeline | plugin_sdk_render_apply |
| particle | Editor → select an existing particle spawner → Library properties → Extension Studio | project.frame, project.tempo; selection snapshot | field color, rate, lifetime, speed, spread, size, opacity, radius | Creates an editable native .miparticles asset via the existing importer | plugin_sdk_particle_extensions |
| ui | Home → Extension Studio (installed settings contributions); Editor → Extension Studio (project-pinned native actions) | numeric snapshot for native profile | field palette roles; manifest ui object | Theme colors, density and approved shortcuts only | plugin_sdk_ui_activate |
| tool | Editor → Extension Studio | project.frame, project.tempo, selection.count, supported snapshot fields | report value | Displays a numeric report, no scene edits | motionforge_plugin_choose |
| render-output | Editor → export still image or PNG sequence → provider picker | render + bounded project context | field RGB matrix / gamma | Transforms completed RGB frames; no raw GPU, viewport or encoded video | motionforge_plugin_render_begin |

## What developers can and cannot change

- Declare an action in manifest.json; choose target, ID, capabilities, channels and effect where required. Use `mf::Request::get`, `mf::Reply::frame`, `field` or `report` in C++. A valid reply still needs the correct selection and project pin.
- See [channel registry](sdk/channels.json), [provider registry](sdk/extension-points.json) and [native SDK](sdk-native.md). The map is also available in [JSON](sdk/editor-map.json).
- Do not call internal functions directly across the worker boundary. Raw GPU renderer replacement, arbitrary injected native UI widgets, arbitrary native code in the editor process, scene enumeration, custom format registration and persistent events are not supported.
- Pyroclast Bridge is a separate source plugin for the existing emitter service. It uses an Apache-2.0 upstream wind formula, sampled at the playhead. It does not replace DX11/OpenGL or implement Pyroclast's volumetric smoke.

## Example: editor-to-code trace

```cpp
// camera target: channels ["fov"], transition "linear"
out.frame(0, {r.get("selected.camera.fov", 60)});
out.frame(24, {40});
```

The user selects a camera, opens Extension Studio, chooses the action and approves the result. The host inserts native FOV keys. Open the camera timeline to see/edit them; Undo/Redo and save/reopen use standard editor behavior.

```cpp
// particle target; particle_mode "rising", provider particle.emitter
out.field("color", 0x909098);
out.field("rate", 36);
out.field("lifetime", 8);
out.field("speed", 12);
out.field("spread", 3);
out.field("size", 2.4);
out.field("opacity", 0.68);
out.field("radius", 2);
```

Select a particle spawner → Library properties → Extension Studio. The host validates the fields, translates the reply to a native .miparticles asset and imports it only after approval. No plugin-specific renderer is installed or executed. Existing native particles do not require a plugin.

## UI design

Home now has a compact navigation rail on wide windows; narrower windows retain all major destinations in compact buttons. Extension Studio exposes a search list, details, actual target and source type. ReUI's open component patterns inform spacing, hierarchy and surfaces; no React dependency or ReUI Pro block was copied. Existing editor themes and plugin palette contracts remain compatible.

Windows visual, worker and GPU testing is outstanding for this redesign. The Alpha.7 release predates these changes.

## Workspace UI contributions

A signed SDK 6 resource can bind toolbar and Extension Studio entries to a declared native action and pass validated modal values as `ui.<id>`. See [Workspace UI](sdk-workspace-ui.md) for supported targets and exact host source.
