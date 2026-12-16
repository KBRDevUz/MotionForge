# Prisma names, native resources and mesh snow — Alpha.6 follow-up

## Changes and verification boundaries

- Prisma archive and standalone conversions propagate the chosen source filename's display name to project metadata and the converted root. Opening an import uses that name instead of an internal bundle identifier; native reopen uses the saved native project name.
- Native resource paths resolve exact project/model-relative paths first; case and uniquely relocated basename recovery are bounded to the project root. Ambiguous or unsafe references remain unresolved. Model diffuse, material and normal references use the same resolver. The file-copy bridge now preserves the source for aliases and atomically commits destination data.
- Snow amount is the existing seekable climate state's snow accumulation, applied to upward-facing world-space mesh normals in Quick/Standard/Realistic color and material passes. Snow fades during melt; back/downward and steep vertical faces retain their original material, and water uses the separate freezing system. This is a visual surface coating, not mesh-ray snow deposition, exposure/occlusion simulation or volumetric snow thickness. Covered interior faces may also receive snow.
- DX11 Release previously consumed embedded precompiled inherited shader bytecode while parsing current source uniforms. All pixel, vertex and point-geometry stages now compile the expanded HLSL and use a source/profile-keyed cache in user app data. First use can take longer; shader compile failures remain visible. OpenGL compiles its own source. This implementation requires Windows shader compilation/visual validation.
- The TinyBVH MIT copyright and license are included and required by package verification. Available Qt third-party notice files are collected; inherited rights and complete source/relinking requirements remain unresolved.

## Focused tests (Linux)

The resource-path executable, snow/coating/cache contracts and project-flow suite passed on three consecutive runs. No native editor executable was built or executed.

- `g++ -std=c++17 -Wall -Wextra -Werror -O2 tools/systems/test_resource_paths.cpp -o /tmp/motionforge-resource-paths && /tmp/motionforge-resource-paths` — exact, nested model-relative, relocated absolute/relative, case-insensitive, ambiguity, containment and scan limit.
- `python3 tools/systems/test_snow_surface.py` — executes scalar production coating and checks vertex/fragment linkage and reset contracts.
- `node tools/recovery/test_project_flow.js` — 47 mocked-boundary production GML control-flow scenarios, including Prisma source name and native reopen.
- `tools/prisma/test_scene.cpp` additionally checks both standalone and user-facing bundle names, but its Qt-dependent C++ execution requires a configured native test environment.

## Pending Windows sign-off (exact patched executable)

Use a synthetic project and separately authorized local reference projects. Do not publish reference assets or logs containing their names/paths. Build/release workflows remain paused pending owner approval.

1. Run `MotionForge.exe --test "rendering/test_project/test_project.miproject" --all --agent Codex`, then repeat with `--gfx OpenGL`. Record the exact commit, GPU/driver/backend, exit code and output; inspect nonempty, nonblack PNGs against baselines when available. Check shader compile/runtime warnings. This is distinct from interactive QA.
2. In each backend open a Prisma archive and standalone project. Verify display name, diffuse/normal textures and color inheritance, listen to audio on the correct timeline, scrub camera and post-effects. Save As native; close/reopen, then compare render and timeline against before save. Never test in place against the only original.
3. Open a native scene with nested models, textures/audio and stale paths. Confirm a unique in-project asset relinks, same-path copies never delete data, and real missing or ambiguous assets still require a deliberate replacement. Test Save As and reopen.
4. Render cold snowfall on cubes, slopes, imported meshes and block scenes with multiple weather layers. Inspect sides, water, camera depth, cloud color and melt after an animated season change, including backward seek and quick/standard/realistic modes.
5. Record real interactive camera movement, right-button release, focus loss, fullscreen, update checks and install/upgrade with a disposable Windows profile.
6. Do not mark interactive GPU or distribution/license gates complete based on the focused tests or the existence of a published release.
