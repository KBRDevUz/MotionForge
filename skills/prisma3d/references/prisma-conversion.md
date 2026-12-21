# Prisma3D → MotionForge — authoring and conversion contract

## Contents
- Supported inputs and source inventory
- Conversion, transforms and hierarchy
- Animation and cameras
- Material, texture and missing-assets recovery
- Audio, video and native finishing
- Verification matrix

## 1. Source format and importer
Author only a verified Prisma3D document/archive: .prisma, .proj, .pobject and .pclip. Read actual native samples as data. Do not rename arbitrary JSON or ZIP as valid Prisma3D. The converter's source of truth:
- `CppProject/Prisma/PrismaDocument.hpp`: observed document syntax, typed scalar/maps, IDs/version.
- `PrismaGeometry.hpp`, `PrismaTransform.hpp`, `PrismaModel.cpp`: geometry, axes, quaternion/matrix, materials, resources, scene conversion.
- `PrismaAnimation.hpp`: source clip curves, tangents and duration, quaternion channels.
- `PrismaArchive.cpp`: safe archive extraction and conversion mode.
- `tools/prisma/test_document.cpp`, `test_geometry.cpp`, `test_animation.cpp`, `test_scene.cpp`, `test_archive.cpp`: component fixtures, not visual acceptance.

Before conversion:
- Identify source file/version, hash original, preserve source bytes; inventory each document, scene node, hierarchy/ID, geometry, skin bindings, material slots, texture paths, clip timing/FPS/interpolation, cameras/lights and audio/video.
- Use native import picker. Archive scan can show files without scene conversion. If extraction-only, no objects were added; select actual supported document/scene and convert. Standalone .pclip requires matching scene/rig or explicit target mapping, never attach by a coincidental display name.
- Keep ZIP entry structure. Reject traversals, absolute paths, symbolic links/reparse points, duplicate unsafe destinations and encrypted/untrusted executables. Import user media as data; no archive scripts are executed.
- Import into a new destination folder, leaving originals and existing scene untouched. Choose native project Save As after successful conversion. If a true Prisma writer is unavailable, author .miproject and explain; no pseudo-Prisma binary.

## 2. Hierarchy and geometry
Record world orientation: MotionForge X/Y horizontal, Z up, 16 scene units per Minecraft block. Source transform may differ; use converter's actual axes/handedness/units. Use test objects with one arrow per axis and a rotated parent-child pair to detect double conversion.
- Preserve source IDs, materials per mesh/submesh, local TRS, matrix hierarchy, bone parent, bind pose, skin influence/weights and triangle winding; no flatten unless intentional and disclosed.
- Normalize quaternions, choose equivalent sign for continuity (if dot(q0,q1) < 0, negate q1 before interpolation), evaluate quaternion channel curves appropriately before decomposition. Compose local under parent. Do not treat four quaternion components as Euler angles or linearly interpolate discontinuous Euler axes.
- For negatively scaled/mirrored nodes ensure handedness, normals and front/front-face winding remain correct; UV winding/rotation depends on actual source. Inspect a directional texture with asymmetric marks to validate orientation.
- Concave polygon triangulation, degenerate faces and unsupported primitive/mesh metadata must remain visible in conversion report. Verify actual silhouette and materials after conversion, not just face count.
- For skinned mesh check bind/rest pose and deformation under at least two extreme child transforms. Keep rigid Minecraft part attachments distinct from vertex skinning.

## 3. Time and animation
Read source clip duration, source start/end, FPS and unit of key times. PrismaAnimation handles observed scalar Unity-style curves and source time scaling; do not assume every frame is a second or vice versa. Use exact source values and measured destination project tempo.
- Source seconds = (source frame - source origin) / source fps **if** source uses frames; actual seconds otherwise. Destination position = destination start + seconds × target project tempo.
- Preserve source placement/start offset, duration and end time, interpolation/tangents (including stepped, linear and continuous segments when supported). If a feature is unsupported, bake only proven evaluated values and state what was approximated.
- If curve channels have mismatched key times, evaluate the union of relevant times/resampling required by real converter. Use source/rest values for unspecified channels; don't zero scale/visibility. Retain frame coverage to the *last source key/clip tail*, including objects or cameras that move only late.
- Compare original pose at start, about 25%, halfway, 75%, last key, shortly before/after each camera cut. Check parent transform, rotated quaternions, static pose and timeline playback. Do not loop early to hide missing late animation.
- Confirm `sourceKeys`, `destinationKeyframes`, `mappedAnimationChannels`, `unmappedAnimationChannels`, source/destination duration/last frame from report where present. Count is not equivalence: compare transforms and native rendered images.

## 4. Cameras and lights
- Translate source camera local position and full orientation once with the converter; derive world forward/up using the actual source convention. Test a near subject and far landmark. Check roll, horizon, look direction and parent motion from known points.
- Compare vertical FOV (MotionForge camera FOV is vertical in RENDER.md). If source explicitly provides horizontal FOV, convert fovV = 2 atan(tan(fovH/2)/aspect), with degree/radian conversion; do not convert if already vertical. Preserve actual output aspect and active shot times. Investigate source changes of FOV, camera clipping near/far and active-camera switches in converter report; don't claim unavailable fields imported.
- Confirm each source light type, position/color, energy, range and animation. Native light units are not guaranteed identical to source physical units; adjust visually with reference images. MotionForge final lighting/effects are native edit tracks.
- Camera view should match first/middle/last shot; fix imported native camera and keyframes through MotionForge. Use [camera-effects](../../shared/references/camera-effects.md) for the finishing pass.

## 5. Texture resolution, material mapping and missing-assets manager
For each source material maintain record: node/mesh/slot, source ref, embedded key/path, exact external candidate, final extracted file, decoded dimensions/alpha, UV mapping and conversion result.
Resolution order: validated embedded image → exact source-relative path → exact external asset in original archive/subfolder → unambiguous user-approved relink. Do not globally search and substitute by same basename if duplicates exist; case and content matter.
- Never overwrite healthy texture to fill a missing reference. Collision-safe filenames/namespace preserve distinct materials. Inspect diffuse/base color, packed/normal maps and alpha separately. Source atlas requires actual resolution and UV islands, not per-face guessed colors. Alpha channel retain lossless where appropriate.
- For missing images, write exact name/reference/path, resolver attempts, reason, affected material/slot, and relink result. Keep unresolved asset visible. Native Asset Manager is for actual relinking. Any importer diagnostic fallback is not the real original.
- Reopen and check all material controls, recolor/opacity on a copy, and a transparent render against light/dark backgrounds.
- `motionforge-conversion-report.json` records `missingAssets`, `missingTextureReferences`, `textureIssues`, geometry and animation diagnostics; `motionforge-source-metadata.json` records source metadata. Save these alongside project. Where source supplies images, compare them rather than adding generic replacement art.

## 6. Audio/video and final scene
Keep audio and video assets intact and relative, original timing and labels. Link actual sound files and check native offsets and play. Source archive may preserve video files without converting video-texture playback; do not say embedded video plays natively unless confirmed. Use labelled memory slots where originals not supplied. Finish scene with native MotionForge shot cameras, material studio, environmental lighting, weather and World Studio. Windows renderer is the only final renderer.

## Acceptance matrix
| Test | Evidence |
|---|---|
| Archive extraction/import | Actual output folder, conversion report and native project |
| Texture preservation | Exact path + alpha/UV check + unresolved list |
| Hierarchy/skinning | Known neutral & two deformed poses |
| Animation | Matching first/mid/last and every cut; full playback |
| Camera | Active shot, FOV, orientation and reference view |
| Audio | Actual preview/movie sample with sync |
| Save/Load | Extract elsewhere, reopen native editable project |
| Final render | Windows MotionForge frame files and original-quality comparison; unavailable is NOT RUN |

## Imported skin-weight repair in Alpha 17
For a successfully imported genuine skinned mesh, use MotionForge's native Weight Painting workspace rather than editing the original Prisma archive. Verify the real model and its source bind data, then follow [rig-animation](../../mine-imator/references/rig-animation.md#alpha-17-weight-painting--actual-native-workspace). The per-instance override does not repair a missing source texture or invalid source geometry; relink original assets first. Do not fabricate a skin-weight payload or treat the independent imported skin preview as proof that the native Windows final render is correct.
