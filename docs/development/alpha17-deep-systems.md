# Deep systems development checkpoint

Based on MotionForge 0.1.0-alpha.17.1. This is a development checkpoint, not a release, and the source changes do not constitute Windows application acceptance.

| Area | New implementation | Still required |
|---|---|---|
| Prisma3D | Bounded, cached case-folded source media index; exact path prioritized; ambiguous or incomplete fallback rejected; explicit missing sound relinking for standalone projects as well as bundles; imported cameras default to project output resolution while retaining source dimensions. | Real old/new .proj and .prisma files, material and texture edits, audio timeline playback/export, source-vs-native camera projection/framing, embedded video, reopen in another folder, all import entrypoints, real visual comparisons. |
| Bone / IK / FK | Multi-joint FABRIK including inner reach and collinear recovery, pole alignment, proper rotation basis checks; rigid chain pose bake from Bone Editor into native rotation keys with snapshot undo. | Windows editor execution; live persistent constraints, joint limits, stretch/twist and retargeting, complete mob rig catalog, imported skin binding, weight editing/deformation and native persistence tests. Pose bake is not a live IK rig. |
| Cloth / Hair | Animated explicit AABB collider samples with fixed identities and swept translational contact; interpolation through substeps; strand vertex-to-segment and cloth vertex-to-triangle self-contact using inverse mass; bounded baking. | Rendered garment/hair vertex binding, scalable broadphase, surface/edge CCD, moving deformable colliders, attached scalp/garment authoring, live previews and replay/save/render parity. Currently operates on compatible selected scene tracks, not arbitrary cloth/hair meshes. |
| Dynamic weather | Earliest footprint raycast and surface normal including diagonal probes; upward-only snow retention; wind-aligned rain streaks, brief rain impact burst, one hail rebound. | Actual renderer and frame parity tests, accumulation/melt, collision for moving surfaces and multiple simultaneous contacts, cloud/storm evolution, lighting, wind/fog coupling, performance and all weather combinations. No persistent puddles or snow-depth simulation. |

## Evidence

Standalone C++ suites compiled and executed locally with C++17, -Wall -Wextra -Werror -O2, and separately with undefined behavior sanitizer:
- tools/rig/test_foundations.cpp
- tools/rig/test_secondary_track_bake.cpp
- tools/systems/test_cinematic_weather_geometry.cpp

Added Qt-dependent Prisma and rig JSON fixtures, not run locally (Qt development headers unavailable). GML-to-C++ generation, UI runtime, Windows GPU rendering, installation and release not run. No numerical overall completion estimates are asserted. End-to-end acceptance must use actual MotionForge and representative projects, not code line counts or structural checks.
