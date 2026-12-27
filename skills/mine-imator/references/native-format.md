# Native MotionForge file authoring — schema va xavfsiz tahrir

## Contents
- Source of truth va fayl turlari
- Input/output contract
- Native JSON va references
- Timeline va channels
- Geometry, transforms, resources, portability
- Export va diagnostics

## 1. Source of truth
Repo root'dan `AGENTS.md` va `docs/ai/MINE_IMATOR.md` ni o'qing. Native version va serializer/loader juftliklari:
- `GmProject/scripts/project_save_start/project_save_start.gml`, `project_load_start`: file format/created_in. Format 33/35/36 uchraydi; bir xil sonli boshqa fork dialekti bo'lishi mumkin (Vexel 46 uchun maxsus adapter bor). Hech qachon format raqamini shunchaki oshirib compatibility yasamang.
- `project_save_objects`, `project_save_template`, `project_save_timeline`, `project_save_resource`, `project_save_values`, `project_load_find_save_ids`, `project_load_timeline`: haqiqiy field names, IDs, assets, keyframes, migration.
- `app_startup_lists`: native type names, channel keys, transition names; `tl_value_default`, `tl_value_clamp`, `tl_value_interpolate`: value type va ranges. E'tibor: JSON channels enum nomi bo'lgan string; runtime enum integer emas.
- `project_save_project`, `project_save_environment`, `project_save_render`, `project_save_markers`: project settings, native atmosphere va shots. Target build'dan Save As namuna doimo dominant.

| Fayl | Ishlatish | Saqlanishi kerak |
|---|---|---|
| .miproject | To'liq editable sahna/film | project, render/environment, timers, templates, timelines, resources, markers |
| .miobject | Reusable model/prop/rig va track'lar | model, textures, local dependencies, IDs, keyframes |
| .mimodel | Native geometry/part source | actual part names, dimensions, pivots, UV, parent tree |
| .miframes | Reusable native animation clip | matching part mapping, tempo, key times/values, loop boundary |

Don't invent .mimodel/.miframes schema. Export a minimal known-good object/clip from target version, inspect the exact bytes before writing. Preserve untouched fields, package originals where permitted.

## 2. Native JSON writing
1. Read a saved reference from same version. Open UTF-8 (support BOM for incoming files), reject duplicate keys, NaN and Infinity, do not accept JSON-with-comments as native JSON.
2. Root `format`, `created_in` follow the app, not a claimed version. Native scene uses `project`, `render`, `environment`, `templates`, `timelines`, `resources`; `markers` optional.
3. Each template/resource/timeline has a stable unique save ID across tables. Preserve IDs when editing, allocate collision-free IDs when duplicating, rewrite all dependent links together. `root`, `default`, `minecraft`, `null`/empty and certain negative technical IDs have specific meanings in loader; never use them as ordinary object IDs. Match the source dialect; not all reference fields accept all sentinels.
4. A timeline record connects `temp`, `has_temp`, `parent`, `part_of`, `part_root`, `parts`, `model_part_name` and `parent_tree_index`. Preserve hierarchy and part references, inherited flags and hidden/locked rig controls. Validate acyclic parent chain ending in root. Do not make absent template a random existing ID.
5. Resources have `id`, `type`, `filename` and type-specific metadata. Use actual file paths relative to project; keep filenames unique/case-correct. A resource for an original schematic, font or image is not a placeholder ID.
6. Write only in a copy. Write UTF-8 JSON atomically (temporary file, validate, replace your own generated file). Never edit private user's original project in place without permission. Retain the app's Save As behavior.
7. Run structural preflight then open in MotionForge. If it rejects file, compare the serializer/loader and log; do not bypass format checks.

## 3. Timeline
Serialized track has `default_values`, sparse `keyframes` object keyed by numeric strings, and `current_values` for nonanimated state. The app serializes values only when different from defaults. For reliable generated animations:
- Set track `animated` consistently. Explicit full initial pose where necessary using actual keys; preserve existing default semantics. Never confuse state and delta.
- Preserve `POS_X/Y/Z`, `ROT_X/Y/Z`, `ALPHA`, `BEND_ANGLE` and other supported channel names; exact scales and camera/light properties must be read from value-name list. For color use actual serializer representation; render test override colors use BGR integers per RENDER.md, not CSS hex text.
- Native seconds-to-timeline position = seconds × project.tempo. Fractional positions allowed to feature-supported precision; Use fractional keys only when the target supports them. Avoid duplicates like "1" and "1.0"; preserve sparse map keys intentionally, numeric not lexicographic order.
- Use verified transition strings `linear`, `instant`, `bezier`, `easeinoutquad`, `easeinoutcubic` etc; transition placement follows native serializer/loader. For contact and cuts, prevent interpolation overshoot using the original timeline curve controls.
- `markers` hold `id`, `position`, `name`, `color`; native shot fields `motionforge_shot_camera` and `motionforge_shot_length` refer to real camera and positive length. Use non-overlapping half-open intervals [start,end). Test exact boundary and last included frame.
- Preserve actual camera and light tracks (`camera`, `camera_effect`, `point_light`, `spot_light`); use native effect type names. Work-camera navigation is not a shot camera.

## 4. Geometry and coordinates
MotionForge world X/Y horizontal, Z up; 16 scene units per Minecraft block. Minecraft block registry and source formats can use Y as up. Map via actual importer; never swap axes twice. Use saved world/local transform evidence, not guessed Euler orders.
- Choose native stock Minecraft models, correct proportions (Slim vs standard player), texture layout and actual part identifiers. Keep attached clothing/rigs on correct parent.
- For a non-root child use local transform. To reparent preserving world: compute newLocal = inverse(newParentWorld) × oldWorld in consistent matrix convention; let native editor handle decomposition where possible. Verify world pose, rotation and scales.
- Custom Rotation Point: enable per-track pivot, then set coordinates or use gizmo Move tool where provided. Pivot movement should not accidentally move rendered part. Test with 90° and return to neutral before animation.
- Keep texture references independently, face winding, normals, alpha, UV islands, material maps and correct UV scale. Test front/back/side and transparent layers. Do not solve missing files by painting white.
- For text: create native text object, correct real font resource/licence, alignment and optional face-camera. Check UTF-8 characters and actual glyph availability in render (not just the viewport).

## 5. Structural preflight
`python3 skills/shared/scripts/validate_native_project.py path/to/scene.miproject --portable`
The validator catches duplicate IDs/keys, broken structural links, cyclic parent chains, invalid numeric time and unsafe/missing resource paths in portable mode. It intentionally does not implement all native migration semantics or shader/physics/render checks. For legacy source validate current Save As result; investigate warnings on special resource paths. Use [render acceptance](../../shared/references/windows-render.md) after passing structural checks.

## 6. Concrete native key-authoring recipe (patch a verified seed, not a standalone file)
1. On the exact target build Save As a tiny scene containing one native camera, one point/spot light, an Environment track, one correctly textured Slim Player and its actual child parts. Use the app's saved scene as seed. Inspect every created track type, IDs, its default_values and generated keys; keep the entire seed hierarchy and resources.
2. Plan a 3-second moving camera shot at project tempo 30, positions 0, 45, 90. Read the selected camera's initial local position and actual pose (camera must already look at intended subject). Example moving horizontally from X=120 to X=128 to X=136 through a verified clear corridor; only POS_X changes, not other components. Native field examples below are an **edit plan**, not a complete file or an API envelope:
   ```json
   {
     "0":  {"POS_X": 120, "CAM_FOV": 48, "TRANSITION": "easeinoutquad"},
     "45": {"POS_X": 128, "CAM_FOV": 48, "TRANSITION": "linear"},
     "90": {"POS_X": 136, "CAM_FOV": 48, "TRANSITION": "easeinoutquad"}
   }
   ```
   Apply values to the camera's actual keys using captured complete pose/default semantics. Avoid overwriting other existing channels or poses; move along a measured path and verify interpolation direction in native editor. If the shot drifts out of frame, key actual local rotation or use verified tracking. Do not literally use these positions in an unrelated scene.
3. Add real point/spot light keys using supported LIGHT_STRENGTH/LIGHT_COLOR etc.; read the actual saved scalar/color conventions and ranges. Add Environment track keys (ENV_WEATHER_MODE, ENV_SNOW_WIND_MODE/DIRECTION/SPEED where supported) using the weather guide, not guessed effect settings. Use camera-effect track for CAM_FX_FROST_OPACITY/OPENING/TINT only if the effect type is actual Frozen Glass.
4. Create a native actor idle/walk/door pose with actual part track IDs discovered from seed (never guessed name or UUID). For each key, capture full baseline pose, change intended absolute channels (e.g. BEND_ANGLE or ROT_X only on eligible part). Author starting and end contact, then middle poses. Test actual local axes and native transition, avoid angle jumps.
5. Save native copy and run the validator. Use project-specific screenshots/markers rather than a fake source image. Validate view and Windows export at every cut and contact. Package the verified native scene; if unavailable, deliver source plus NOT RUN note.

