# Live rig and mesh-deformation development checkpoint

Continuation of [Deep systems](alpha17-deep-systems.md). Not a release or a Windows acceptance result.

## Integrated source paths

- Prisma3D: classify explicit PBone components and actual skin binding references as native timeline joints, retaining source hierarchy and transforms. Existing imported joints can be identified during successful binding resolution. Missing joints restore the default geometry instead of applying an identity matrix to part of the skin.
- Bone Editor: explicit live target, optional pole, chain depth and animated FK/IK weight. The regular transform update clears transient rotations, evaluates authored FK, solves independent rigid chains, evaluates affected descendants and then skins the mesh. Native IK keyframe channels support persistence and undo; live evaluation never writes authored rotation keys. Pose bake is a separate operation.
- Cloth/Hair mesh simulation: uses real triangulated MotionForge meshes, including posed imported skin vertices. Welded positions share stretch and hinge constraints; connected islands can have independent pins. Hair cards use anisotropic stretch. The attachment positions follow animated skin/host samples. Gravity, wind, damping, thickness, floor, explicit static/moving box colliders and optional bounded self-contact feed the solver. The frame cache changes actual per-instance renderer positions, normals and tangents, preserving source UVs/materials. Geometry fingerprint, bounded binary size and finite-coordinate validation protect playback, with timeline persistence, undo/redo and fallback to ordinary skin/mesh outside the cached interval.
- Dynamic weather: snow-cover surface patches use nine probes and reject unsupported gaps, steep edges and walls. Mildly sloped surfaces produce actual raised cap geometry with falloff/melt driven by existing weather state.

## Bounds and limitations

Live rigid chains require compatible transforms, independent targets, non-overlapping chains and unit-scale local joints. Uniform host scale is allowed; nonuniform/sheared/reflected or degenerate transforms fail back to FK. A maximum of 32 joints per chain and 32 jobs per evaluation applies. Full joint-limit, twist, retargeting and mob-control authoring remain open. Prisma3D old/new template, media, camera and editable-material compatibility is not established by these changes.

Cloth/hair uses a sampled **mesh bake**, not continuous interactive physics. One shape cache per timeline, up to 36,000 corners, 4,096 welded vertices and 200,000 vertex-frame samples over at most 240 intervals; self-contact limited to 128 welded vertices. Independent material surfaces are not stitched; hair means polygon cards, not generated volumetric strands. Colliders are explicit AABB proxies, not exact animated triangle CCD. Re-bake following source animation/weight/geometry changes. No exact evolving snow field, puddles, volumetric weather or complete storm/cloud improvements.

## Evidence

The following standalone C++17 suites passed with -Wall -Wextra -Werror and undefined-behavior sanitizer:
- tools/rig/test_foundations.cpp: moving-target FK/IK regression over 240 samples, independent sibling, zero-blend source FK.
- tools/rig/test_secondary_track_bake.cpp: deterministic, anchored secondary motion, moving proxy and self-contact.
- tools/rig/test_mesh_motion.cpp: real mesh welding, cloth and independent hair cards, animated pins, deformation normals, affine host, deterministic cache samples, moving proxies and validation.
- tools/systems/test_cinematic_weather_geometry.cpp: 1005 footprint/exposure geometry cases.

GML bridge JSON and changed-source whitespace checks passed. The Qt-dependent Prisma scene and serialized mesh-cache test fixtures were added but not run here (Qt development headers unavailable). CppGen generation, Windows build, UI, GPU rendering, full save/reopen acceptance and release remain unverified; do not equate component tests with application completion.
