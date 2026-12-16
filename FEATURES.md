# MotionForge feature inventory

> **Current platform status:** [SDK 6.0.0 feature and provider matrix](docs/sdk-platform-v6.md). The weather sections below describe historical Alpha.6 release behavior; current 1.0 preparation source retires Dynamic Weather and integrates independent native Particle Studio. Installed release behavior depends on the exact build commit. GPU/viewport/timeline replacement is not implemented.


**Audit date: 15 December 2026.** This inventory describes capabilities established by the repository's source code, their practical limits, and the evidence still needed before claiming application-level reliability. A feature's presence in source is separate from a successful Windows build, interactive editor test, or matching rendered output.

The main-branch snapshot audited here is **[`a7a51232f4ccf96685bc4919ec0d2d3f5c622585`][main-commit]**, with tree **`5ac4430e24bc2b4292f1a0f12f64be80b9c5c841`**. Its complete recursive tree contains **8,078 files**; the inventory and relevant implementations and test sources were inspected. This was not a line-by-line review of every repository file. The local development checkout is partial, so local file presence alone was not treated as evidence of a merged feature.

**The GitHub updater is included in this snapshot:** [pull request #5][updater-pr] merged into main on **15 December 2026 at 07:27:25 Asia/Tashkent (02:27:25 UTC)**. The resulting tree is identical to the updater tree examined before the merge. Source references below are pinned to this final audited main snapshot. Integration does not establish a published release or a completed live Windows update.

**Subsequent Windows build evidence:** four minimal compilation/exit repairs were integrated after that source snapshot. Windows [run 49449597114](https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114) successfully built and packaged commit [`894de2ff`](https://github.com/KBRDevUz/MotionForge/commit/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b), including a clean `--version` exit, x64 executable/resource checks and ZIP verification. This establishes the bounded native build/package result; it does not change the desktop, GPU, importer-fidelity or live-update qualifications below. See [Architecture](ARCHITECTURE.md#validation-and-platform-status) and the [release notes](docs/releases/0.1.0-alpha.1.md).

## Alpha.2 development additions

The historical audit below remains pinned to its stated source checkpoint. The following additions describe the current development tree and its focused tests; they are not retroactive claims about Alpha.1.

| Capability | Implementation status | Behavior and limits |
| --- | --- | --- |
| UI scale | Implemented in source; focused policy and GML tests | Always-visible Auto and 75%–300% choices, 100% reset, persisted manual preference and a fitted applied size. Logical framebuffer presentation and pointer coordinates use the same mapping. Update and recovery dialogs follow the editor palette and scale; the fatal-error dialog uses a default native theme. Desktop GPU checks are separate. [Guide](docs/ui-scale.md) |
| Fullscreen and loading/update presentation | Implemented in source; focused action/layout/style tests | F11 or the Interface setting preserves the previous normal/maximized window state. Scale and fullscreen changes wait for a drag to finish. Resource loading and the native update dialog use the editor's colors and fonts. [Guide](docs/ui-scale.md) |
| Unsaved-scene snapshots and recovery | Implemented in source; focused native tests | Snapshots do not require a saved project filename. Recovery validates the scene snapshot and prepares a separate workspace before resetting the current scene. Assets are copied from their current source folder at restoration time. [Guide](docs/recovery.md) |
| Native error dialog and restart | Implemented in source; 49 focused Qt dialog/lifecycle checks passed | Original error details, copy, local log and Recovery-folder actions, and a user-initiated issue-page link. Restart waits for tracked workers and cache writes, then launches the current executable without repeating startup file arguments. Completed snapshots are retained; changes since the last snapshot may be lost. Actual Windows restart and the Prisma3D root cause remain unverified. [Guide](docs/recovery.md), [tests](tools/ui/test_error_flow.py) |
| Import/open checkpoints | Implemented in source; focused GML tests | Opening or importing takes a checkpoint when the current scene needs one. Failed conversion and cancelled preflight return before scene reset; failed checkpoints stop the operation. [Open path](GmProject/scripts/project_load/project_load.gml), [asset preparation](GmProject/scripts/asset_prepare_import/asset_prepare_import.gml) |
| Browse foreign scenes | Supported through importing | The project browser includes Blockbench and supported Prisma3D extensions. Conversion occurs before the native scene loader runs. Imported scenes remain unsaved until Save As. Existing converter compatibility limits still apply. [Browser filter](GmProject/scripts/file_dialog_open_project/file_dialog_open_project.gml) |
| Checked project writes | Implemented in source; focused native and GML tests | A failed native project write keeps changes unsaved and blocks replacing/closing the scene when Save was chosen. Failed Save As restores the previous project identity and keeps its dialog available. This is not a transaction covering every external asset export. [Save path](GmProject/scripts/project_save/project_save.gml) |
| Additional weather appearances | Implemented in source; focused production math/geometry tests | Drizzle, Downpour, Blizzard and Overcast extend the existing five modes. Storms darken derived lighting and use up to four shifted cloud layers. Snow settles on the built-in ground plane, with an optional absolute-timeline buildup ramp. Arbitrary mesh deposition and volumetric simulation are not included. [Guide](docs/dynamic-weather.md) |
| Windows Setup and Uninstall.exe | Implemented in source; Windows fixture install/uninstall passed | Per-user, separate-version installation refuses occupied folders. Optional Open with registrations cover ten formats without replacing defaults. Uninstall preserves six user-data trees. [Fixture run 49515760123](https://github.com/KBRDevUz/MotionForge/actions/runs/49515760123) passed at `314a51d`; a complete editor-payload installation and desktop run remain separate gates. [Guide](docs/windows-installation.md) |

The reported Prisma3D `Variant: Value() const on invalid type Integer` failure is still under investigation. Successful converter and focused loader probes do not establish that the complete interactive import is fixed.

## Experimental foundations (not yet editor features)

| Prototype | Source-verified implementation | Current limitation |
| --- | --- | --- |
| FK / IK | Parent-first skeleton FK, quaternion rotation reconstruction, positional FABRIK solver, optional two-segment pole and IK/FK blending | No in-editor IK handles, bone-rotation keyframe writer, constraints editor, imported-mob compatibility matrix or timeline serialization |
| Skin weights | Generic 4-influence weights, brush falloff, CPU vertex skinning, add/erase and heuristic automatic weights | No in-editor Weight Painting brush, topology editor, color-overlay display or non-destructive skin asset workflow |
| Hair, chain and cloth | Bounded fixed-step strands and rectangular cloth grid topology, structural and bending links, moving pinned points, wind, gravity, sphere/ground contacts and deterministic sample baking | No bound mesh deformation in the editor, self-collision, advanced cloth collision, bend/twist rods or animated-mob hair attachment in scene format |
| Shader materials | Native JSON material preset and parameter validation | No new GPU program, real shader pack import, PBR editor or renderer material binding |

These are callable from the generated native `motionforge_rig_evaluate(string)` bridge and covered by focused tests. They should **not** be presented as fully supported graphical features or compatibility with every Minecraft mob. The existing renderer's built-in shader stages and model workflows remain distinct. Technical detail: [docs/rig-shader-secondary-motion.md](docs/rig-shader-secondary-motion.md).

## How to read the status labels

| Status | Meaning in this document |
| --- | --- |
| **Fully implemented** | The narrowly described feature has an identifiable code path connecting its inputs, processing and relevant outputs. This is a **code-level** assessment, not certification that every input or desktop/GPU configuration works. |
| **Partially implemented** | A working subset or approximation exists, while a material part of the broader capability is absent, constrained or pending integration. |
| **Supported through importing** | A supported source representation is converted into existing native objects/resources. It does not imply the source application's full behavior is reproduced or its editing tools are embedded. |
| **Planned** | An explicitly identified follow-up or validation task, not current functionality. No delivery date is implied. |
| **UNVERIFIED** | The inspected evidence does not establish the claim. This includes runtime parity, benchmark improvements, and features for which no usable implementation was established. |

## Capability overview

| Area | Status | Established scope |
| --- | --- | --- |
| Native scene and character editing | Fully implemented | Existing Minecraft-oriented objects, model parts, hierarchy, transforms, keyframes, paths, materials and editor history paths |
| Rigging and deformation | Partially implemented | Part-based posing/bending and constrained IK; imported skin bindings have a native deformation path; general skin authoring is not established |
| Blockbench compatibility | Supported through importing | A bounded `.bbmodel` subset converted to native scene/model files; selected numeric animation clips |
| Prisma3D compatibility | Supported through importing | Observed modern/legacy document layouts, supported meshes/hierarchy/animation, selected material/camera/light/audio data and skin bindings |
| Dynamic weather | Partially implemented | Deterministic precipitation, lightning and authored ground effects; no general weather/fluid simulation |
| Physics | Partially implemented | Baked translational sphere/box simulation and distance chains; no angular rigid-body or deformable solver |
| Cinematic cameras | Fully implemented | Bounded movement presets, native target/path controls, deterministic camera shake and capture squeeze |
| Rendering and export | Partially implemented | Existing Quick/Standard/Realistic paths, configurable effects, image/sequence/movie output code; runtime and codec results require validation |
| Performance mechanisms | Fully implemented | Specific caching, pass-combination, update-elision and buffer-reuse code; measured speedups are UNVERIFIED |
| GitHub updates | Fully implemented | Merged Windows Stable/Beta checks, verified installation into a separate version directory and portable-data recovery paths; end-to-end Windows updates remain UNVERIFIED |
| Full desktop/GPU release validation | Planned | Interactive editing, round trips, audio and DirectX/OpenGL export checks remain distinct gates |

The sections below define these scopes more precisely. The broad import and system names should not be read as claims of complete application compatibility.

## 1. Native scene editing, animation and characters

MotionForge retains the imported Mine-imator/Simply Upscaled editor architecture. Its workbench creates character/equipment/model instances and model parts, items, scenery, blocks and special blocks, primitive shapes, text, paths, cameras, camera effects, particle emitters, audio tracks, lights and an Environment timeline. Creation enters the native timeline/history workflow. This is an existing editor foundation with incremental extensions, rather than evidence that every subsystem was newly authored for MotionForge. Sources: [`action_bench_create.gml`][scene-create], [`bench_draw_settings_character.gml`][characters].

| Capability | Status | Scope and limits |
| --- | --- | --- |
| Character and equipment setup | Fully implemented | Workbench asset selection, model states, skins, material/normal maps and applicable equipment/pattern controls are wired to native resources. Availability depends on the installed asset data; the audit does not establish support for every Minecraft version or character format. [Character controls][characters] |
| Move, rotate, scale and pivot-based placement | Fully implemented | Native local/world matrix evaluation, parent transforms, rotation points and inheritance flags are present. Imported local-TRS mode retains inherited nonuniform scale/shear where requested. [Transform evaluation][transforms], [timeline persistence][timeline-save] |
| Parent/child hierarchy | Fully implemented | Timeline nesting, model-part relationships and optional preservation of an unanimated object's world transform during reparenting. Preservation is explicitly conditional; it is not a general animation-space rebake. [Parenting implementation][parenting] |
| Keyframe animation | Fully implemented | Per-property native keys, current/next-key selection, easing, continuous value interpolation and deliberately stepped object/discrete properties. Loop-region interpolation is implemented. Not every property interpolates: sound event parameters, object references and other categorical values are stepped. [Keyframe evaluation][keyframes], [interpolation][interpolation], [loop progress][loop-progress] |
| Playback and seeking | Fully implemented | Current timeline time drives value, transform, path, environment and resource evaluation. The newer weather/camera sampling and baked physics have specific repeatability provisions; this does not prove that every inherited procedural effect is independent of playback history. [Animation update][animate] |
| Native project save/load | Fully implemented | Scene resources, templates, timelines, settings, render configuration, environment and markers have serialization/loading routes. Existing `.miproject` and related formats remain in use. New physics fields and local-scale flags are serialized. Complete application round-trip testing remains a separate gate. [Project save][project-save], [project load][project-load], [timeline save][timeline-save] |
| Native particle emitters | Fully implemented | The inherited emitter update path exists separately from the new weather renderer. This does not establish fluid dynamics, volumetric clouds or weather-aware particle/object collision. [Emitter update][particles] |
| Undo/redo integration | Fully implemented | Scene insertion and the new camera/physics operations use the existing history machinery. Camera moves store before/after keys; physics prepares results before committing its history entry. This describes those traced operations, not exhaustive proof for every editor command. [Asset insertion][asset-load], [camera presets][camera-presets], [physics action][physics-action] |

### Rigging, bending and skinning

**Part-based posing and IK — Partially implemented for general rigging.** Native model parts can inherit parent pose and bend transforms. The inspected IK path is a two-segment FABRIK-style bend-part solver with target, pole target, angular offset and blend controls. Eligibility requires the supported lower bend part, a positive end offset and X-axis bending without Y/Z bending. Those restrictions matter: this is not evidence of an unrestricted arbitrary-chain rig authoring system. Sources: [`tl_supports_ik.gml`][ik-limits], [`tl_update_ik_calculate.gml`][ik-solver], [`tab_frame_editor_ik.gml`][ik-ui].

**Imported weighted skin deformation — Supported through importing.** Prisma skin bindings can feed a native per-instance deformation path. Each source position accepts at most four influences. The implementation starts from the rest buffer, evaluates joint matrices, transforms normals using inverse-transpose matrices, falls back to face normals where required, recomputes tangents and refreshes render/picking bounds. Each instance keeps its own result and pose cache. The work shown here is CPU/native buffer deformation; a GPU skinning claim would be inaccurate. Sources: [`MeshSkin.hpp`][skin-math], [`motionforge_mesh_skin` in RenderFunc.cpp][skin-native], [`tl_update_model_skin.gml`][skin-runtime].

A general weight-painting interface, automatic rigging, universal retargeting, arbitrary IK chains and a non-linear animation mixer were not established by this audit. Their availability is **UNVERIFIED**. Imported bindings and editable joint timelines do not by themselves supply those authoring tools.

## 2. Formats, resources and media

The following are recognized routes in the asset dispatcher and corresponding native readers. An extension in a filter identifies a route; it does not guarantee that every producer, version or codec variant using that extension is compatible. Sources: [`asset_load.gml`][asset-load], [`macros.gml` asset filters][asset-filters], [`model_file_load.gml`][model-reader].

| Input | Status | Actual route or boundary |
| --- | --- | --- |
| `.miproject`, `.miobject` | Supported through importing | Native projects/scenes. Asset insertion can bring scene objects through the normal resource and history path. |
| `.miparticles`, `.miframes` | Supported through importing | Native particle definitions and editable keyframe data. |
| `.object`, `.particles`, `.mproj`, `.mani`, `.keyframes` | Supported through importing | Legacy format branches remain in the loader. Exhaustive compatibility with old projects is UNVERIFIED. |
| `.mimodel`, `.json` | Supported through importing | Native model JSON with required `name`, `texture`, `texture_size` and `parts` fields. A `.json` suffix does not mean arbitrary JSON, Bedrock model JSON or glTF is accepted. |
| `.schematic`, `.schem`, `.nbt`, `.litematic`, `.blocks` | Supported through importing | Routed to the inherited scenery importer. Format revisions, palette coverage and world-version parity need representative-file tests. |
| `.png`, `.jpg`, `.jpeg`, `.dat` | Supported through importing | Image/resource route, including the application's existing `.dat` handling. `.dat` is not a general-purpose binary import promise. |
| `.ttf` | Supported through importing | Native font resource route. Prisma archive preservation of `.otf` does not establish a separate general `.otf` editor import route. |
| `.mp3`, `.wav`, `.ogg`, `.flac`, `.wma`, `.m4a` | Supported through importing | Sound resources decoded through the linked FFmpeg build; usable codecs remain build-dependent. |
| `.zip` | Partially implemented | Prisma preflight runs first; otherwise resource-pack and ordinary asset ZIP workflows remain. Generic ZIP compatibility is distinct from the hardened Prisma archive contract. |
| `.bbmodel` | Supported through importing | Blockbench conversion described below. |
| `.prisma`, `.proj`, `.pobject`, `.pclip` | Supported through importing | Observed Prisma3D archive/document conversion described below. |

Direct `.blend`, `.fbx`, `.obj`, `.gltf` or `.glb` scene import/export was not established in the inspected dispatchers and implementation tree. Those capabilities are **UNVERIFIED**, not implied by the existence of native mesh buffers or `.json` loading.

### Audio and synchronization

**Native audio tracks — Fully implemented at code level.** FFmpeg decoding runs asynchronously and produces PCM and waveform data; OpenAL handles playback. Audio keys expose sound selection, gain, pitch and understood start/end trimming. Timeline scrubbing plays short, direction-aware overlapping bursts with fades. Moving the cursor backwards does not demonstrate a full reversed-audio rendering engine. Sources: [`Sound.cpp`][sound-native], [`tab_frame_editor_sound.gml`][sound-ui], [`tl_audio_scrub.gml`][audio-scrub].

Movie export gathers eligible native audio keys and sends placement, volume, pitch and trim values to the encoder. End-to-end synchronization, device behavior, codec availability and exported-audio parity remain **UNVERIFIED** by this source audit. Source: [`action_toolbar_exportmovie_save.gml`][movie-save], [`MovieLib.cpp`][movie-native].

## 3. Blockbench compatibility

**Overall status: Supported through importing; complete Blockbench compatibility is not implemented.** The converter accepts uncompressed `.bbmodel` JSON with format versions **3.2 through 5.0**. The editor asks for a named clip or bind pose, uses the current project's FPS, creates a unique output directory and then loads the generated `.miobject`. The bundle also contains its `.mimodel`, decoded PNG resources, `source.bbmodel` and `blockbench-import-report.json`. Source files and existing imports are not replaced. Sources: [`BlockbenchModel.cpp`][blockbench], [`FileFunc.cpp` bridge][file-bridge], [`asset_load.gml`][asset-load].

| Source feature | Status | Conversion behavior |
| --- | --- | --- |
| Groups, outliner and hierarchy | Supported through importing | Earlier embedded groups and separate 5.x groups/outliner references; missing/repeated/cyclic references are checked. Unreferenced valid nodes are placed at the root with a diagnostic. |
| Cubes | Supported through importing | Bounds, pivot/origin, rotation, inflate/stretch/rescale, visibility and cube UV arrangements supported by the converter. |
| Polygon meshes | Supported through importing | Indexed positions and per-corner UVs are triangulated into native mesh shapes. Non-simple or degenerate faces can be skipped and diagnosed; nonplanar polygon projection is an approximation. |
| Textures | Supported through importing | Embedded images and local files under the source directory are decoded to PNG. Missing images receive a reported white fallback. No arbitrary network/absolute dependency loading is established. |
| Numeric transform animation | Supported through importing | Selected position/rotation/scale channels, linear/step/Catmull–Rom/Bézier evaluation, split before/after values and sampling to editable native keys. |
| Coordinate/version adjustments | Fully implemented | Y-up to native Z-up basis conversion, source rotation-order conversion, older animation sign conventions and older mirrored box-UV migration are explicit code paths. [Math helper][blockbench-math] |
| Animation looping and global/quaternion modes | Partially implemented | One selected loop cycle is baked. Global-rotation and quaternion-interpolation options are diagnosed and fall back to local Euler behavior. Native playback does not run a Blockbench clip controller. |
| Molang, animation controllers, event animators, plugin geometry and texture-flipbook execution | UNVERIFIED | No execution engine is implemented for these features in the inspected converter. Their original records remain in `source.bbmodel`; unsupported channels are reported. Preservation is not execution support. |

The converter's budgets are **128 MiB JSON**, **10,000 nodes**, **250,000 triangles**, **256 textures**, **64 million decoded texture pixels overall**, **500,000 source/destination keys** and **36,000 destination frame intervals**. Individual images are limited to **8,192 pixels per axis** and **16,777,216 pixels**; destination FPS is **1–240**. A failed conversion removes only its newly created output directory. These are validation limits, not suggested production scene sizes. Source: [`BlockbenchModel.cpp`][blockbench].

The focused [Blockbench test suite][blockbench-tests] covers generated structures and numerical conversion cases. Native editor playback, shading, save/reload and visual comparison against actual Blockbench projects remain **UNVERIFIED**. The converter deliberately writes `conversionPrepared: true` and `sceneImported: false`; a prepared file is not proof that the editor rendered it correctly.

## 4. Prisma3D compatibility

**Overall status: Supported through importing, with substantial partial/approximate areas.** Main contains the native archive inspector, MessagePack reader, geometry/animation conversion and renderer integration. This does not mean every Prisma3D feature is implemented.

The reader recognizes the observed modern and legacy document signatures and expected record layouts. Modern project/object/clip records and legacy projects are handled through their supported layouts; unknown versions/layouts are rejected. `.prisma`/ZIP bundles can be inspected and extracted, or converted into a native scene. An ordinary non-Prisma ZIP falls through to the existing ZIP workflow. Sources: [`PrismaDocument.hpp`][prisma-document], [`PrismaArchive.cpp`][prisma-archive].

| Feature | Status | Supported subset and explicit boundary |
| --- | --- | --- |
| Source nodes and hierarchy | Supported through importing | IDs, names, parent relationships, local transforms and visibility. Typed property maps and serialized JSON properties are decoded. Shared modern objects are merged by ID; live root properties take precedence. Cycles/ambiguous IDs are rejected or unresolved relationships diagnosed. |
| Polygon geometry | Supported through importing | Observed legacy nine-field and modern eleven-field mesh layouts, indexed positions, UV seams, material slots and polygon normals. Concave triangulation is bounded; invalid/degenerate faces are reported. |
| Coordinate conversion | Fully implemented | Position basis `(x, y, z) → 16 × (x, z, y)`, corresponding rotations/scales/bind transforms and reversed triangle winding for the reflected basis. This differs from Blockbench's unit conversion. |
| Bones and skin bindings | Supported through importing | Supported `PBone` hierarchy, ordered `skinBones`, inverse bind matrices and up to four influences. Per-renderer enablement determines whether a shared mesh deforms. Missing usable bindings retain static/source geometry with warnings. |
| Transform curves | Supported through importing | Position, Euler rotation and scale from legacy embedded curves and modern clips; Hermite/step behavior and clamp/loop/ping-pong evaluation are sampled at the target FPS. |
| Clip placement and mixing | Partially implemented | Source clip records are retained. Conflicting mapped channels use the last placed channel; full blending, speed/offset/repetition/root-motion semantics are not established. A standalone `.pclip` produces target folders and does not bind itself to an existing rig. |
| Materials and material animation | Supported through importing | Supported textures/UVs, diffuse color/alpha, optional normals, roughness/glossiness, metallic values and relevant animated scalar/color properties. Native shader behavior, map packing, HDR values and transparency ordering can differ. |
| Cameras | Partially implemented | Perspective camera transforms, FOV, source size and metadata. FOV is constrained to the native **1–170°** range. Orthographic settings are preserved and diagnosed; orthographic source projection is not reproduced. |
| Lights | Partially implemented | Point and spot data, relevant color/intensity/range/angle curves and metadata. Source spot angle is interpreted as full cone FOV and constrained to **1–150°**. Directional lights use a broad-range point-light approximation. Source shadow settings are retained without claiming equivalent behavior. |
| Audio | Partially implemented | Resolved `PAudioClipTag` associations can become sound resources and native timelines. Unassociated audio files are preserved. Complex placement and synchronization remain UNVERIFIED. |
| Text/procedural objects | Partially implemented | Serialized text geometry can import as meshes. An observed procedural plane is approximated with a unit XZ plane and source segment counts. General procedural/text/font editing behavior is not recreated. |
| Video, sky and unknown components | Partially implemented | Files/properties are preserved for inspection; video-texture playback and source sky/environment equivalence are not implemented. Archive media classification is not a playback guarantee. |

Sources for the conversion matrix: [`PrismaModel.cpp`][prisma-model], [`PrismaGeometry.hpp`][prisma-geometry], [`PrismaAnimation.hpp`][prisma-animation], [`PrismaTransform.hpp`][prisma-transform], and the [native skinning path][skin-native].

### Timing, preservation and safety boundaries

Legacy frame times are converted using source FPS; modern clip times are seconds. The converter samples curves at the destination tempo and resolves endpoint tolerance according to recorded timestamp precision. Native keys reproduce supported source values at sampled frames, while linear interpolation between those keys can differ from source curves at subframes. Nonzero weighted-key extensions use an inferred layout and produce a diagnostic; that inference is not full format verification. Source: [`PrismaAnimation.hpp`][prisma-animation], [`PrismaModel.cpp`][prisma-model].

The prepared bundle contains native scene/model/resources, original content and separate inventory/conversion/source-metadata reports. Keep the whole bundle. Native project saving does not generally reserialize every `prisma_*` annotation; the retained source and metadata files remain the authoritative record of unknown components and source IDs. Opening only the generated `.mimodel` does not reproduce the scene's timeline-based posing. Sources: [`PrismaModel.cpp`][prisma-model], [`project_save_timeline.gml`][timeline-save].

Archive validation rejects traversal, unsafe names, case/Unicode conflicts, file/directory collisions, symbolic links, reparse entries, encrypted entries and oversized payloads before extraction. Limits include **128 MiB per document**, **16 GiB archive/declared total expansion**, **20,000 archive entries**, **10,000 merged nodes**, **250,000 converted triangles**, **36,000 destination frame intervals**, **500,000 generated keys**, hierarchy/MessagePack depth **96**, and destination FPS **1–240**. Texture dimensions are limited to **8,192 per axis** and **16,777,216 pixels per image**. Sources: [`PrismaArchive.cpp`][prisma-archive], [`PrismaDocument.hpp`][prisma-document], [`PrismaModel.cpp`][prisma-model].

Tests cover parsing, geometry, source precision, target namespaces, skin mathematics, archive attacks and prepared scene data. Claims of complete project fidelity, matched shading, rig behavior, audio synchronization or round-trip parity remain **UNVERIFIED** without application-level comparison. The scene converter's `sceneImported: false` report flag explicitly separates preparation from editor insertion. [Prisma test sources][prisma-tests].

## 5. Dynamic weather

**Overall status: Partially implemented as a weather system; the bounded deterministic effects below are implemented.** Controls participate in native project settings or Environment timeline keys, including save/load and history operations. Their state is sampled from time and seed, rather than accumulated by playing earlier frames. Sources: [`weather_state.gml`][weather-state], [`render_weather.gml`][weather-render], [`project_save_environment.gml`][weather-save].

| Effect | Status | Behavior |
| --- | --- | --- |
| Clear/rain/snow/hail/storm | Fully implemented | Rain streaks and plane splashes, drifting snow, octahedral hail with plane bounce, and storm precipitation/lightning. Clear disables precipitation/lightning while authored ground effects can remain. |
| Density/intensity/wind/gusts | Fully implemented | Density caps of **300/600/900 particles**, intensity scaling and analytically integrated gust displacement. Geometry is grouped into buffers rather than per-particle scene objects. |
| Seeded lightning | Fully implemented | Branched emissive bolt geometry and derived ambient/sky flashes. Seed range **0–65,535**, strength **0–200%**, interval **2–120 seconds**. Bolt placement is world-based rather than following each camera. |
| Ground snow/wetness | Fully implemented | Authored snow cover whitens/raises the built-in plane by up to **one eighth of a block**; wetness darkens and adjusts its material response. These values can be keyed without changing the saved ground texture resource. |
| General weather interaction | Partially implemented | Splashes, hail impacts and surface effects use the built-in ground plane. Roof occlusion, arbitrary-mesh snow deposition, runoff, weather-driven physical forces and terrain collision are absent. |
| Thunder, volumetric clouds and fluids | UNVERIFIED | No generated thunder or volumetric/fluid implementation was established. Existing audio tracks can contain user-provided thunder recordings. |

Weather is wired into the main/secondary views and image/movie rendering, with diagnostic-pass participation. It is excluded from picking, shadow-map generation, asset previews and background-disabled precipitation rendering. Lightning's ambient flash is separate from a physically local lightning light source. GPU correctness in each renderer/backend remains **UNVERIFIED**. Sources: [`render_start.gml`][render-start], [`render_weather.gml`][weather-render], [`render_world_ground.gml`][weather-ground], [weather tests][weather-tests].

## 6. Physics baking

**Overall status: Partially implemented as a physics engine.** MotionForge contains a bounded translational solver whose result is baked to ordinary native position keys. Playback/export then consumes those keys rather than resimulating. Sources: [`Physics.hpp`][physics-core], [`PhysicsJson.cpp`][physics-json], [`action_tl_physics_bake.gml`][physics-action].

The implemented subset includes gravity, initial velocity, exponential damping, inverse-mass-weighted sphere–sphere/sphere–box/box–box contacts, ground contacts, restitution/friction, static obstacles and distance constraints with pinned-chain workflows. The fixed clock is **240 Hz**, with bounded collision subdivisions. High-speed requests outside the supported resolution budget fail rather than claiming continuous collision detection. [Solver implementation][physics-core].

Editor bodies must be eligible root-level scene objects. Their starting visible bounds define fixed world-aligned boxes. The sphere radius is the **largest box half-extent**; it does **not** necessarily enclose all box corners. Rotation, scale and child animation do not continuously rebuild those collision shapes. Model parts, paths, cameras, lights and audio are not independent supported physics bodies. Sources: [`physics_timeline_eligible.gml`][physics-eligibility], [`physics_bake_request.gml`][physics-request].

| Boundary | Implemented limit |
| --- | --- |
| Bodies | 128 |
| Editor intervals / native API intervals | 1–900 / 1–1,800 |
| Editor output samples / native output samples | 4,096 / 16,384 |
| Duration | 30 seconds maximum |
| Output FPS | 1–240 |
| Native request | 2 MiB maximum |
| Collision subdivisions | 64 per fixed tick |
| Pair-work budget | 150,000,000 checks |

Sources: [native limits][physics-core], [JSON boundary][physics-json], [editor request preparation][physics-request], [bake action][physics-action].

The GML integration retains keys outside the baked interval, preserves sampled non-position values, uses stable IDs for chain links and prepares a result before replacing keys. Within the interval, baked samples use linear interpolation; inserted interval boundaries can affect neighboring interpolation. Undo restores stored original keys. [Bake integration][physics-action], [keyframe application][physics-apply].

Contact torque, rolling, oriented/convex/triangle-mesh collision, continuous collision detection, angular joints, articulated skinned ragdolls, cloth, hair, soft bodies and weather/water coupling are not implemented by this kernel. Distance chains should not be described as those systems. Focused numerical tests exist; interactive bake/undo/save/reload and rendered playback remain **UNVERIFIED**. [Physics test sources][physics-tests].

## 7. Cinematic camera tools

**Overall status: Fully implemented for the following bounded tools at code level.** These extend native camera, path, constraint and effect objects. They do not add an independent sequencing or shot-editing application.

| Tool | Status | Scope and limitations |
| --- | --- | --- |
| Movement presets | Fully implemented | Push/pull, truck left/right, crane up, 90° orbit left/right and native path advance. Moves are sampled to ordinary editable keys with smooth acceleration/deceleration. |
| Non-destructive insertion | Fully implemented | Requested interval must be empty, including endpoints. Conflicting orbit/copy-position/copy-rotation/path drivers block incompatible presets. One history operation stores the before/after state. |
| Look At and Follow path | Fully implemented | Existing native target/path controls are exposed; camera aiming handles shortest-angle blending and vertical/coincident targets, and uses the target's evaluated current pose. Following position still needs parenting/path/copy-position controls. |
| Repeatable camera shake | Fully implemented | Off/Handheld/Walking/Impact settings, a seed-based phase, and shared timeline sampling for camera rendering/outline. Impact is a strong preset; a short impact still needs an authored amount envelope. |
| Capture squeeze | Fully implemented | Keyframable **0.25×–4×** horizontal projection squeeze, with 1×/1.33×/2× presets. Pixel dimensions remain unchanged; footage must be desqueezed externally where desired. |
| Physical anamorphic optics or automatic shot editing | UNVERIFIED | No lens-element simulation, automatic streak flares/oval bokeh, subject-aware orbit rig or automatic shot selection was established. |

Movement duration controls accept **0.1–30 seconds**, with at most **3,600 frame intervals** per operation. Open paths clamp to their endpoint; closed paths use native wrapping. Orbit presets rotate around a fixed point ahead of the starting pose. Sources: [`camera_cinematic_preset.gml`][camera-presets], [`camera_cinematic_math.gml`][camera-math], [`tab_frame_editor_camera_cinematic.gml`][camera-ui], [`render_update_camera.gml`][camera-render].

The camera tests execute adapted pure GML helpers and inspect relevant call sites. They are meaningful mathematical/integration checks, but do not execute native GPU projection or editor matrix decomposition. Interactive insertion, undo/redo, save/reload and matching viewport/export output remain **UNVERIFIED**. [Camera test source][camera-tests].

## 8. Rendering, output and performance

### Render modes and effects

The native pipeline exposes **Quick, Standard and Realistic** modes. Standard/Realistic use scene color, depth, normal, material and other intermediate buffers; Realistic accumulates configurable samples. Standard explicitly disables the indirect/reflection passes and selects FXAA in `render_start`. These names describe implementation paths and settings, not measured visual quality or physically exact rendering. Sources: [`render_start.gml`][render-start], [`render_high.gml`][render-high], [`popup_export_draw.gml`][export-ui].

**Fully implemented code paths** include sun cascades and point/spot lighting/shadow passes, screen-space ambient occlusion, indirect-light and reflection passes where enabled, fog, god rays, material roughness/metallic data, tone mapping/exposure/gamma, glow, bloom, depth of field, lens dirt, chromatic aberration, distortion, color correction, grain, vignette, VHS and overlays. Feature availability depends on renderer, settings and the requested diagnostic pass. Sources: [`render_high.gml`][render-high], [`render_fx.gml`][render-fx], [`render_high_ssao.gml`][ssao].

The inspected reflection and indirect-hit shaders sample depth, normal and material buffers and use the shared ray-marching code. Their scope is **screen-space**. They do not establish a general geometry path tracer, hardware RTX acceleration or offscreen-scene ray-tracing completeness. Sources: [reflection-hit shader][reflection-shader], [indirect-hit shader][indirect-shader].

Diagnostic output includes individual render stages and an all-passes grid. Such outputs support validation; their existence does not prove that all stages render correctly on a particular GPU. [Render-pass capture][render-pass], [high-quality pipeline][render-high].

**Backend and shader validation remain separate.** The native OpenGL path requests a **4.3 Core** context; platform/build-script presence does not establish that every target machine provides it. Direct3D Release loads embedded compiled `.d3d` shader files and cannot regenerate missing bytecode through the development-only compilation path. Consequently, a successful C++ Release build or `--version` smoke check does not establish that embedded shaders match changed shader sources. Sources: [`GraphicsApiHandler.cpp`][graphics-backends], [`ShaderLoadD3D11.cpp`][shader-loader].

### Export

| Output | Status | Established behavior |
| --- | --- | --- |
| PNG stills / PNG frame sequences | Fully implemented | Image/sequence save routes, optional removed background and timeline region/frame sampling. |
| MP4, MOV, WMV | Partially implemented | UI routes and FFmpeg encoder/muxer calls exist; WMV maps to ASF. Actual codec support and successful encoding depend on the linked build and runtime. |
| Movie audio | Fully implemented | Eligible native audio keys are supplied to the encoder with placement/gain/pitch/trim data. End-to-end sync remains UNVERIFIED. |
| Resolution and frame-rate controls | Fully implemented | Custom dimensions are bounded by the graphics surface limit. Movie dimensions are rounded up to even values for YUV 4:2:0; custom movie FPS controls accept 1–120. This is not an 8K/real-time performance guarantee. |
| Export preview switch | Fully implemented | Preview can be disabled independently of chosen output quality. The source avoids hidden-preview work without selecting a lower-quality export preset. |
| Native scene/keyframe/render-preset data | Fully implemented | Existing native serialization routes remain; this audit establishes no general FBX/glTF scene export. |

Sources: [`action_toolbar_exportmovie_save.gml`][movie-save], [`export_update.gml`][export-update], [`MovieLib.cpp`][movie-native], [`popup_export_draw.gml`][export-ui], [`render_start.gml`][render-start], [`render_preset_save.gml`][preset-save].

### Performance work: mechanisms versus measurements

| Mechanism present in source | Status | What the evidence supports |
| --- | --- | --- |
| Render-surface pools keyed by owner/output size | Fully implemented | Reuse of suitable intermediate surfaces; no measured memory/FPS improvement is asserted. [Pool selection][surface-pool] |
| Guarded Standard pass combinations | Fully implemented | Compatible color, fog and sunlight/G-buffer work can share passes; unsupported states retain separate draws. [Render pipeline][render-high] |
| Realistic scene/shadow caching | Fully implemented | Reuse is conditional on AA, transparency, jitter and invalidation state; it is not universal caching of every sample. [Render pipeline][render-high] |
| Indirect-source precomputation | Fully implemented | Light leaving a source surface is prepared once per bounce for subsequent resolve sampling. [Indirect pass][indirect-pass] |
| Timeline/transform/path update avoidance | Fully implemented | Keyframe lookup/cache logic, dirty flags, cached local/part transforms and stationary-path follower guards are explicit. [Keyframe evaluation][keyframes], [transforms][transforms], [animation update][animate] |
| Imported-skin pose caching | Fully implemented | Unchanged per-instance poses can reuse their deformed buffer. [Skin runtime][skin-runtime] |
| Overall speedup, FPS, memory reduction or faster-than-upstream claims | UNVERIFIED | No controlled same-scene/same-settings/native-backend benchmark was established by this audit. |

Correctness requires comparisons that cover the states which enable and disable each optimization. CPU tests, source inspections and CppGen success cannot establish rendered-image equivalence or a performance gain. No benchmark percentages or hardware performance claims are made here.

## 9. GitHub updater

**Status: Fully implemented for the bounded Windows code path described below.** The updater is integrated into the audited main snapshot through [merged PR #5][updater-pr]. The subsequent successful Windows build is recorded above. Neither code-level integration nor package publication establishes a successful live update between installed versions.

The Settings dialog supports Stable/Beta channels, manual checks, optional startup checks, explicit downloads and an optional private-repository token. Beta includes stable releases and semantic prereleases; switching channels does not downgrade. Tokens can remain in memory or be stored by Windows Credential Manager. Network code restricts credential-bearing requests to the fixed repository API and strips credentials on asset-storage redirects. Sources: [Updater dialog][update-dialog], [network implementation][update-network].

The installation core verifies release metadata, size, SHA-256, the extracted installation manifest and required Windows x64 files. It stages a separate version directory, copies portable user files and recovery snapshots, preserves the running installation, and writes a recovery report. Active and legacy recent-project lists are remapped only for copied internal projects. External paths and project asset references remain unchanged. It neither launches the new executable nor forcibly closes the current project. [Installation core][update-core].

This preserves a recovery route rather than proving that data loss is impossible. Empty custom directories are not individually migrated; conflicting custom files may need manual restoration; old asset references can still depend on the retained old folder. Actual Windows Credential Manager/private-token behavior and a full update between published compatible releases are **UNVERIFIED**. Focused core tests are included in main, and an isolated Qt dialog smoke check was performed during implementation; neither is a complete Windows update test. [Updater tests][update-tests].

## 10. Evidence, follow-up work and provenance

### What the focused tests establish

| Test source | Evidence type | Boundary |
| --- | --- | --- |
| [`tools/prisma/`][prisma-tests] | C++ document, geometry, animation, skin, archive and prepared-scene regression tests | No automatic proof of editor insertion, GPU shading or source-application parity |
| [`tools/blockbench/test_blockbench.cpp`][blockbench-tests] | Converter outputs, coordinate/rotation/UV cases, numeric animation and failure handling | No full Blockbench engine, Molang or actual GPU comparison |
| [`tools/physics/`][physics-tests] | Solver/JSON numerical behavior, contacts, chains, repeatability and limits | No angular/deformable simulation or interactive bake workflow certification |
| [`tools/camera/test_cinematic.js`][camera-tests] | Actual pure GML helpers adapted to a small test harness; call-site checks | Native matrix decomposition and DirectX/OpenGL projection are outside the harness |
| [`tools/systems/test_weather.py`][weather-tests] | Adapted production-source scalar/geometry checks | No rendered weather or GPU material validation |
| [`tools/systems/test_integration.py`][systems-tests] | Serialized channel IDs/names, resource registration and UI translation contracts | No complete GUI, save/reload or render test |
| [`tools/updater/test_updater.cpp`][update-tests] | Manifest/version/channel rules, archive defenses, data copies/recovery/cancellation | Live GitHub credentials, Windows integration and a published-release update remain separate |

The presence of a test is distinguished from a fresh execution result. This document does not manufacture benchmark figures, sample-project scores or a completed application test from test-source inspection. Build/test evidence should identify the exact commit, configuration and inputs used.

**Planned validation** is the native interactive pass already called for in the system guides: open/import representative scenes, play and seek them, exercise undo/redo, save/reload, compare work/camera views, and inspect image/movie/audio output in supported renderers and both Windows graphics backends. This audit does not mark those tasks complete. Sources: the pinned [Blockbench guide][blockbench-guide], [Prisma guide][prisma-guide], [physics guide][physics-guide], [camera guide][camera-guide] and [weather guide][weather-guide].

Broader format compatibility, full source-application shader/clip/video equivalence, unrestricted rigging, deformable simulation and measured performance targets should be treated as gaps requiring separately scoped work. They are not made available by renaming the existing importers or subsystems.

### Adapter provenance boundary

The source history records the Blockbench/weather/physics/camera integration in [`9cdf0389262e876e6a61658ead821c0ed4d5d668`][systems-commit]. The Blockbench guide links the official `.bbmodel`, cube and animation codec sources; `BlockbenchModel.cpp` also uses this repository's `PrismaGeometry.hpp` triangulation. Prisma's reader/import path appears through the native-reader, static-model and editable-scene commits, followed by compatibility fixes. The documentation describes observed-file compatibility and explicitly identifies inferred cases. [Native-reader commit][prisma-reader-commit], [scene-import commit][prisma-scene-commit], [compatibility-fix commit][prisma-fix-commit].

Those are provenance clues, not a conclusion about original authorship, independent derivation, permission to redistribute, or a clean-room process. No such claim is made here. Product compatibility and license clearance are separate questions; retain upstream notices and consult the repository's attribution/license audit before distribution.

[main-commit]: https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585
[updater-pr]: https://github.com/KBRDevUz/MotionForge/pull/5
[scene-create]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/action_bench_create/action_bench_create.gml
[characters]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/bench_draw_settings_character/bench_draw_settings_character.gml
[transforms]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_update_transform/tl_update_transform.gml
[parenting]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_set_parent/tl_set_parent.gml
[keyframes]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_update_values/tl_update_values.gml
[interpolation]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_value_interpolate/tl_value_interpolate.gml
[loop-progress]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_update_values_progress/tl_update_values_progress.gml
[animate]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/app_update_animate/app_update_animate.gml
[project-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_save/project_save.gml
[project-load]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_load/project_load.gml
[timeline-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_save_timeline/project_save_timeline.gml
[particles]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/particle_spawner_update/particle_spawner_update.gml
[ik-limits]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_supports_ik/tl_supports_ik.gml
[ik-solver]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_update_ik_calculate/tl_update_ik_calculate.gml
[ik-ui]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tab_frame_editor_ik/tab_frame_editor_ik.gml
[skin-math]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Render/MeshSkin.hpp
[skin-native]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/RenderFunc.cpp
[skin-runtime]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_update_model_skin/tl_update_model_skin.gml
[asset-load]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/asset_load/asset_load.gml
[asset-filters]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/macros/macros.gml
[model-reader]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/model_file_load/model_file_load.gml
[sound-native]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Sound.cpp
[sound-ui]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tab_frame_editor_sound/tab_frame_editor_sound.gml
[audio-scrub]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tl_audio_scrub/tl_audio_scrub.gml
[file-bridge]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/FileFunc.cpp
[blockbench]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Blockbench/BlockbenchModel.cpp
[blockbench-math]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Blockbench/BlockbenchMath.hpp
[blockbench-tests]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/blockbench/test_blockbench.cpp
[prisma-document]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaDocument.hpp
[prisma-archive]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaArchive.cpp
[prisma-model]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaModel.cpp
[prisma-geometry]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaGeometry.hpp
[prisma-animation]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaAnimation.hpp
[prisma-transform]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaTransform.hpp
[prisma-tests]: https://github.com/KBRDevUz/MotionForge/tree/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/prisma
[weather-state]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/weather_state/weather_state.gml
[weather-render]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_weather/render_weather.gml
[weather-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_save_environment/project_save_environment.gml
[weather-ground]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_world_ground/render_world_ground.gml
[weather-tests]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/systems/test_weather.py
[physics-core]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Physics/Physics.hpp
[physics-json]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Physics/PhysicsJson.cpp
[physics-action]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/action_tl_physics_bake/action_tl_physics_bake.gml
[physics-request]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/physics_bake_request/physics_bake_request.gml
[physics-eligibility]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/physics_timeline_eligible/physics_timeline_eligible.gml
[physics-apply]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/physics_keyframes_apply/physics_keyframes_apply.gml
[physics-tests]: https://github.com/KBRDevUz/MotionForge/tree/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/physics
[camera-presets]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/camera_cinematic_preset/camera_cinematic_preset.gml
[camera-math]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/camera_cinematic_math/camera_cinematic_math.gml
[camera-ui]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/tab_frame_editor_camera_cinematic/tab_frame_editor_camera_cinematic.gml
[camera-render]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_update_camera/render_update_camera.gml
[camera-tests]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/camera/test_cinematic.js
[render-start]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_start/render_start.gml
[render-high]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_high/render_high.gml
[graphics-backends]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Render/GraphicsApiHandler.cpp
[shader-loader]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/ShaderLoadD3D11.cpp
[render-fx]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_fx/render_fx.gml
[ssao]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_high_ssao/render_high_ssao.gml
[reflection-shader]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/shaders/shader_high_reflections_hit/shader_high_reflections_hit.fsh
[indirect-shader]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/shaders/shader_high_indirect_hit/shader_high_indirect_hit.fsh
[render-pass]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_pass_capture/render_pass_capture.gml
[export-ui]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/popup_export_draw/popup_export_draw.gml
[movie-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/action_toolbar_exportmovie_save/action_toolbar_exportmovie_save.gml
[export-update]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/export_update/export_update.gml
[movie-native]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Library/MovieLib.cpp
[preset-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_preset_save/render_preset_save.gml
[surface-pool]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_surface_pool_set/render_surface_pool_set.gml
[indirect-pass]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_high_indirect/render_high_indirect.gml
[systems-tests]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/systems/test_integration.py
[update-dialog]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateDialog.cpp
[update-network]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateNetwork.cpp
[update-core]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateCore.cpp
[update-tests]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/updater/test_updater.cpp
[blockbench-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/blockbench-import.md
[prisma-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/prisma-import.md
[physics-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/physics.md
[camera-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/cinematic-camera.md
[weather-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/dynamic-weather.md
[systems-commit]: https://github.com/KBRDevUz/MotionForge/commit/9cdf0389262e876e6a61658ead821c0ed4d5d668
[prisma-reader-commit]: https://github.com/KBRDevUz/MotionForge/commit/93eb303705d3ae94f488cdf369b873bd1a0b550d
[prisma-scene-commit]: https://github.com/KBRDevUz/MotionForge/commit/7504ce5a87032cbd35d12f9afc70b989259f269c
[prisma-fix-commit]: https://github.com/KBRDevUz/MotionForge/commit/2a6f46778934cfe8d14d3bbb8a1744f5f72726bc
