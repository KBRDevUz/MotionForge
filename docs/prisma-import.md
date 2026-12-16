# Prisma3D import

MotionForge prepares supported Prisma3D content as a native `.miobject` scene with a `.mimodel` mesh resource, editable timelines, and retained source data. Import Asset and drag/drop recognize `.prisma`, `.proj`, `.pobject`, `.pclip`, and ZIP bundles containing native documents. Native ZIP detection runs before the generic ZIP importer; an ordinary ZIP without Prisma documents continues through the existing ZIP workflow.

The implementation reads both observed Prisma3D generations. It is a compatibility importer based on supplied files, not a complete specification of every Prisma3D release. Decoder, converter, curve, and skin-matrix tests establish structural and numerical behavior. Full application playback, GPU shading, camera framing, and visual parity with Prisma3D still require native renderer QA.

## Import a project or object

1. Use **Import Asset**, or drop the source file into MotionForge.
2. MotionForge identifies the Prisma3D format and converts it directly without a Yes/No prompt or a second file/folder chooser.
3. MotionForge writes a uniquely named `<source-name>-MotionForge-*` bundle under the configured Projects folder at `Projects/prisma3d/`, regardless of the process working directory. No second output-folder chooser is shown. Keep the bundle and its dependencies together.
4. The prepared `.miobject` continues through the normal asset insertion and history path. Inspect the resulting hierarchy, scrub the animation, and review `motionforge-conversion-report.json` for approximations or unresolved content.

An archive should contain one `.proj`, or, when no project exists, one `.pobject` or one `.pclip`. Ambiguous bundles are rejected rather than selecting an arbitrary document. For a standalone `.proj` or `.pobject`, keep the original referenced assets and subdirectories next to the document. Dependency resolution remains inside that document's directory. A standalone object does not contain the owning project's complete material table, so unavailable material definitions use reported fallbacks.

The low-level archive extraction API remains available for diagnostic tools, but the regular Import Asset flow now imports an editable native scene automatically. Unsupported or ambiguous sources are reported without silently extracting unrelated ZIP content.

A standalone `.pclip` creates animation target folders identified by source IDs. It does not contain the original meshes, materials, or complete hierarchy, and it does not automatically bind to a previously imported rig. Use the matching project for reconstruction of the original scene; the clip's unresolved paths remain available for inspection.

## What the scene importer handles

| Source feature | Native result and practical boundary |
| --- | --- |
| Scene nodes and hierarchy | Source IDs, names, parent relationships, local transforms, visibility, and hidden nodes are retained. Transform properties can contain JSON strings or typed MessagePack maps; preflight and conversion use the same property decoder. A modern shared object is merged by ID; live project-root properties take precedence over asset defaults. Cycles and ambiguous duplicate IDs are rejected. |
| Polygon geometry | Legacy nine-field and modern eleven-field meshes, indexed positions, per-corner UVs, material slots, and polygon normals. Concave polygons use bounded ear-clipping triangulation. Degenerate or self-intersecting faces are skipped and counted; nonplanar faces are diagnosed. UV seams retain their original position index for skinning. |
| Coordinate conversion | Source Y-up coordinates become native Z-up coordinates: `(x, y, z) -> 16 * (x, z, y)`. The reflected basis reverses triangle winding. Local scale, rotation, and inverse bind matrices use the matching basis conversion. |
| Bones and skinning | `PBone` hierarchy, four influences per source position, ordered `skinBones` references, and inverse bind matrices become native mesh skin data. The renderer's `isSkinned` flag controls each instance; a shared mesh containing bind data can still be used statically. The runtime resolves enabled joint parts and updates deformation from their timeline transforms. Imported PBone joints appear as **Bone: ...** entries in the MotionForge timeline, whose transform handles can pose existing weights; this is *not* a weight-paint brush or a new hair/cloth solver. Missing or incompatible enabled joints produce a diagnostic and retain source geometry. Renderer parity remains unverified. |
| Transform animation | Legacy embedded property curves and modern referenced `.pclip` tracks for position, Euler rotation, and scale. Hermite tangents, constant/step tangents, and clamp/loop/ping-pong evaluation are implemented. Curves are sampled at the destination project's tempo. |
| Materials | Per-material mesh children preserve diffuse texture, UVs, color, alpha, available normal map, roughness/glossiness, metallic value, unlit/emissive approximation, filtering, and culling. Supported color, alpha, roughness/glossiness, and metallic animation becomes editable material timelines. Shader equivalence is not claimed. |
| Cameras | Perspective cameras, field of view, source output size, transform animation, and camera metadata. Imported cameras default to **Use project render size**, so MotionForge project/export resolution changes apply; the original Prisma width/height remain in camera metadata and in the editable native camera dimensions. FOV uses the native 1–170° range and reports clamping. Orthographic settings are retained and explicitly reported as unsupported projection metadata by the converter. |
| Lights | Point and spot lights, color, intensity, applicable range/angle curves, and source metadata. Spot `Angle` is interpreted as full cone FOV, constrained to the native 1–150° range, and explicitly flagged for visual verification. Directional sources become broad-range editable point lights with an approximation warning. Source `Shadow` controls are retained without assuming their numeric value is a native boolean or shadow strength. |
| Audio | A resolved `PAudioClipTag` produces a sound resource and native audio timeline with volume and the understood start/trim data. Unassociated audio files physically present in an imported archive are also exposed as separate sound resources for manual timeline assignment. Files truly omitted by the Prisma export cannot be reconstructed; restore those from the source project and re-import. Complex clip placement and synchronization need visual/audio QA. |
| Text and primitives | Serialized text meshes import as geometry. The observed procedural plane creates a unit XZ plane using its segment counts; its original dimensions are inferred and a warning is written. Other procedural generators and editable text/font behavior are retained as metadata. |
| Sky, other components, video | Original files and component properties remain available. Sky/environment equivalence, unknown behaviors, and video-texture playback are not implemented. Video is preserved as an asset. |

The material converter clamps native color/alpha ranges and maps glossiness to roughness. HDR colors, Prisma-specific shaders, specular-map packing, transparency ordering, and lighting can therefore differ. Missing or undecodable textures use a white fallback; an unavailable optional normal map is omitted. These conditions are reported, and the original available asset is preserved.

Numeric JSON resource references must be integral and within the exactly representable range of the JSON reader. Fractional or unsafe numeric IDs are rejected instead of being rounded onto a different resource; large string IDs remain lossless. Generated resource, template and timeline IDs are checked for uniqueness.

Native skinning uses an immutable rest buffer and a separate buffer/cache for each instance. It transforms per-corner normals with the weighted inverse transpose, falls back to a deformed face normal for singular cases, and refreshes tangents, bounds, and picking structures. Imported timelines set `scale_local: true` for local `T * R * S` order and `scale_resize: false` to retain inherited nonuniform scale/shear. Those flags survive save/load and history operations. Their mathematical behavior is covered by focused tests; editor rendering and duplicated-instance playback still need application QA.

## Animation timing and fidelity

Legacy curve times are source frames and are divided by the source FPS. Their tangents are converted to value per second. Modern clip times are already seconds. The editor passes `app.project_tempo` as the destination FPS, so changing the destination tempo changes sampling density without intentionally changing source duration. The native conversion API uses the source FPS when its destination argument is zero.

The importer evaluates source curves and writes native keys at destination frame boundaries, omitting redundant constant samples. Source Hermite/step values are reproduced at those samples; native interpolation between sampled frames is linear and can differ at subframe times. Timestamp tolerance accounts for the precision of each serialized float32 value and is bounded by neighboring keys. Endpoint recognition happens before loop/ping-pong wrapping, so an intended final frame does not jump to the first key because of float rounding. Genuine samples outside the endpoint window still wrap normally.

Node and material animation targets use separate namespaces, even when their source IDs are identical. The source component and supported scalar count determine which native values receive a channel. A channel with keys but no applicable output property is reported as unmapped rather than counted as imported. Wholly keyless source records are counted separately as `emptyAnimationChannels`; they do not create artificial static keyframes or unsupported-animation warnings. The report accounts for every record as `sourceAnimationChannels = mappedAnimationChannels + unmappedAnimationChannels + emptyAnimationChannels`.

The last destination frame is derived from each clip, placement, key and project endpoint using its recorded timestamp precision. Float32 rounding alone does not add an extra final frame; a genuine float64 subframe endpoint still extends the timeline to the next destination frame. The 36,000-frame limit is checked after this precision resolution. Reports retain the raw source duration.

All observed placed clips are considered. The supplied modern references use global source key times. Offset, speed, repetition, root-motion/path, and blending fields are not fully established: their complete records are retained, and unverified modifiers are diagnosed instead of being applied as guessed offsets. Multiple clips targeting the same property are not a full Prisma3D animation mixer. Nonzero weighted-key extensions are evaluated using an inferred Unity layout and receive a diagnostic; the supplied files only establish mode-zero behavior.

## Bundle and diagnostics

The generated directory contains the prepared `.miobject`, any `.mimodel` and decoded textures it references, and these records:

| File | Purpose |
| --- | --- |
| `content/` | Archive contents, or a snapshot of the selected standalone document plus dependencies used by conversion. Source files are not modified. |
| `motionforge-prisma-manifest.json` | Archive/document inventory, source filename, prepared filename, and conversion state. |
| `motionforge-conversion-report.json` | Node/triangle/keyframe/skin/media counts, timing, missing resources, skipped faces, and coded warnings. |
| `motionforge-source-metadata.json` | Source node IDs, settings, material/component properties, and clip-reference/path metadata for follow-up compatibility work. Complete original records remain in `content/`. |

`conversionPrepared: true` means native files were written successfully. `sceneImported: false` is deliberately written by the conversion phase: the bundle is not proof that the editor loaded, rendered, or saved the scene. The existing asset loader performs insertion afterward. Preserve the whole generated bundle while its external resources are referenced.

Review `clamped_native_value` for camera/light limits, `spot_angle_interpretation` for the unverified source cone convention, and `light_shadow_control_preserved` for source shadow controls. `unmapped_animation_components` identifies extra unsupported scalar curves; `unmapped_animation_target` identifies a parsed channel that no converted timeline consumes, such as an unused material.

Open the generated **`.miobject`** to import the complete scene. Its dependent `.mimodel` has neutral part transforms because source poses and joint animation live in the `.miobject` timelines. Opening that mesh resource by itself produces unposed geometry and is not an equivalent scene import.

Saving a native `.miproject` preserves native timelines and their linked mesh/skin resources. Custom `prisma_*` annotations are not generally reserialized by the existing project saver. Keep `motionforge-source-metadata.json` and `content/` as the authoritative source-ID, unknown-component, and original-settings records; do not assume those records are embedded in every later native project save. Runtime skin caches are rebuilt from the linked model resource when a scene is loaded.

Unsafe or malformed archives fail before extraction. A later conversion failure removes the newly created output directory. Errors leave the source intact. The native inspector is an inventory and syntax check; it does not guarantee that every mesh, dependency, or animation property will convert.

## Verified preparation results

The supplied modern and legacy projects both prepare native scenes successfully at 30 FPS. These counts describe decoded and written data; they are not a GPU playback or visual-parity score.

| Result | Modern project | Legacy project |
| --- | ---: | ---: |
| Merged scene nodes | 356 | 638 |
| Converted triangles | 11,256 | 15,390 |
| Source animation property records | 83 | 115 |
| Mapped properties containing keys | 83 | 95 |
| Empty property records / unmapped nonempty properties | 0 / 0 | 20 / 0 |
| Source keys | 3,044 | 2,264 |
| Written native keyframes | 1,415 | 3,679 |
| Runtime skin instances / requested skin instances | 12 / 12 | 62 / 68 |
| Cameras / lights / associated audio tracks | 1 / 0 / 1 | 1 / 1 / 0 |
| Degenerate / rejected polygon faces | 8 / 0 | 16 / 17 |

The modern triangle count includes 24 triangles from three inferred procedural planes; the other 11,232 come from serialized geometry. Two text roots use their valid shared-object mesh when the live project mesh reference is unavailable, with an explicit fallback diagnostic. Six legacy renderers request skinning but provide no bone mapping, so their geometry is retained statically with warnings. Disabled skin instances are kept static even when their shared mesh resource contains bind data. Each project also reports one unavailable/default material reference and uses the material fallback.

The legacy source contains 115 property records, but 20 contain no keys; all 95 nonempty properties are mapped. Earlier reports counted those empty records as mapped. The current counts distinguish them and retain all 2,264 source keys. Separating target namespaces and skipping empty tracks removes 120 redundant static keyframes across 60 native timelines; their values are unchanged. Rechecking the original archives preserves source hierarchy, native mesh geometry, decoded texture bytes and linked media bytes; it does not establish editor playback or visual parity.

The legacy orthographic camera and directional light, modern sky, uncertain clip-placement modifier, procedural dimensions, and nonplanar polygons remain explicit approximation/compatibility issues in the reports. Both conversion outputs retain their source data for further work.

## Resource limits and verification

Current guards include 128 MiB per native document; 16 GiB compressed archive and total declared expansion; 20,000 archive entries; 10,000 merged scene nodes; 250,000 converted triangles; hierarchy and MessagePack depth 96; 36,000 destination frames; and 500,000 generated keyframes. Scene conversion accepts a destination tempo from 1 through 240 FPS. Textures must be at most 8,192 pixels on either axis and 16,777,216 pixels in total. Geometry and curve readers impose additional per-record, numeric, and work budgets documented in [prisma-format.md](prisma-format.md).

Archive validation rejects traversal, rooted or platform-unsafe names, duplicate/case/Unicode collisions, file/directory conflicts, symbolic links, special files, reparse points, encrypted entries, oversized expansion, and invalid native documents. Extraction uses newly created files and verifies entry length and CRC.

The focused C++ suites cover MessagePack decoding/preservation, malformed geometry, triangulation, skin matrix behavior, curve interpolation and timing, archive paths/attributes/encryption, rollback, and prepared native outputs. Private source fixtures and assets are not committed. Passing these suites does not replace a full native build, round-trip save/reload, animated viewport/render inspection, and audio playback checks.

Implementation entry points are `PrismaArchive` for inspection/extraction/conversion, `PrismaDocument` for bounded MessagePack access, `PrismaGeometry` for geometry/components, `PrismaAnimation` for curves and clip references, and `PrismaModel` for native serialization. `prepareStaticModel` remains available as a compatibility API for callers that only need a static `.mimodel`.

## Import reliability and editable textures

- The start screen offers separate Mine-imator, Prisma3D and Blockbench file selectors. Prisma scene conversion returns an editable `.miobject` to the normal asset loader; it should not ask for the prepared file a second time.
- Prisma project dependencies now accept Windows-style relative separators and unique basename or case-insensitive matches **inside the project directory**. Ambiguous matches remain unresolved and are diagnosed rather than silently applying an unrelated texture or sound.
- Diffuse and normal textures decoded from Prisma assets are exposed as native texture resources, and shape-bound textures are the default (not pinned keyframe overrides). Edit the imported root or source node to propagate color, opacity, surface scalars and texture overrides to its children; select a numbered material child for individual control. Explicit child texture overrides take precedence. Use the texture menu's Browse option to import and assign a PNG/JPEG; selecting Default removes the explicit override.
- Prisma mesh UVs are restored to normalized image coordinates at load time, including older converted files with square-padded UVs. Existing bundled texture references in older native projects are migrated when they match the corresponding embedded shape asset; unrelated user replacements are preserved. The migration also enables appearance inheritance once, then persists that state.
- Opening a Prisma scene as a new project selects Active Camera when a visible imported camera exists. Both main and secondary views now expose the effects toggle and use the selected camera's native effect scope. Use Standard/Realistic with Combined render output to preview supported effects; Quick does not promise full post-processing. Rendering uses MotionForge's render settings and material-map toggle, not a separate importer renderer. Adding a Prisma scene as an asset does not change the user's chosen viewport camera.
- Native Windows QA checklist: change root and individual material color/opacity, browse and replace a wide diffuse image and a differently sized normal image, switch back to defaults, change roughness/metallic without a PBR map, toggle material maps, seek and edit existing keyframes, undo/redo, save/reopen. Add camera-local and global bloom, depth-of-field, color correction and shake; compare main/secondary view and image/video output with Effects enabled, then disable it. Structural checks alone do not establish GPU visual correctness.
- Converted resources with nested paths (such as `content/audio_*.wav`) are copied with the required destination folders, not flattened into unrelated files.
- A Prisma export missing the actual sound bytes cannot be made audible by conversion alone. Use the recovered audio resource or manually import the source sound and attach it to the corresponding native audio timeline.
