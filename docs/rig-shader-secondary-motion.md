# Rig, shaders and secondary motion: implementation plan

This document tracks the **experimental foundation**, not a completed editor feature. It is intentionally separate from the existing translational object physics engine.

## Current checked-in foundations

| Area | Present in code | Not yet implemented |
| --- | --- | --- |
| FK | Parent-first skeleton evaluation, quaternion transforms and validation in `CppProject/Rig/RigCore.hpp` | Native MotionForge rig editor, scene serialization and animation UI wiring |
| IK | FABRIK joint-position solver with fixed root, reachable/unreachable target handling and bounds | Rotation reconstruction, pole vectors, limits, IK/FK blending, animator controls |
| Weight Painting | Falloff function, four-bone influence blending/normalization, CPU linear blend vertex positions | Painting brush UI, topology-aware propagation, mesh-edit history, material normal/tangent deformation |
| Hair / chains | Pinned particles, distance and optional second-neighbor bending links, animated attachment anchors, gravity, wind, sphere/ground collision and deterministic frame sampling | Strand mesh generation, scalp attachment to animated rig, robust self-collision, angular/bend/twist constraints, UI and timeline baking |
| Cloth | Same particle-and-edge foundation can describe a cloth lattice | Cloth faces, bending, thickness, triangle collision and full garment binding |
| Shader configuration | Validated material modes and parameters in `CppProject/ShaderSystem/ShaderMaterial.hpp` | GPU shader compilation, renderer pass integration, editable materials, PBR textures and external shader packs |

The existing native physics engine in `CppProject/Physics` is a different object-translation system. These prototype modules are C++17 header-only and currently **not connected** to the application or exporter. They must not be described as shipped user-facing features.

## Mob compatibility strategy

Do not hardcode player/humanoid skeleton names. Each mob or imported model needs a validated hierarchy and bind pose. Preserve existing geometry, UVs, source weights and bone IDs. Provide adaptable rig templates for bipeds, quadrupeds, multi-legged creatures, flyers and arbitrary custom models, but do not claim compatibility without tested source fixtures.

Compatibility gates for each mob:
1. Import source geometry, bone hierarchy, bind pose and animation clips.
2. Validate skin influences and inverse bind matrices.
3. Round-trip load/save and test existing animation playback without changes.
4. Test FK and IK pose with floor/contact constraints.
5. Test weight edits with undo/redo and a non-destructive asset copy.
6. Attach hair, cloth or accessory strands to animated bone transforms and bake.
7. Compare DirectX and OpenGL output and verify deterministic timeline scrubbing.

## Shader system milestones

1. Inventory existing GameMaker shader passes, renderer uniforms and source GLSL/HLSL; keep their render ordering.
2. Add shader modes and editor material controls without changing legacy scene defaults.
3. Implement GPU material binding for desktop render and preview and test resource lifetime on device reset.
4. Add supported PBR maps (albedo, roughness, metalness, normal, emission), lighting and shadow parity.
5. Add import/export and per-platform capability reporting. External shader packs require a separate compatibility/security and licensing assessment.

## Physics quality gates

Use fixed-step deterministic simulation with authored anchors and bounds. Require vertex budgets, collision layers, stiffness/damping settings, finite-value guards, rollback on failed bake, and non-destructive playback. A rope should support twist and bending; hair should follow an animated head and collide with body proxies; cloth should conserve shape without excessive stretching. The current solver covers **distance constraints and optional second-neighbor distance-based bending**, not angular/twist mechanics or production cloth simulation. Animated root-anchor samples can drive a strand from an external bone pose, but the editor currently does not supply these samples automatically.

## Validation

`tools/rig/test_foundations.cpp` exercises parent-child poses, IK reachability, four-bone weights, brush intensity, deterministic pinned strands, animated head-anchor following, bend validation, wind, collisions, and shader parameter rejection.

Compile independently of Qt using:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -O2 tools/rig/test_foundations.cpp -o test-rig-foundations
./test-rig-foundations
```

The application must pass an actual Windows GPU/UI, model-import, project round-trip and undo/redo acceptance test before these are promoted to user-facing features. No release or tag is implied by this source-only foundation.
