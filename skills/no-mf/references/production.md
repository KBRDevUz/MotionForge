# Original-application production workflow

Use the shared [production workbench](../../shared/references/production-workbench.md) for shot design, geometry concepts, lighting, modeling, texture drawing, rigging, motion, materials, particle concepts, terrain, camera paths, keyframe planning and checks. **Apply only controls actually available in the original app**: the original applications do not implement MotionForge-specific weather, Lumi, Character Studio, frozen overlay, or keyframe extensions simply because an importer can read their files. Use original native alternatives below.

| Need | Mine-imator original | Prisma3D original | Blockbench original |
| --- | --- | --- | --- |
| World, blocks, items | Native block/item/scenery resources; verify installed version and asset IDs | Model/import authorized mesh and textures; construct grouped world scene | Minecraft Java/Bedrock format's block/item/entity model rules; not a world/movie engine |
| Modeling | Modelbench/native .mimodel, true part/shape pivot/UV | Native primitive and mesh editing, transform, hierarchy | Cubes, mesh, UV editor, Groups/Bones, export format restrictions |
| Skin | Real Player/Slim template and PNG skin layout | Use actual character mesh UV or imported licensed player | Actual player skin layout in Skin format; paint pixel art |
| Rig | Rigid part hierarchy, bend/keyframe where supported | Bones/weights and keyframe tools depending on version | Groups/bones in supported model format, clips; no general film solver |
| Camera/path | Real camera track and timeline, use native target/path if available | Animate actual camera transforms and FOV, available constraints only | Orbit preview is not a film camera, cannot substitute for cinema render |
| Lighting/material | Native lights, material and render settings | Native materials/textures, lights and camera effects | Texture paint, per-face UV and preview lighting; exported runtime materials are format dependent |
| Particles/weather | Native particle editor; use verified template/emitter/physics, not fake MotionForge settings | Use actual native emitter if available, otherwise author visible objects with finite counts; don't claim native weather | Model/animation event metadata where exported format supports it, not a simulator |
| Audio/text/effects | Native audio tracks, text object and camera effects (version-specific) | Actual audio/media/text component available in version, test rendering | Animation effect channels may export to game format; not full editor audio/video timeline |

In every app, establish units and scale, inspect native transforms, set correct pivots before animation, keep parent links and resources portable, build environment with real authorized textures, work in copies, use keyframe midpoint checks and validate transitions/camera cuts. Use true item atlas and skin UV layout; when source mesh lacks usable UVs unwrap it. Use visibility/alpha carefully. For animation clips use exact compatible bone names, bind pose, native time units, interpolation and no robotic motion. For reference matching follow the shared acceptance guide rather than merely copying a still frame.
