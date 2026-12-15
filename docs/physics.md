# Physics baking

MotionForge has an opt-in native physics solver for moving scene objects, colliding primitive bounds and pinned chains. The solver writes ordinary timeline keyframes. Playback, scrubbing, reverse seeking, project save/load and movie export use those keyframes and do not run a second simulation.

## Use it in the editor

1. Put the objects you want to simulate at the scene root. Model parts, cameras, lights, audio, paths, folders and particle emitters are not physics bodies.
2. Select an object and open **Timeline editor → Information → Physics**.
3. Choose **Dynamic** for a moving body, **Static** for a stationary obstacle, or **Off** to exclude it. Settings apply to the selected eligible, unlocked root objects.
4. Choose **Box collider** or **Sphere collider**. The box is the world-aligned bounding box of the object's visible starting pose. The sphere is centered on that box and uses the largest initial half-extent as its radius; it does not enclose all box corners. Very thin axes receive a minimum half extent of `0.05 * block_size`.
5. Set mass, bounce, friction, air damping, initial velocity and gravity scale. Velocity uses internal scene units per second; the axis labels follow the editor's Y-up/Z-up display setting. Gravity is downward on the internal Z axis at `9.81 * block_size` units per second squared, multiplied by each body's gravity scale.
6. Place the timeline marker at the starting frame and set **Bake frames**. **Bake all enabled bodies** simulates every enabled physics body in the project, including unselected static colliders. It includes the rounded starting frame and the ending frame: a value of 120 creates 121 samples per dynamic body.
7. Play or scrub the resulting animation. One Undo restores the original keyframes and animated state for every affected body. Redo restores the prepared result without recomputing it.

When the environment's ground is visible, the solver also uses the infinite plane at internal `Z = 0`. Hide ground to disable that collision plane, or add a root object in Static mode as a raised platform or wall. Static bodies must retain their starting translation, rotation and scale throughout the bake interval. Animated obstacles are rejected instead of silently being simulated at the wrong position.

Paths, copy-position constraints, frame skip and positional shake must be disabled on participating bodies during the bake. These features would otherwise override the generated position keys. Static bodies also reject copy-rotation, look-at and copy-scale constraints and rotational shake, since those can move the bounds without changing the stored transform values. The action checks these settings before replacing any keyframes.

## Pinned chains

Place two or more separate root objects along the desired chain, select them and press **Pin and link selected**. Their order in the timeline determines their link order. The first becomes a static anchor; the rest become dynamic sphere bodies connected by center-to-center distance joints. Rest lengths come from their positions at the starting frame. Adjacent linked bodies do not collide with one another, while other bodies still participate in collision detection.

This operates on existing visible objects, making a bead chain or segmented rope. It does not generate rope geometry, skin a mesh, or rotate a bone to face the next segment. **Unlink selected** removes the selected bodies' connections while retaining their other physics settings.

Links are saved by stable timeline ID. Exporting a linked object includes its referenced chain bodies. Imported links are remapped through the normal project ID mapping; a missing target blocks the bake until the chain is unlinked or rebuilt. Duplicating a selected chain links the new bodies to their new copies. When only one linked body is copied, it retains its existing external anchor. The original bodies and links are unchanged. Undo/Redo uses the ordinary duplicate operation.

## What is simulated

- Translation under gravity, initial velocity and exponential air damping
- Sphere–sphere, sphere–box and box–box collision with inverse-mass-weighted impulses
- Ground collision, restitution and tangential friction
- Static colliders and iterative distance constraints
- A fixed 240 Hz simulation clock, with bounded additional collision substeps for fast motion
- Resampling at the project's output FPS, including fractional FPS and the final frame

The solver works with a copy of the initial scene and does not use global random state. Both 30 FPS and 60 FPS output sample the same simulation trajectory at their shared times. High-speed motion that exceeds the bounded collision resolution returns a diagnostic instead of silently crossing thin colliders.

The bake prepares all output tracks before creating a history entry. Native errors, incompatible drivers, moving static colliders or missing targets leave the source keyframes intact. Integer output frames are merged with existing fractional frames. Original keys outside the bake interval are retained. Within the interval, non-position values are sampled from the source and interpolation becomes linear between baked samples. As with other baking operations, inserting interval boundaries can change interpolation between neighboring original keys; Undo restores the exact original keys.

## Limits and unsupported behavior

This is a bounded translational solver. It does not implement contact torque, rolling, oriented box collisions, convex hulls, per-triangle terrain collision, continuous collision detection, or deforming colliders. Its adaptive substeps reduce tunnelling within an explicit speed/size limit; they are not a claim of continuous collision detection.

Collider bounds are fixed from the starting pose. Existing rotation, scale and child animation are sampled for display but do not change those collision bounds during the bake. Use separate static primitive proxies for irregular scenery, and use suitable starting bounds for animated characters. The ground plane does not model water, wet-surface friction, snow depth or weather forces.

Skinned ragdolls, angular joints, cloth, hair and soft-body simulation are not implemented. A distance chain is not an articulated ragdoll or a cloth solver. Native editor playback, Undo/Redo interaction and DirectX/OpenGL rendering still require a full Windows application validation pass.

Bounds protect the editor from unbounded work and memory allocation:

| Limit | Value |
| --- | ---: |
| Participating bodies | 128 |
| Editor output samples per action | 4,096 |
| Native output samples | 16,384 |
| Editor bake intervals | 1–900 frames |
| Native bake intervals | 1–1,800 frames |
| Elapsed simulation time | 30 seconds |
| Output FPS | 1–240 |
| Native request size | 2 MiB |
| Collision subdivisions per 240 Hz tick | 64 |
| Pair checks per bake | 150,000,000 |

If a bake exceeds a limit, reduce its duration/body count or increase the smallest collider size. Failure discards the prepared result; it does not partially replace the animation.

## Code and validation

`CppProject/Physics/Physics.hpp` is the dependency-free C++17 kernel. `PhysicsJson.cpp` validates the request and encodes the complete result using the Qt JSON facilities already used by MotionForge. `Function/Physics.cpp` exposes the `motionforge_physics_bake(string) -> string` native function. The GML scripts integrate the body settings, project serialization, stable IDs, native action, keyframe sampling and history.

Focused tests:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -O2 -I CppProject \
  tools/physics/test_physics.cpp -o test-physics
./test-physics

g++ -std=c++17 -Wall -Wextra -Werror -O2 -fPIC -I CppProject \
  tools/physics/test_physics_json.cpp CppProject/Physics/PhysicsJson.cpp \
  $(pkg-config --cflags --libs Qt5Core) -o test-physics-json
./test-physics-json
```

The tests check elapsed-time integration, shared samples across output frame rates, repeatability, fractional endpoints, restitution, friction, mass weighting, all three collider pairs, thin-wall handling, embedded-body separation, pinned chains, stacking, malformed data and resource limits. The native function bridge and GML scripts must also pass the clean CppGen translation gate. These checks do not replace an interactive application and GPU test.
