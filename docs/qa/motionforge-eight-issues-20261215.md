# MotionForge: eight-item editor/import regression gate (15 December 2026)

> **Release/build hold.** The repository owner requested that **all automated, manual, Windows and lightweight CI builds remain disabled until every item is fixed**. CI workflow triggers and job gates are intentionally paused on `main` and this development branch. Do not remove the guards, merge this branch, tag, or publish a release to bypass the gate.

This document tracks source fixes separately from independent verification. The exact reference Prisma3D sample was supplied privately for diagnosis and **must not be added to the public repository, release assets, CI artifacts, screenshots, or test logs**.

| # | Problem | Current source change | Must pass before declaring fixed |
|---|---|---|---|
| 1 | `Unrecognized Prisma3D document version` | B5/B6 2026 headers; four-element `.pobject` tables; 14-field clip placements; synthetic fixtures | Import the privately provided archive in Windows UI without mutation, confirm all converted objects, media and clips, close/reopen and report, compare to source |
| 2 | Imported materials and colors not editable | Native model color tint exposure and serialization; model-part texture type fix; roughness/metallic controls on imported meshes | Edit color, alpha, material, maps, roughness and metallic on several real imported parts; save/reopen; undo/redo; verify output frames |
| 3 | Weather not using native particle system | **Source candidate, not verified.** Rain and snow now load their shipped `Particles/Weather/*.miparticles` sprite appearance and emit transient native `obj_particle` instances through a shared initializer and the native sprite renderer. Wind/ground trajectories are still sampled analytically to support seeking; hail and invalid-preset fallback retain geometry. | Integrate existing particle emitters and presets into weather timeline/export (with deterministic seeking, undo/history, quality scaling, wind, collision); avoid duplicate effects, memory leaks and huge particle counts |
| 4 | Storm/dark clouds immobile | Storm drift now independent of optional global wind switch and follows deterministic timeline/wind | Verify moving layered storm clouds over multiple timestamps, camera motion and both graphics backends |
| 5 | MotionForge render settings ignored by imported Prisma scene | Imported cameras default to **Use project render size**, while preserving the source size as metadata; materials retain native renderer params | Verify changes to project output resolution, quality, shading, lighting, fog, post-processing and camera FOV in preview and exported frames |
| 6 | Work camera cannot orbit | Removed prolonged `mouse_still` gate that suppressed right-drag motion; retained initial warp protection and bounded displacement | RMB orbit/pan/fly, high DPI/low DPI, multiple monitors, cursor lock, focus changes, camera tracking and undo where applicable |
| 7 | Bone/weight paint/hair editing missing | Imported PBone nodes labelled `Bone: ...` and retained as editable model-part transforms. Follow-up corrects native IK target cache, effector convergence and quaternion blend, plus zero/near-zero skin influence cleanup in the experimental rig core. These are source candidates, not visual editor integration. | **Not fixed fully:** visual weight painting with 4 influences and stable undo, IK/FK handles, hair/chain/cloth authoring UI, joint/tool settings, save/reopen and real mob tests |
| 8 | Fullscreen crashes with Windows exception | Reordered DX11 swapchain resize/resource release and recovery path, plus source-wiring checks | Windows DX11+OpenGL fullscreen toggle, resource allocations, dynamic displays/DPI, low memory/pagefile, closing/reopening, exact exception code; fix any remaining allocation failures |

## Required validation, in order

1. Complete the missing **native particle weather integration** and **production rigging/secondary-motion UI**; treat source-only changes as provisional.
2. Audit the entire change set for camera, color, renderer, multi-clip and particle regressions. Keep user files unchanged, no implicit overwrites.
3. With the owner authorizing build re-enablement **after** source fixes, run one consolidated regression CI + **one** Windows x64 verification build from the final immutable SHA; avoid builds from intermediate commits.
4. Perform real GPU and interactive tests on the Windows executable with native and Prisma3D sample projects; save a report identifying which renderer and import cases passed.
5. Only after all gates are green, merge deliberately and prepare a release candidate. Distribution/legal clearance remains independent under `LICENSE_AUDIT.md`.

The source-level amendments already present in this branch do **not** justify declaring that all eight issues are solved.

## Native weather follow-up

The rain/snow bridge uses the native particle type and renderer without adding spawners to the user's timeline, changing authored project resources, or consuming project save IDs. Temporary native instances are cleared on cache changes; native preset types are released by the render lifecycle. This is not the full timeline-spawner update algorithm: environmental sampling remains analytical and bounded. The native GPU render, visual appearance, preset fallback, ground impacts, random seeks, render passes, memory use and editor undo/save/reopen still require Windows validation. No compilation, automated test or workflow re-enablement was performed in this follow-up.

## Rig foundation follow-up

The existing native bend-IK solver now caches unblended target/pole coordinates without overwriting them and measures iterative convergence at the end effector instead of the fixed root. The experimental arbitrary-bone solver calculates the full IK pose before applying local quaternion blend; weight paint/erase outputs no redundant zero-weight entries and remain normalized. Added focused regression assertions, not executed under the build hold. This does **not** implement visual mesh weight brushing, full imported-rig IK handles or secondary-motion hair/cloth authoring, which remain blockers.
