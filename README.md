# MotionForge

**Status: architecture decision / integration not yet built.**

MotionForge will retain the existing Mine-imator Simply Upscaled (MI SU) GML/C++/Qt application, including its UI, renderer, controls and timeline. No Rust rewrite, redesign or additional general-purpose 3D formats are in scope.

## Upstreams

- [Official Mine-imator](https://github.com/stuffbydavid/Mine-imator)
- [MI SU](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build)

Use MI SU as the functional baseline; compare its loaders and scene evaluation against the corresponding official Mine-imator version. Record exact upstream revisions, verify redistribution terms for code/assets/dependencies before incorporating them, and preserve required notices. Do not blindly merge divergent projects or assume permission merely because a repository is public.

## Required integration

1. Reproduce an unmodified MI SU build and baseline UI/behavior.
2. Restore official Mine-imator native project/model/object/keyframe compatibility in MI SU. Separate version-specific parsing and defaults; compare transforms, parenting, pivots, bending, materials, keyframes and interpolation against the original application.
3. Add a minimal Prisma3D native importer in the existing language stack. Support only verified native project/container/object/animation formats, including version differences and embedded or referenced video, audio, images, fonts and unknown assets. Preserve unknown data and original files. Do not treat file inspection as functional scene import.
4. Import video assets with frame-accurate timing, seeking, synchronization and bounded memory decoding; identify any unsupported codec or scene feature explicitly. Do not silently discard it. Native Prisma3D export/round-trip editing is a separate validation requirement; do not claim full support before tests.
5. Test against actual MI, MI SU and Prisma3D fixtures; compare UI screenshots and rendered frames, and measure performance on low-end hardware. No original file may be overwritten during import.
6. Build and package only after compatibility and license checks pass.

The existing Cargo project and Rust inspector are preserved as an experimental format-research artifact, not the new application runtime. No real Prisma3D video fixture or verified native build has been established yet. User-supplied project archives are not committed to the repository.

## Non-goals

New renderer, UI redesign, full Rust migration, AI features, cloud features, FBX/OBJ/glTF import, or unrelated features.
