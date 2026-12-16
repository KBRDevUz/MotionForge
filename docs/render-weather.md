# Weather and export performance

> **Compatibility note:** Weather-specific passages document the earlier Alpha.6 renderer. Current 1.0 preparation source retires Dynamic Weather; export preview is a separate feature. SDK 6 render output is a completed-image RGB stage only, not a replacement renderer. See [current platform](sdk-platform-v6.md).


## Weather geometry and render passes

Weather uses deterministic world-space vertex buffers in the camera's neighborhood, plus seeded lightning anchors near the scene origin. The buffers are reused across color, camera depth, lighting and progressive sample passes. Density is bounded to 300/600/900 particles. Rain/snow use crossed quads, hail uses eight-triangle ice geometry, and plane impacts add splash rings or hail bounces. Positions follow timeline time and environment wind, including optional analytically integrated gusts. Weather settings and continuous controls use native Environment keyframes, project serialization and undo/redo. See [Dynamic weather](dynamic-weather.md) for controls, compatibility and validation details.

Precipitation is submitted to the relevant scene passes for combined output, individual diagnostic outputs, and the `ALL` grid, including its combined tile. Its normal, material, fog and auxiliary coverage therefore comes from the same geometry. The material explicitly disables glow and clears the auxiliary glow color before drawing, so it cannot inherit glow from the last rendered timeline object. Precipitation still occludes other geometry according to the normal depth and blending rules.

Weather geometry is excluded from picking, shadow-map depth and transparent-background exports. Ground clipping and impacts use the built-in plane. Authored snow cover raises and whitens that plane; ground wetness adjusts its material. Arbitrary scene collision, snow deposition on meshes, generated thunder audio and volumetric simulation are not implemented. Storms add their own emissive/glow geometry and derived ambient/sky flashes, while precipitation clears inherited glow state.

## Export preview

Hidden Realistic movie preview skips intermediate sample-buffer unpack operations, but the final sample is always unpacked for encoding. Image exports retain intermediate unpacking because the existing cancellation behavior saves the partially rendered image. No quality settings are lowered. This optimization requires GPU output parity tests with preview on/off.

## Native validation still required

Source review and GML translation do not establish GPU output correctness. A full native build and the following application checks remain required before release:

| Check | Expected result |
| --- | --- |
| Render rain and snow with a glowing timeline object last in the draw order | Weather does not acquire that object's glow or glow color. |
| Compare combined output with the `ALL` grid | The combined tile includes the same precipitation; its depth, normal and material tiles include the corresponding weather geometry. |
| Inspect diffuse, fog, glow and other supported diagnostic outputs | Weather contributes the appropriate material or occlusion data without disappearing solely because a diagnostic output was selected. |
| Export the same scene with preview on, off, and toggled during rendering | Final encoded frames match; toggling changes presentation without changing quality. |
| Cancel a partially rendered image export | The existing partial-image save behavior remains intact. |
| Change weather and density, undo/redo, then save and reopen | The selected mode and density are restored correctly. |

Run the applicable checks in Quick, Standard and Realistic modes. On Windows, verify DirectX and OpenGL. No GPU parity result or performance percentage is claimed by the current focused tests.
