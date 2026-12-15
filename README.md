# MotionForge

MotionForge is an independent animation-editor development project built on the imported Mine-imator / Simply Upscaled (MI SU) codebase. It retains the original GML editor architecture, CppGen translator and native C++ renderer while adding new features incrementally.

## Current development

- Persistent export preview controls.
- Prisma3D scene import: modern and legacy polygon geometry, hierarchy, UVs, material timelines, transform animation, runtime skinning, cameras, lights and resolved audio clips. Unsupported projection, shader, clip-mixer and video behavior is preserved and reported; native viewport/render parity still needs application QA.
- Dynamic weather: keyed rain, snow, hail, storms, wind gusts, lightning, ground snow cover and wetness, with deterministic timeline sampling.
- Physics baking: fixed-step gravity, sphere/box collisions, static colliders and linked chains, written to editable native keyframes with undo.
- Cinematic cameras: movement presets, target tracking, native paths, seeded shake and lens squeeze, integrated with existing timeline controls.
- Blockbench `.bbmodel` import: format 3.2–5.0 hierarchy, cubes/meshes, textures and selected numeric animation clips become editable native objects.
- Performance improvements with output-correctness checks.

The application target is now **MotionForge** (`MotionForge.exe` on Windows). Existing .miproject, .miobject, .mimodel and render-preset formats are retained. The internal GameMaker project filename remains `GmProject/Mine-imator.yyp` to preserve toolchain compatibility.

## Build

Follow [BUILD.md](BUILD.md) for native C++ build prerequisites. The original GML project can be used for upstream development, but MotionForge's native features require the C++ target.

## Prisma3D workflow

Import or drop `.prisma`, `.proj`, `.pobject`, `.pclip`, or a ZIP containing native documents. The converter prepares a `.miobject` scene with its dependent resources, then uses the editor's normal insertion and undo/redo path. Keep the generated bundle together and open the `.miobject` for the complete scene. Standalone clips create editable source-ID target folders; they do not automatically attach to an existing rig.

See [the import guide](docs/prisma-import.md) for supported features and practical limits, [the observed format notes](docs/prisma-format.md) for the decoder contract, and [focused verification commands](BUILD.md#prisma-import-verification) for the native tests and conversion CLI. Source files are never rewritten by conversion.

Current compatibility work covers typed transform properties in preflight, separate material/node animation targets, and source-precision-aware frame boundaries. The regression suites exercise these cases with synthetic files; the original modern and legacy projects are checked privately. These checks validate data preparation, while native application playback and render parity remain separate release requirements.

## New system guides

See [dynamic weather](docs/dynamic-weather.md), [physics](docs/physics.md), [cinematic cameras](docs/cinematic-camera.md), and [Blockbench import](docs/blockbench-import.md) for controls, persistence, supported behavior and practical limits. These additions retain the native C++/GML architecture. Focused tests and clean GML translation validate code/data contracts; native desktop rendering and interaction remain separate release checks.

## Upstream credits

MotionForge was founded by **Khamroqulov Doniyor (kbrdev)**. MotionForge's branding and new development are distinct from the original upstream project's authorship.

Original Mine-imator by David Andrei and contributors; Simply Upscaled Build by YogaindoCR and contributors. See the imported source history, upstream notices and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- https://github.com/stuffbydavid/Mine-imator
- https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build

MotionForge is not an official release of Mine-imator. Upstream attribution, links and compatibility data are retained.
