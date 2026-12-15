# Blockbench import

MotionForge opens uncompressed `.bbmodel` projects through **Import asset**. The native converter creates an editable `.miobject` and a `.mimodel`, writes texture PNGs beside them, and preserves the original as `source.bbmodel`. The editor then inserts that scene using its normal undo/redo path. Keep the generated directory together when moving a project.

## Import a model

1. In Blockbench, save the project as `.bbmodel`. Embedding textures makes transfer easiest. Otherwise put referenced images in the same directory or a subdirectory.
2. In MotionForge, choose **Import asset** and select the `.bbmodel`.
3. When animations exist, select a named animation or **Bind pose**. The selected animation is sampled at the current MotionForge project FPS and becomes ordinary editable keyframes.
4. Choose a directory for the converted assets. Conversion creates a new unique subdirectory and does not replace source files or existing imports.
5. Inspect `blockbench-import-report.json` for skipped features, missing textures and source/destination counts. Import another named animation separately when needed.

## Supported data

| Feature | Behavior |
| --- | --- |
| Format versions | 3.2 through 5.0, including embedded 4.x groups and separate 5.x groups/outliner |
| Cubes | Bounds, inflation, stretch, origin/pivot, rotation, rescale, visibility and hierarchy |
| Cube textures | Per-face UV rectangles and 90-degree UV rotation; unfolded box UV and mirror UV |
| Meshes | Indexed polygon vertices, per-corner UVs, concave polygon triangulation and face normals |
| Textures | Embedded base64 image data and local images; decoded to PNG with image/UV sizes retained |
| Transform animation | Numeric position, rotation and scale channels with linear, step, Catmull–Rom and Bézier interpolation |
| Discontinuous keys | Separate before/after data points are sampled at destination frame times |
| Version compatibility | Pre-5.0 position-X and rotation-X/Y signs and pre-4.5 mirrored box UV are migrated according to the Blockbench codec |
| Scene coordinates | Blockbench Y-up coordinates become native Z-up coordinates, without multiplying already block-sized units by 16 |
| Rotations | Source ZYX matrices are converted to the native rotation order; sampled Euler values are unwrapped between frames |
| Looping clips | One named cycle is imported; extend/repeat its ordinary keyframes in the editor |

Mesh polygons with intersecting edges or zero area are skipped with diagnostics. Nonplanar polygons are triangulated and reported. Missing images use a white fallback and retain their original references in `source.bbmodel`.

## Explicit limitations

Molang expressions, animation controllers, particle/sound event animators, custom plugin geometry, texture flipbook timing and arbitrary shader effects are preserved in the original project but not executed. An unsupported numeric channel is skipped as a whole and reported, rather than partly substituting zero values. Global rotation and quaternion-interpolation settings currently produce a diagnostic and use local Euler animation. The default built-in format rotation order is ZYX; a supplied `meta.euler_order: "XYZ"` is also recognized for explicit custom-format data.

The converter imports a selected clip, not a runtime clip mixer. Bézier interpolation is evaluated numerically at destination frame times; changes between those times are limited by the chosen FPS. Only local assets under the selected model directory are read; absolute or network paths are not followed. Legacy relative paths can fall back to a matching filename beside the model.

Limits are 128 MiB of source JSON, 10,000 nodes, 250,000 triangles, 256 textures, 64 million decoded texture pixels in total, 500,000 source/destination keys and 36,000 destination frames. An image can be at most 8,192 pixels per side and 16 million pixels. A failed conversion removes only its newly created output directory.

## Validation

`tools/blockbench/test_blockbench.cpp` checks both format generations, nested pivots, native/source rotation-matrix equivalence, embedded rectangular textures, UV scaling, legacy mirror migration, concave mesh topology, step boundaries, fractional animation endpoints, malformed split points, unsupported-expression diagnostics, malformed hierarchy and rollback. These are synthetic regression fixtures based on the official codec. Native editor/GPU visual comparison against the user's own Blockbench projects remains a release check.

The optional CLI uses the same converter as the editor:

The editor's `.bbmodel` import opens interactive dialogs and is unavailable in headless mode. For headless playback or rendering, convert the model first and load the prepared `.miobject` scene.

```sh
blockbench-convert source.bbmodel output-parent 30 0
```

Clip indices are zero-based. Omit the final argument or use `-1` for the bind pose.

## Format references

- [Official Blockbench .bbmodel documentation](https://www.blockbench.net/wiki/docs/bbmodel/)
- [Official project codec](https://github.com/JannisX11/blockbench/blob/master/js/formats/bbmodel.js)
- [Official cube implementation](https://github.com/JannisX11/blockbench/blob/master/js/outliner/types/cube.js)
- [Official animation implementation](https://github.com/JannisX11/blockbench/blob/master/js/animations/timeline_animators.js)

The `.bbmodel` format is versioned and can change. Unsupported future versions are rejected with a clear diagnostic.
