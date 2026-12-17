# Workbench Studio — editor, timeline, materials, rendering and lighting

This extends the editing-studio draft; **no new SDK ABI, release, or installer change**.

## Editor and timeline

- A compact identity card identifies the selected object/type, animated/locked state, or multiple selection. Expand/collapse all enabled inspector categories on a sufficiently wide dock.
- Transform group actions (copy, paste, reset, zero reset, scale-link, bend mode) wrap below the heading on narrow panels. Checkbox/radio, meter, scrollbar and color picker surfaces use the shared theme primitives.
- Resource list shows the selected file's name and actual size when it has a local project file.
- Timeline overview is shown when dock height permits. Its visible-range rectangle, marker ticks and playhead use the real timeline extent. Drag to pan without changing the playhead. The Fit button uses the existing zoom limits (0.25–32); very long timelines may not fit fully within those bounds.
- Existing search, hierarchy, selection, visibility/lock, waveform, keyframe/marker and Bézier controls are retained. Track identity stripes indicate light/camera/audio/environment or an explicit color tag. This is not yet a full docked multi-channel value-graph editor.

## Material Studio

Select one unlocked surface-capable object, open **Material Studio** in its Material inspector. The modal supports opacity, roughness, metallic, emissive, base color, diffuse/packed material/normal map thumbnails and explicit texture selection or reset to the object default. Apply writes native timeline values and normal project resources, not a separate renderer. Cancel never applies the changes. Current viewport rendering provides the actual visual result after Apply. Map-driven materials need material maps enabled in the render settings; scalar values may be overridden by a mapped surface. Glass remains translucent rather than a ray-traced refractive implementation.

### `.mfmatreial` portable format (spelling intentional)

The format is UTF-8 JSON with schema `motionforge.material`, integer version 1, numeric fields `alpha`, `roughness`, `metallic` (0–1), `emission` (0–10000), `color` (native packed 24-bit RGB value, red in the low byte) and `mapFormat` (0 none, 1 SEUS, 2 LabPBR). `maps` has three objects in order: diffuse, packed material, normal.

- `{"mode":"keep"}`: retain the object's assigned/default texture.
- `{"mode":"default"}`: reset the explicit assignment.
- `{"mode":"embedded","png":"..."}`: canonical base64 PNG. No paths, code, archives, or external network fetches.

Supported source images are decoded and stored as PNG, limited to 4096 pixels per side and 8 MiB per image (both input and resulting encoded PNG). The entire package must be at most 36 MiB. Invalid schema, malformed base64, out-of-range values and unsupported image data are rejected before application. Embedded textures are staged in a unique temporary directory, copied into the project's existing or private recovery workspace, and imported through the native resource history. Texture source files never get overwritten. Imported resource actions and the final material edit are separate undo entries; if one resource copy fails, no scalar/keyframe changes are applied, but already imported resources can remain in the resource list. Stock model/pack textures without an explicit standalone project image stay assigned; they aren't copied into the package. A format-only change of an explicit packed image creates a separate resource. The dialog warns if an existing assigned image cannot be embedded.

## Render progress

- Displays actual elapsed active wall time, frames completed/total and remaining, sample count and rate, output size/resolution/FPS/format, and destination.
- Uses renderer sample count and smoothed recent throughput for remaining-time estimates; elapsed excludes time spent in the stop-confirmation prompt.
- PNG sequence bytes sum successfully written frames. Video size is the actual current file length (periodic polling) and final size estimate extrapolates from completed frames; the encoder can buffer data until finalization, so those estimates are not guarantees.
- Final successful notification reports written size and elapsed time. Stop retains completed output files; an unfinished still is not saved or reported as complete. Stopping via Escape requires holding it continuously.
- Preview may be disabled while the export remains active, preserving quality.

## Lighting

- Point/spot lights support approximate Kelvin color shortcuts and Key/Fill/Rim presets with authored strength, size, specular and spot cone controls. They use the existing keyframe/history pipeline. Environment adds warm/default/cool sun color choices.
- Shadows and realistic falloff are exposed directly. No new light class or physically calibrated watts/lumens are claimed.
- Near/far projection and spotlight cone are bounded before rendering, nonnegative intensities and valid fade ranges are enforced, missing/unready gobos do not dereference invalid textures. Shadowless point lights use the same minimum range.
- Real shading depends on selected renderer; Quick mode can omit advanced effects.

## Validation

Source checks: `node tools/ui/test_workbench_studio.js`, `node tools/ui/test_editing_studio.js`, `node tools/ui/test_reui_deep.js`. Translate with CppGen (no application build). `tools/ui/test_material_studio.cpp` provides a standalone Qt Widgets format round-trip and malformed-package test for a Qt development environment.

Still required before release: native Windows Qt compilation; interactive DX11/OpenGL QA; material package apply/save/reopen/undo/redo with real textures and project fixtures; render progress and output byte checks for video/PNG/still, including cancel; test small/minimized windows and localization. New labels are English pending translation. Existing SDK version and release gate unchanged.
