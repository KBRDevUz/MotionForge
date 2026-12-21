# Camera, shots, cinematic effects — MotionForge only

## Setup
Create actual native Camera object for each intended shot, not Work Camera. Confirm active camera in viewport and at render time; the main/secondary viewport can show a work camera independently of the render. Name cameras by shot and keep stable IDs. Use Cine Director / Cinematic Workspace via Ctrl+Shift+P, selected real camera, explicit shot intervals [start,end), no overlaps. Invalid/missing marker camera can fall back to native choice; verify each cut rather than relying on fallback.

MotionForge `RENDER.md` documents vertical FOV, camera override and render settings. Its --set test values are **not** native JSON names. Use correct native channels reported by editor/serializer. For camera with 16:9 aspect, vFOV 40°–60° is a useful natural starting composition, 25°–40° for a tighter portrait, 60°–80° for deliberate expansive shot. These are suggestions, not locked defaults. Vertical FOV supported range 1–170°; avoid extremes unless intended. Check subject proportions around frame edges.

## Shot craft
- **Wide establishing:** show spatial relationship, door/window/path, warm/cold visual contrast. Keep horizon level and verticals stable.
- **Slow dolly/push-in:** translation in world or camera-local forward, keep subject size change intentional. Set initial/end transforms and eased intermediate keys. Confirm no camera path passes through wall/character. A FOV change alone is not a dolly.
- **Tracking:** parent or track actual subject with supported copy/target controls; choose stable offset, not an arbitrary world-axis direction. Match target motion and preserve framing; don't parent both camera and target into a feedback loop.
- **Over-the-shoulder:** place camera behind actor's shoulder with readable silhouette and direction of gaze; no clipping through head/back or depth of field on the wrong target.
- **Low-angle/footstep:** close to surface but clear of geometry; show planted foot, motion distance and snow contact. Check camera near clipping in actual view.
- **Orbit:** choose real pivot/target, sample smooth arc and consistent distance. Screen direction remains consistent unless purposeful reversal.
- **Close-up:** adjust framing and focus on eyes/face; preserve authentic model proportions, subtle movement, restrained background blur.
- **Cut:** camera track A remains until exclusive end; B starts at next interval. No blending through unrelated set coordinates. Fades/soft transitions should be deliberate and simple. For montage use static or gentle moves with image replacement/fade; avoid unnecessary effects.
- **Camera shake:** use rotation/positional mode and small axis strengths for justified impact only. Never shake all shots or bind shake to unrelated physics; where scene supports event-driven motion, test before/after with render.

## Tracking, transforms, and export
Check camera local/world transforms, target root, parent orientation, actual forward/up, FOV, aspect/roll and clipping. Avoid manually guessed rotation-axis conversions on imported cameras. In Prisma3D compare known source screenshots and sample pose; horizontal FOV to vertical only when source confirms units and convention. When copying camera IDs, preserve or update shot references. Check shot A last rendered frame, B first rendered frame and every cut during playback.

## Native effects
Work through camera inspector and native camera effects as supported by selected track. Use actual effect type IDs from `action_bench_camera_effect` / saved project; do not invent a shader.
| Effect | Authoring rule | Test |
|---|---|---|
| Depth of field | Set actual subject focus depth, moderate in-focus range, small blur, avoid hiding story | Focus changes at cut + sharp eyes/object |
| Bloom | Use bright sources/emission, soft threshold/transition and restrained intensity | Check bright snow & window not blown out |
| Exposure/tonemap | Lock baseline per project; use camera override only when intentional | Compare skin, highlight & dark detail across shots |
| Color correction | Warm interior and cold exterior while keeping skin consistent | Check neutral colors; avoid oversaturation |
| Vignette/grain | Subtle, purposeful, not a substitute for lighting | Inspect image at final resolution |
| Lens dirt/CA/distortion | Only for intentional optics; avoid heavy fake glitches | Edge crop, realistic readability |
| Frozen Glass | Native camera effect; opacity, opening, tint; parent to correct camera | Actual alpha edge and clear center; no black rectangle |

For frozen glass: Create → Camera Effects → Frozen Glass or command palette Create Frozen Glass camera effect, select active shot camera. Keyframe opacity 0→1 or back; opening/tint adjust to composition. Native filesystem asset is `GmProject/datafiles/Data/Render/FrozenGlass.png`, supplied RGBA with transparent center. This is a 2D overlay, not physical frost. For physical window placement use Material Studio frozen glass overlay on separate pane-aligned surface, preserve UV and original texture. Don't bake into background as opaque image.
Supported Lumi native channels from source (when eligible): `camera-effect/frost.opacity` 0–1, `camera-effect/frost.opening` 1–2. Confirm capability and review edits; no guessed AI tool commands.

## Acceptance
Frame each subject at final aspect. Check headroom, leading room, horizon, cuts, clipping, focus, alpha, camera motion on seek and playback, and camera-specific render settings. Windows MotionForge renders first/middle/last and cut neighbors. A camera appearing correctly in a Work Camera preview is not proof final renderer uses it.
