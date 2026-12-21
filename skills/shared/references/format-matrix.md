# Format and compatibility matrix — target version is authoritative

## Native MotionForge
Inspect the project serializer/loader in GmProject/scripts and the archive reader in CppProject. Start with an actual exported minimal specimen; preserve untouched fields and format revision. Native paths must be relative, case-correct and contain actual files. Reject corrupt, ambiguous, unsafe or unsupported files with a diagnostic.

| Extension | Role | How to deliver and validate |
| --- | --- | --- |
| .miproject | Editable full scene | Save As in target; validate project/render/environment, templates, timelines, resources, markers; reopen and scrub |
| .mproj / .mani | Legacy input | Use legacy loader when version recognized, convert through native Save As; never simply rename |
| .miobject | Editable object/rig package | All model resources + textures + original animation keys + credits; import into fresh project |
| .mimodel | Geometry and model part hierarchy | Validate texture_size, part pivots, nested parts/shapes, face UV and textures; import and pose |
| .miframes | Animation clip | Actual keyframe array, tempo and compatible target part names/rotation; insert into empty region |
| .miparticles | Native particle preset | Save via real particle-editor exporter; check emitter/texture/lifetime/velocity and play |
| .prisma | Prisma3D container | Inspect archive and internal native docs; select intended payload; never report extraction as scene conversion |
| .proj / .pobject / .pclip | Observed Prisma3D binary documents | Use CppProject/Prisma decoder; clip requires matching rig; no universal writer |
| .bbmodel | Blockbench 3.2–5.0 import subset | JSON + UV/texture hierarchy, select one numeric clip; inspect import report; no Molang/controller parity |
| .obj (+ .mtl, textures) | Static mesh | Vertex/faces/UV normals, material refs, scale and orientation verified; no animation in OBJ |
| .glb | Supported static mesh input | Validate glTF JSON/BIN chunks, transforms, maps; no imported skins/morphs/animation/compression unless target explicitly supports |
| .zip / RAR (verified pack) | Packaging, not native scene syntax | Safe extraction and selected project/object, or exact authorized pack hash; do not pretend arbitrary RAR is supported |
| Minecraft resource pack ZIP/folder | Game assets depending on loader | Inspect pack.mcmeta or manifest.json and real paths; Java vs Bedrock models differ; do not promise scripts, mods or UI parity |
| Minecraft schematic / world | Native scenery via editor picker | Use actual accepted format/build and version; load chunk bounds, palette, block states and coordinates; avoid modifying world's original save |
| .png / .jpg / .jpeg and supported media | Image/texture resources and background | Preserve pixel size, alpha, color space; skin needs exact UV layout; inspect actual image decoder |
| .wav / .ogg / other accepted audio | Timeline audio | Decode locally, duration and sample rate; verify trim, overlapping track, mix and encoder |
| .mp4 / .mov / .wmv / PNG sequence | Windows final output | Actual native export, video encoded at output FPS, sequence folder with expected count; test audio and watermark |

The extension list describes known editor paths, not an exhaustive guarantee that every historical file or codec imports. Before claiming any additional format, check the file picker, importer dispatch, parser and a real sample. Source export is not reverse compatibility: produce .mimodel/.miobject via the native serializer when supported; for Prisma .pobject use actual original app or validated writer, not JSON; .obj can be authored directly as documented text; .bbmodel use genuine versioned codec.

## Cross-format coordinate/time checklist
- MotionForge uses X/Y horizontal, Z up and 16 world units per block. Inspect source axis, scale, handedness and quaternion component order. Convert once. Verify +X/+Y/+Z markers, pivot and one parent-child rotated by 90 degrees.
- Local transform composition depends on app; never add parent/child Euler angles. Match actual matrix convention and bind transform. Negative scales can reverse winding: update normals/winding consistently.
- Seconds = native timeline units / actual project tempo. Export frame positions = time * tempo. Blockbench animation keys use seconds. Prisma uses version/component-dependent animation time. Do not equate duration with key count or project FPS.
- Test first key, midpoint, last key, cuts and looping seam. No fabricated missing textures, media, tracks or bones.
- Native rendering uses Windows MotionForge. A structural validator, a Linux component test, a Blender preview or an image-generation preview is not that render.
