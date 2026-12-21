# Blockbench → MotionForge — model and animated clip contract

## Contents
- Source version and inventory
- Native cubes, rig, mesh, UV
- Animation and clip import
- Validation and scene finishing

## 1. Source contract
Use actual .bbmodel JSON from supported Blockbench source. Current importer `CppProject/Blockbench/BlockbenchModel.cpp` accepts format versions **3.2 through 5.0** (inclusive); do not fake version to bypass validation. Inspect source `meta.format_version` and model format. The importer is not a full arbitrary Blockbench plugin or Molang interpreter. Read `BlockbenchMath.hpp` and `tools/blockbench/test_blockbench.cpp` to resolve the exact transforms and source fixtures; current source wins over assumptions.
Use Blockbench or a verified .bbmodel schema/reference for model authoring. Do not conflate Java block-model JSON, Bedrock entity geometry and .bbmodel. If a source exporter is necessary, preserve originals and convert only supported assets.

## 2. Model design
- Select correct Minecraft model proportions, unit scale and pivot system. Use true Slim Player only when source/skin matches. Rigid Minecraft parts attach to local bones; don't force skinned weights.
- Keep every element and group UUID stable and unique. A model outliner must reference actual element/group UUIDs with no cycles. Preserve order, parent-child relationship, local pivot/origin, rotation, rest pose and per-face rotation/UV. Numeric transform arrays must contain finite values.
- Real cubes have from/to bounds, origin/pivot, rotation and face texture ref; set positive geometry extents and check intentional planes/double-sided surfaces. Keep inflates and mirrored UV behavior per source, not guessing.
- For polygon mesh, preserve vertex IDs, ordered face indices/UV pairs, concave triangulation and normals. Reject accidental zero-area or invalid-index faces; do not force all faces to triangles by losing UV seams.
- Texture UUID/index mapping must be real. Record logical UV resolution separately from decoded PNG dimensions (importer tracks uvWidth/uvHeight and width/height). Preserve PNG alpha and pixel-art filtering where appropriate. Resolve embedded PNG or exact relative file; preserve all material slots and alpha. Use a checkerboard/asymmetric pixel test to detect mirrored/rotated or stretched UV.
- A missing source texture is an error to resolve, not a reason to replace every texture. If material intentionally uses default stock source, verify that choice; diagnostic white must not be presented as original.
- Confirm both sides after mirror, especially left and right eye, arm and leg. Per-format coordinate mapping applied once by the importer; test an axis arrow, a rotated parent and child, and a hinge.

## 3. Rig and animation
1. Export or author a verified neutral bind pose. Name clips uniquely. Animate existing group UUIDs; ensure animator refers to real group. MotionForge rigs are native after conversion; don't author fictional group/animator references.
2. Set clip length in seconds per observed .bbmodel format; per-key time and numeric x/y/z channel values, interpolation and before/after values exactly as source expects. Preserve position, rotation and scale independently. Explicit neutral/start and terminal key pose if needed.
3. Use supported numeric interpolation (linear, step, importer-supported Catmull-Rom/Bezier), verify exact tangent/handles in `BlockbenchModel.cpp`. When unavailable, use verified evaluated/baked numeric animation, never claim expression evaluation. Molang/dynamic formulas/animation effects/locators may be retained as diagnostics rather than imported as working nodes; actual report is authoritative.
4. Include frame coverage through clip's real end. Destination timeline position = seconds × target tempo. Native importer samples animation at target FPS/tempo selected by actual import action; verify output duration and source-to-destination mapping instead of blindly equating output export FPS with project tempo.
5. Import via MotionForge Blockbench picker, choose specific motion clip or bind pose. Multiple animations remain separate in original source; report selected clip, loop cycle and unsupported modifiers. A loop imports one cycle when reported; repeat compatible keyframes in timeline to extend.
6. Preserve generated resource paths, save converted .miobject or .miproject, test first/mid/last and each important contact. Check animation translation does not double-scale and rotation remains correct around local origins.
7. For rigid meshes, test moving one child and parent independently; for genuine skin deformation, verify actual native representation and weights before declaring supported. Use [rig-animation](../../mine-imator/references/rig-animation.md) for walk, bend, pivots, IK/FK and cinematic acting.

## 4. Conversion report and scene finishing
Inspect `blockbench-import-report.json`, including destination FPS/last frame/keyframes, conversionPrepared/sceneImported flags and warnings. Typical warnings include `unsupported_animator`, `unsupported_animation_channel`, `unsupported_animation_values`, `animation_expression`, `unsupported_element`, and `loop_cycle`. These are evidence, not all fatal; review affected output. A report with conversionPrepared but sceneImported false is not proof of native opening.
- Relink missing asset from genuine source, maintain credits and original .bbmodel.
- Use native MotionForge camera/light/scene, not a Blockbench camera preview. Camera, environment/weather, materials, world, effects and exported movie are authored per [native skill](../../mine-imator/SKILL.md).
- Inspect actual geometry from all sides in Windows MotionForge; play full duration, verify UV/alpha, Save As and reopen. Render image/video **only with Windows MotionForge**. 

## Alpha 17 finishing controls
Keep Blockbench rigid parts rigid. Only an imported mesh with real joint bindings and exact source vertex weights is eligible for MotionForge's Weight Painting workspace. For track-based chain, independent hair strands or cloth-grid translation bake on compatible native root tracks, follow the [native rig and secondary motion workflow](../../mine-imator/references/rig-animation.md). Do not substitute a physical-looking procedural grid for actual skinned cloth or claim an unsupported Blockbench mesh deformation feature.
