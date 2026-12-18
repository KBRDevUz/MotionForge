# Observed Prisma3D native format

This is a compatibility note derived from two user-provided projects: one legacy project and one modern project with shared object and clip files. It documents field shapes that the reader validates and separates observations from uncertain semantics. It is not an official Prisma3D specification. Private filenames, object IDs, assets, and complete project records are intentionally excluded.

The executable definitions are in `CppProject/Prisma/PrismaDocument.hpp`, `PrismaGeometry.hpp`, and `PrismaAnimation.hpp`. [prisma-import.md](prisma-import.md) describes editor behavior and current conversion limitations.

## Container and MessagePack framing

`.prisma` and template `.zip` inputs contain ZIP entries. One observed `.prisma` starts with bytes `60 4b 03 04` instead of `50 4b 03 04`; only this known variant is normalized to `PK` in a temporary copy. The original archive is never patched. Native `.proj`, `.pobject`, and `.pclip` entries begin with a four-byte header followed by MessagePack:

| Generation | Header bytes | Observed document roots |
| --- | --- | --- |
| Legacy | `25 20 00 00` | Project array of length 4 |
| Legacy 2026 revision | `26 20 00 00` | Project array of length 4, same validated node, material and mesh structure |
| Modern | `14 d3 82 18` | Project array of length 5, object array of length 3, clip array of length 9 |

The legacy project also has valid MessagePack records after its main root. Readers validate those records instead of treating the first root as the whole file or rejecting all trailing bytes. Geometry metadata can retain their JSON representation; the original file is preserved in the bundle.

MessagePack strings often contain JSON, such as a vector string `{"x":0,"y":1,"z":0}` or a reference string `{"id":"example-id"}`. Those are still strings at the outer MessagePack layer. Booleans, integers, floats, nil, arrays, maps, binary values, and extension values are handled without executing source code. Diagnostic JSON tags nonfinite numbers, binary/extensions, and non-string map keys instead of silently discarding them. Preflight and geometry parsing share property-value decoding, including typed transform maps. Synthetic fixtures verify this additional representation without claiming that every source release emits it.

## Project, object, node, and material tables

| Root | Fields by zero-based index |
| --- | --- |
| Legacy `.proj` | `[settings, nodes, materials, meshes]` |
| Modern `.proj` | `[settings, nodes, materials, placedClipGroups, projectValue]` |
| Modern `.pobject` | `[objectID, nodes, meshes]` |
| Modern `.pclip` | `[clipID, name, curveMap, duration, tag, flag, array, maximum, nil]` |

Only the first five project-settings fields are used by conversion: `[width, height, fps, startFrame, endFrame, ...]`. The supplied legacy settings contain nine fields and the modern settings ten. Remaining values include color arrays and other project settings; their full structure is preserved. A negative start/end value acts as an unspecified range in the observed modern project. The final modern project field correlates with authoring/project metadata and must **not** be treated as animation duration. Clip key times, durations, placements, and a valid project frame range determine imported duration.

The observed revision `26 20 00 00` uses the signed integer `INT32_MIN` for unset start/end playback positions. The adapter maps this sentinel to start zero and an unspecified end; the clip's actual normalized key times determine the duration. The sentinel is accepted only for that exact header and integer type. Unknown future headers remain rejected.

Node records begin `[id, name, components, parentID, visible, ...]`. Legacy IDs are generally integers and modern IDs strings. The reader normalizes IDs to strings for lookup without generating a different identity. Each component begins `[componentType, properties, ...]`; properties begin `[propertyName, propertyValue, ...]`.

MessagePack integer IDs retain their full integer text. Separately, resource references embedded in JSON are parsed by Qt's JSON reader: numeric IDs must be integral and have absolute value at most `9007199254740991` (the safe double-precision integer range). Larger IDs must be encoded as strings. Unsafe numeric references fail rather than silently rounding to an unrelated resource.

`PTransform` supplies `localPosition`, `localEulerAnglesHint`, and `localScale`. `PMeshRenderer` supplies references such as `pMesh`, `materials`, and `skinBones`. A modern project's root node and the root of its corresponding `.pobject` can share an ID. They are one live scene node: project values take precedence, while missing component defaults and child geometry come from the object. Unrelated duplicate child/mesh IDs are rejected.

Material records begin `[materialID, name, properties, ...]`; the modern data also includes shader metadata. Recognized values include `color`, `alpha`, `texture`, `normalMap`, `specularMap`, `glossiness`, `roughness`, `metallic`, `pixelBlending`, and `cullMode`. Existence and meaning of a property do not establish complete shader equivalence. Property/component order and additional fields remain available in source records.

## Polygon mesh layout

| Meaning | Legacy index | Modern index | Shape |
| --- | ---: | ---: | --- |
| Mesh ID | 0 | 0 | Integer or string |
| Material slot per face | 1 | 1 | Integer array |
| Corner count per face | 2 | 2 | Integer array |
| Polygon normal | 3 | 3 | Vec3 array, or absent/nil |
| Flattened corner position index | 4 | 4 | Integer array |
| Per-corner UV | 5 | 5 | Vec2 array, or absent/nil |
| Additional topology table A | — | 6 | Integer array; meaning unconfirmed |
| Additional topology table B | — | 7 | Integer array; meaning unconfirmed |
| Source positions | 6 | 8 | Vec3 array |
| Skin weights per source position | 7 | 9 | Eight-field records, or absent/nil |
| Inverse bind matrices | 8 | 10 | Sixteen-number records, or absent/nil |

Face corner counts partition the flattened index/UV arrays. Face slots and optional normals must match the face count; nonempty UVs must match corner count. Each index addresses `positions`, not a distinct UV vertex. The additional modern integer tables do not consistently have one value per corner, so the reader preserves them without imposing that unproven relationship.

The triangulator projects a face into its dominant plane and uses ear clipping, retaining source indices and UVs. It detects degeneracy and edge intersections. Ambiguous self-intersections are rejected per face; nonplanarity is recorded. Missing or zero normals are reconstructed from valid triangles. The native conversion swaps Y/Z and reverses winding, because that axis swap changes handedness.

### Skin weights and bind matrices

An eight-field weight record is:

```text
[joint0, joint1, joint2, joint3, weight0, weight1, weight2, weight3]
```

It belongs to one **source position**, so every UV seam and generated triangle corner must inherit the same influences through its source index. `PMeshRenderer.skinBones` is a JSON reference containing an ordered `ids` array. A positive weight's joint index addresses both that array and the inverse-bind table. Empty influences are allowed; unused indices may contain sentinel values. Every positively weighted joint and matrix reference must resolve before runtime deformation is enabled. Weight sums are inspected rather than silently rewritten by the parser.

The renderer's `isSkinned` flag controls whether a mesh instance deforms. Some instances have bind-bearing mesh data but explicitly set `isSkinned=False` and leave `skinBones.ids` empty. They are intentional static instances, not missing-joint failures, and their bind data remains available in the original mesh. An enabled renderer with an empty or unresolved joint list is a different case: its geometry is preserved with a diagnostic. The converter does not guess a joint from names, parent proximity, or matrix resemblance.

In the supplied projects, the modern file has two such disabled instances and 12 enabled instances, all 12 resolved. The legacy file has two disabled instances and 68 enabled instances; six enabled renderers have empty joint mappings, leaving 62 runtime skin instances and six static fallbacks. Counting every bind-bearing mesh as an enabled skin would misclassify the disabled instances.

The supplied source positions use one or two nonzero influences, consistent with their `Bone2` metadata. The record and runtime paths accept up to four influences, but four-way skinning is not demonstrated by these projects.

Matrices use column-major order:

```text
[m00,m10,m20,m30, m01,m11,m21,m31, m02,m12,m22,m32, m03,m13,m23,m33]
```

Translation is at indices 12–14; affine records have approximately zero at 3, 7, 11 and one at 15. The observed records match the public MessagePack Unity `Matrix4x4` formatter. For source-to-native basis matrix `C`, the converted inverse bind is `C * B * inverse(C)`; converting only the mesh positions would leave the skin in an incompatible basis.

### Converted native mesh contract

The generated `motionforge_mesh` shape stores `vertices` as triangle-corner `[x,y,z,u,v]` rows, optional `normals` as equally sized `[nx,ny,nz]` rows, and a `skin` object with `bones`, `bind_matrices`, and `weights`. Native `bones` are unique model-part names. Native weight rows are **interleaved** `[joint0,weight0,joint1,weight1,...]`, with zero through four influences per triangle corner; this differs from the grouped source eight-field layout. Nonzero totals are normalized during deformation, while zero-total vertices retain their rest position.

The runtime skin matrix is `inverse(meshWorld) * jointWorld * convertedBind`. Per-instance output buffers leave the source rest buffer unchanged. Normals use weighted inverse-transpose transforms, with a geometric fallback for singular transforms; tangents, bounds, and picking data are updated with the vertices.

The dependent `.mimodel` has neutral part transforms. The `.miobject` owns source local transforms, material timelines, and joint poses, and is the complete import entry point. Imported timeline flags `scale_local: true` and `scale_resize: false` preserve local `T * R * S` order and inherited nonuniform scale/shear. The flags are additive and persist with project/history state; old timelines retain their previous defaults.

Mesh/skin/normal data remains in the linked model resource. Source IDs and custom `prisma_*` annotations are useful during initial conversion but are not generally written back by the existing native project saver. The source-metadata JSON and preserved native inputs are the durable compatibility records; this importer does not claim lossless source metadata embedded in a saved `.miproject`.

## Scalar animation curves

### Legacy embedded properties

An animated property has `[name, staticValue, animation]`, where `animation` is `[scalarCurves]`. A scalar curve is `[keys, preWrap, postWrap]` and each observed legacy key is:

```text
[frame, value, inTangent, outTangent]
```

The public animation API normalizes time to seconds: `time = frame / sourceFPS`. A tangent becomes `sourceTangent * sourceFPS`, because its original unit is value per source frame. These tracks occur both on node components and material properties. Material and node animation bindings occupy separate namespaces, so equal source IDs cannot redirect a material curve onto a node or a node curve onto a material.

### Modern clips

`curveMap` maps a path such as `node-id/transform.localPosition` to `[scalarCurves, extra]`; the observed `extra` is nil. The scalar wrapper remains `[keys, preWrap, postWrap]`. Modern key times are seconds, and the observed keys have seven fields:

```text
[seconds, value, inTangent, outTangent, mode, inWeight, outWeight]
```

The first four fields and mode-zero Hermite/step behavior are established by the files. Interpreting the final three fields as Unity `WeightedMode`, `inWeight`, and `outWeight` is an inference: all supplied modes are zero. The evaluator implements the corresponding weighted Bezier time inversion for modes `None=0`, `In=1`, `Out=2`, `Both=3` and reports nonzero modes as inferred-layout use. This is separately tested with synthetic curves, not claimed as demonstrated by the supplied projects.

Typical paths are `transform.localPosition`, `transform.localEulerAnglesHint`, `transform.localScale`, `camera.fieldOfView`, and `default.alpha`. A `default.*` target can be a material ID. Binding therefore resolves the target against the scene's material/node tables instead of treating every curve path as a node property. Complete paths remain in parsed channels and original documents, including paths that the converter cannot map.

### Evaluation rules

- Finite key values and times are required. Tangent infinity is accepted because the source uses it for step/constant segments; tangent NaN is rejected.
- Unweighted finite segments use cubic Hermite interpolation, including the segment duration in slope terms.
- An infinite outgoing left tangent or incoming right tangent holds the left value up to the next key; the next key supplies its own value.
- Keys are stably sorted. For exactly duplicate times, the last source key wins and a diagnostic is generated.
- A single key is constant. This handles the observed `-9999` default-key time without creating thousands of seconds of animation. Other negative-time keys can supply a value before frame zero; imported duration is determined from nonnegative keys/ranges.
- Recognized Unity wrap values are default/once/clamp, loop `2`, ping-pong `4`, and clamp-forever `8`. Unknown retained wrap values use clamp evaluation with a warning.
- Each serialized float32 timestamp retains half of its adjacent representable spacing, normalized to seconds. The evaluator combines that source-precision bound with its small numerical fallback and caps the window at half of the adjacent key interval. This handles longer timelines and adjacent-frame steps without merging neighboring key windows.
- Endpoint tolerance is applied before loop or ping-pong wrapping using source precision and double arithmetic error only. It does not reuse the interior heuristic for intentionally off-grid bounds. An intended first/last frame stays at that endpoint; samples genuinely outside its precision window retain the source wrap behavior.

The native scene contains sampled values at destination frames, with linear interpolation between them. The original curves remain in the source bundle for later reprocessing.

Duration bounds retain the same source precision: clip and placement tolerances use seconds, while project end-frame tolerance uses source-frame units. Every endpoint contributes independently to the destination range. This avoids a spurious frame from a rounded float32 endpoint without allowing that tolerance to erase a distinct, more precise float64 endpoint. The output frame limit is checked after resolving those bounds; the original duration remains in metadata.

## Placed clip groups and audio

A modern placed-clip group is `[ownerID, references, pathPoints]`. Each observed reference has fifteen fields:

| Index | Observed shape / interpretation |
| ---: | --- |
| 0 | Referenced clip ID |
| 1 | Display name |
| 2, 3 | Numbers, zero in supplied references; semantics unconfirmed |
| 4 | Duration/end-range-like seconds used as a duration bound |
| 5 | Number, zero in supplied references; semantics unconfirmed |
| 6 | Tag component array |
| 7 | Vec3-like array; root rotation semantics not established |
| 8 | Numeric modifier; one supplied reference is nonzero, meaning unconfirmed |
| 9 | Boolean flag |
| 10 | Number, zero in supplied references; semantics unconfirmed |
| 11 | Nil in supplied references |
| 12 | Vec3-like array, commonly ones; root scale semantics not established |
| 13 | Number, one in supplied references; speed/repeat meaning unconfirmed |
| 14 | Duration/maximum-like number or `999999` sentinel; full semantics unconfirmed |

The parser exposes the raw reference and path-point JSON, plus fields 2, 3, 4, 5, 8, 10, 13, 14 as a numeric summary. It does not invent offsets, loop counts, or blend weights from unnamed fields. The importer evaluates shared source/global clip times and warns on unverified placement modifiers or repeated references. Root/path animation and a general clip mixer are not established by this evidence.

One tag is `PAudioClipTag`, with properties `audioClip` (relative asset path) and `audioVolume`. That is the proven source of an audio association. An arbitrary audio file elsewhere in an archive does not establish a timeline binding. Basic current audio trim uses the observed duration/maximum fields; their wider semantics remain uncertain and must not be described as complete clip-synchronization support.

## Other observed components

| Component | Properties or evidence | Conversion boundary |
| --- | --- | --- |
| `PCamera` | `fieldOfView`, `background`, `orthographic`, `orthographicSize`, `gateFit`, `sensorSize` | Perspective camera/FOV mapping; orthographic and film-gate parity need implementation/verification |
| `PLight` | `lightType`, `color`, `intensity`, `Range`, `Angle`, `Shadow` | Point/spot mapping; directional source is an explicit point-light approximation |
| `PBone` | Hierarchical joints referenced by `skinBones` | Runtime joint lookup and weighted mesh data |
| `PText3D` | Source text settings with serialized object mesh | Mesh import; editable text/font regeneration not implemented |
| `Primitives.PrimitivePlane` | `Segments` JSON vec2; no source vertex table in observed project | Unit XZ plane reconstruction is an explicit dimensional inference |
| `PSky` | `TimeOfDay`, `Intensity`, `Shadow`, `Skybox`, `SkyboxExposure`, `IsTimedSkybox`, `Angle` | Preserved metadata; environment parity not implemented |

Native perspective FOV is limited to 1–170°. The native `LIGHT_SPOT_RADIUS` value is a full projection FOV with a 1–150° editor range. Treating source `Angle` as that full cone is an inference, since the supplied light is directional; conversion emits `spot_angle_interpretation` until a representative spotlight is verified. The observed `Shadow` value is numeric rather than boolean, so it is preserved and diagnosed instead of being mapped to an invented native control. Point lights do not consume angle curves, and the directional fallback does not consume range or angle curves.

Unknown component fields and additional records are retained through the reader and original files. A known component name does not mean all its properties have a native equivalent.

## Limits and malformed data

The importer bounds both memory size and computational work. These are implementation limits, not claims about what Prisma3D itself permits.

| Layer | Current limits |
| --- | --- |
| Native file / archive | 128 MiB per document; 16 GiB archive and declared total expansion; 20,000 entries |
| MessagePack | Nesting depth 96; scan-operation budget 32,000,000; bounded container reads; 16 MiB default JSON preservation per record |
| Mesh | 200,000 source positions; 200,000 faces; 1,000,000 corners; 3–128 corners per face; 4,096 material slots and inverse binds; 200,000 generated triangles |
| Geometry document | 1,000,000 source positions and generated triangles across meshes; 100,000 trailing records |
| Triangulation | 20,000,000 work units per mesh |
| Curves | 200,000 keys per scalar; 2,000,000 per clip; 16 scalars per property; 20,000 clip paths; 10,000 placements |
| Native scene | 10,000 merged nodes; 250,000 triangles; hierarchy depth 96; 36,000 destination frames; 500,000 generated keys; 1–240 destination FPS |
| Textures | Maximum axis 8,192; maximum area 16,777,216 pixels |

Positions and bind values must be finite and within the supported coordinate range; indices and array cardinalities are checked before use. Positive skin weights require valid joint indices. NaN cannot enter transforms or animation evaluation. Archive inventory rejects path traversal, platform-unsafe names, case/Unicode aliases, file/directory collisions, links/special files, encryption, and expansion over budget. CRC and declared length are checked while copying each extracted file. An unsuccessful conversion rolls back the fresh output bundle.

## Evidence and tests

The two supplied archives contain 390 mesh records in total. The legacy project provides 115 animation property records, 343 scalar curves, and 2,264 keys. Twenty property records are wholly keyless, leaving 95 properties with keys. The six modern clips provide 83 nonempty animation properties, 243 scalar curves, and 3,044 keys. Source, mapped, unmapped and empty property counts are reported separately. These are source-record totals, not counts of independently instantiated objects or final native keys. Shared roots must be merged, and destination sampling changes key counts.

Focused tests live under `tools/prisma/`: document/geometry validation, animation parser/evaluator behavior, skin transforms, archive protection, and native output serialization. User source files are used only in the private verification workspace. Structural tests and successful preparation do not establish rendered or audible parity.

Public semantic cross-checks, without claiming that Prisma3D uses an unmodified public serializer:

- [MessagePack C# Unity formatters](https://github.com/Cysharp/MessagePack-CSharp/blob/master/src/MessagePack.Unity/Runtime/UnityFormatters.cs): four-field keyframe order and column-major matrix order.
- [Unity animation bindings](https://github.com/Unity-Technologies/UnityCsReference/blob/master/Runtime/Export/Animation/AnimationCurve.bindings.cs): wrap and weighted-mode enum values.
- [Unity keyframe input weight](https://docs.unity.com/en-us/engine/6000.0/script-reference/unityengine/keyframe/inweight): tangent-weight semantics. Nonzero weighted Prisma modes remain an inference pending a representative source fixture.


### Project-open fidelity and missing textures
Opening a complete Prisma project uses the source FPS (the destination project
tempo is not overwritten with the previously opened project's tempo). Importing
an asset into an existing scene still resamples to that scene's tempo. The
native result records the full destination end frame and playback region,
including authored endpoints without a key. Unsaved imported projects preserve
their source; previously converted native files still use their existing data.

New generated meshes store normalized UVs with `uv_normalized: true`; the
existing runtime recognizes the marker and loads the original unpadded image,
including non-square RGBA textures. Legacy converted meshes remain compatible.
If referenced images are missing, the interactive importer can ask once for a
user-selected folder using the system file picker. Only a unique filename match
is accepted. The image is copied into the import workspace; missing references
are recorded in the report and remain unresolved rather than being replaced
with an unrelated image. Headless/standalone conversion never prompts.
