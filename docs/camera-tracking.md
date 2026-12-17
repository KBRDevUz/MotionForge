# Model-attached camera tracking

Select a scene camera (not the work camera). Open **Camera → Model tracking**.
Choose a model in **Follow target (Look At)**, or parent the camera to a model in the timeline.
The tracking target is the first valid link: explicit Look At target, model parent, then Copy Position target.
Only scene geometry is accepted (characters, equipment, models/parts, items, blocks, structures, scenery and shapes).

Choose **Front**, **Left**, **Right**, **Rear**, one of four three-quarter views, **Top**, or **Low angle**.
Selecting a preset enables Track model without changing the model. Disable **Track model** to return to ordinary camera movement and constraints.
The target selector shares the existing Look At link; clearing it restores hierarchy/copy-position fallback.

- **Follow model rotation**: follow the horizontal model heading; switch off to keep the selected side fixed in world space.
- **Horizontal / vertical angle**: customize the preset or animate around the target.
- **Follow distance**: camera radius in scene units; **Focus height**: vertical offset from the target pivot.
- Presets, distance, focus height, angles and tracking switches use the existing keyframe/undo/save pipeline. Angles interpolate on the shortest arc.
- The native tracking basis uses -Y as the front viewing position around an unrotated target and Z as up, regardless of displayed axis labels. Imported meshes may define their front differently; adjust horizontal angle if needed.
- The same resolved world-space camera matrix feeds viewport rendering, image/video export, camera textures and camera outlines; existing projection and camera effects still apply.
- Older projects have tracking disabled by default. Tracking overrides camera position/rotation while active; it is not collision avoidance or automatic occlusion correction. Focus height is not computed from the model bounds.

Source math and contract tests: `node tools/ui/test_camera_tracking.js`. Windows DirectX 11 / OpenGL interactive playback, save/reopen and rendered image/video validation remain necessary.
