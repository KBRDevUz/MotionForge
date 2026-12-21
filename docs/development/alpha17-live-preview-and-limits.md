# Live mesh preview, rig limits, skin binding and weather checkpoint

Continues [live rig and mesh deformation](alpha17-live-rig-mesh.md). Development only, not a release.

## Native runtime changes

- Live cloth and hair-card preview retains Verlet state between sequential timeline samples. It consumes the actual post-FK/IK skinned mesh, supports fractional marker samples with fixed substeps, interpolates moving world-space pins and sweeps from the previous solver-tick collider pose. Duplicate same-frame samples do not advance time. Backwards and discontinuous seeks, same-time edits, source changes and collision membership changes restart state rather than using stale velocity.
- Both preview and baked cache share a native per-instance vertex-buffer update path; source UV/color/material data are preserved and normals/tangents update with geometry. Skin deformation is restored before live physics. Failed simulation falls back to the authored pose/source; status is visible on the mesh's Timeline editor. State is bounded and cleared on deletion, geometry rebuild and configuration changes.
- Cloth/Hair Studio offers live preview or bake with the same physical settings. A source-fingerprinted MFL1 settings payload persists through save/load, copy, undo/redo. Opening a mesh with live settings prefills the bake dialog. The movie/PNG-sequence export preflight requires a baked cache for reproducible output; it does not silently export history-dependent preview.
- Each authored rigid or imported joint supports an FK-relative quaternion rotation cap from 0 to 180 degrees. The limited FABRIK reconstruction is refined with bounded chain-only CCD and keeps the closest valid pose. Zero locks that joint relative to its authored FK orientation; the user can change limits with undo/history, save and reload. This is not an anatomical hinge/swing-twist system.
- Prisma3D skin bindings now reject singular inverse binds, canonicalize exactly equivalent repeated joint slots, preserve genuinely distinct inverse bind slots, normalize positive weights and retain unweighted vertices. The renderer-independent test verifies equivalent actual position deformation. At runtime unresolved skin is not partially applied.
- Weather cloud layers use distinct seeded gusts, directional offsets and altitude shear, wrapped tile offsets, floor-based negative-position tiling and guard coverage. Fast and ordinary sky passes use the same derived cloud tint instead of white fast-pass clouds.

## Validation

Six standalone C++17 suites passed with strict warnings and UBSan:
- tools/rig/test_foundations.cpp (including limited/lower-reach IK and 240-frame moving target)
- tools/rig/test_secondary_track_bake.cpp
- tools/rig/test_mesh_motion.cpp
- tools/rig/test_live_mesh_motion.cpp (live-versus-bake and fractional samples, 289-vertex stress, moving AABB/collision, seek and edit reset)
- tools/prisma/test_skin_binding.cpp
- tools/systems/test_cinematic_weather_geometry.cpp (1005 geometry cases)

tools/systems/test_live_mesh_wiring.py passed structural integration checks. GML bridge JSON and whitespace validation passed. Qt-dependent scene/rig/cache fixtures were not run; Qt development headers and a Windows rendering environment are unavailable here. No CppGen generation, full Windows build, actual editor interaction or GPU export was run.

## Limits requiring further work and acceptance

Preview preserves state only for sequential playback: it resets when seeking backwards or jumping more than two timeline frames. Per-instance solver work, mesh size, 32 live instances, 64 AABB proxies and self-contact (128 welded vertices) are bounded. Hair remains polygon-card physics; there are no generated strands, full per-vertex pin painting, cross-material stitching or exact moving triangle CCD. Movie export must bake the intended range. Actual DirectX/OpenGL parity, cache reopen and editor performance require Windows acceptance. Imported materials/audio/video/camera and all Prisma format variants, anatomical IK limits and retargeting, mob authoring, volumetric storms and persistent surface-water fields remain open; cloud visual quality is not established by source tests. No overall percentage or release readiness is asserted.
