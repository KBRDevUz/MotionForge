# Cinematic cameras

MotionForge extends the existing Mine-imator camera, path, constraint and camera-effect systems. Cameras remain native timeline objects. Generated moves are ordinary editable keyframes, and lens/shake controls use the existing project value serializer.

## Camera movement presets

1. Select a camera and open **Keyframe > Camera > Cinematic camera**.
2. Move the timeline marker to the beginning of an empty interval.
3. Set **Move duration (seconds)** and **Travel / orbit radius**.
4. Choose a preset and press **Create camera move**.

| Preset | Movement |
| --- | --- |
| Push in / Pull out | Move along the camera's local forward axis |
| Truck left / Truck right | Move along the camera's local horizontal axis |
| Crane up | Move along the camera's local up axis |
| Orbit left / Orbit right | Sweep 90 degrees around a point one radius ahead of the initial camera |
| Path move | Advance the native Follow path offset by the selected travel distance |

Moves use smooth acceleration and deceleration, sampled once per project frame. Each sample becomes an ordinary keyframe with linear interpolation between samples, so the motion remains reproducible while scrubbing or rendering fractional frames. The first generated key preserves the current transform. Parent-space placement and native hierarchy transforms still apply.

The generator accepts 0.1–30 seconds and at most 3,600 frame intervals per operation. It leaves existing keys intact and disables **Create camera move** if any key already occupies the requested interval, including either endpoint. Move the marker after existing animation to append another move. Camera orbit and position/rotation-copy constraints must be disabled before generating a move. A camera already following a path accepts the Path move preset; other presets require unlinking that path first.

One undo operation removes the entire generated move and restores the camera's previous animation. Redo restores the same saved keys rather than recomputing a new trajectory. The camera instance, its children and external references remain in place. The preset operates on the active camera shown in the editor.

For an open path the endpoint is limited to the path length. A closed path continues to use native wrapping. The preset follows an existing path; create or edit spline/path points with the normal Path tools. The orbit center is a fixed point ahead of the initial transform, not an automatically moving target rig.

## Target tracking

The Cinematic camera panel exposes the existing **Look At** and **Follow path** controls. They retain native keyframes, blending, save/load and undo behavior.

Look At rotation offsets are now numeric degree inputs. Previously, the displayed offset toggles called copy-position actions and changed a different constraint. Negative values and both display-axis conventions are supported.

Camera aiming blends across the shortest angular arc, retains the current heading for a directly vertical target, and preserves the original pose for a coincident target. Rendering and the camera outline resolve the target's final position for the current frame, even when its timeline appears later than the camera. This avoids sampling the previous frame's target pose. The stored pre-aim matrix is reused, so repeated samples do not compound the aim blend.

Target tracking changes orientation. Use parenting, a path or the existing copy-position constraint when the camera must also follow a moving subject's position. Movement preset generation is disabled while position-copy constraints are active to avoid silently replacing the rig's intended motion.

## Shake presets and repeatability

Add a **Camera effect > Camera shake** object under the camera, then open its shake controls. The presets are **Off**, **Handheld**, **Walking** and **Impact**. They set rotational strengths and per-axis speeds through the existing keyframe/undo actions. Impact is a strong shake style; keyframe its amount down to zero when a short impulse is needed.

**Shake seed** chooses a repeatable noise phase without changing the global random generator. Preview, export and the camera outline use the same sampling function. Sampling depends only on the current timeline frame, project tempo and effect values; it does not depend on playback direction or how many frames were previously rendered.

Seed `0` retains the original shake inputs for existing projects. Seed changes are stepped at the actual keyframe boundary rather than interpolated through intermediate random phases. Amounts and speeds retain their existing animation behavior. Camera-specific effects continue to override global effects by type.

## Anamorphic capture squeeze

**Lens squeeze** changes the camera's horizontal projection. Presets provide `1x`, `1.33x` and `2x`; the supported range is `0.25x`–`4x`. It is a keyframable camera property named `CAM_LENS_SQUEEZE` in project values, with a default of `1` for old projects.

This is squeezed capture, not an automatic change of export dimensions. At `2x`, the camera captures twice the horizontal field of view into the same pixel width. Desqueeze the result horizontally by `2x` in a video editor to restore proportions. The UI states this explicitly. A spherical `1x` camera keeps the previous projection unchanged.

The same projection is used by scene rendering, point-light culling, sunlight cascade fitting and camera outlines. The squeeze factor participates in the sunlight shadow-cache fit settings, and each view caches its own value for gizmos and selection. Work-camera and light-source projections retain `1x` behavior.

This feature does not simulate lens-element optics, anamorphic streak flares or automatic oval bokeh. Existing depth-of-field aperture/stretch and bloom controls can still be used as separate artistic effects. Export pixel dimensions remain fixed, including when squeeze is animated.

## Verification

Run the headless camera checks from the repository root:

```sh
node tools/camera/test_cinematic.js
```

The checks execute the actual pure GML camera helper source with small engine-primitive adapters. They cover spherical projection compatibility, horizontal capture scaling, legacy seed-zero inputs, stable forward/reverse sampling, frame-rate-independent shake time, angle wrapping, coincident/vertical targets, late target movement, movement endpoints and orbit radius, non-destructive preset guards, and projection/cache call-site consistency.

The matrix adapter isolates the camera algorithm from native matrix decomposition; these checks do not validate DirectX/OpenGL output. The repository's clean CppGen translation checks validate GML parsing and resolution. Full application verification still requires opening the Camera panel, inserting a move, undo/redo, saving/reloading, and comparing work-view/camera-view/export behavior in the Windows build, including both graphics backends.
