# Editing studio: curves, material presets and procedural shapes

## Material presets

Select an editable surface in the timeline, then open Materials. Matte, Glass, Metal, Ceramic, Plastic and Emissive set opacity, roughness, metallic and emissive together as one undoable native action. Existing diffuse, material and normal map assignments remain untouched. The values can be edited and keyframed. Glass is a translucent, low-roughness approximation using the current renderer; it does not implement physical transmission, IOR, dispersion or refractive ray tracing. A material texture can take precedence over scalar roughness or metallic; disable mapped materials for direct scalar control. Enable material maps to render normal/material textures.

## Procedural shapes

Choose Shapes in the creation panel, then Torus or Capsule. Tube thickness or capsule length can be adjusted before creating the object and in the library. The original Sphere profile is also available. Existing detail, smooth shading, inversion, UV offset/repeat/mirror and diffuse/material/normal texture settings work with these shapes. Geometry uses analytic normals, bounded tessellation and fits within the existing sphere bounds. The template's `shape.mf_profile` and `shape.mf_profile_ratio` fields preserve the selected profile on save, reopen, duplicate and history operations. Legacy template and timeline type IDs are unchanged; older versions will interpret the new profile as a sphere.

## Keyframe curve editor

For an animated selection, open the curve button in the timeline header or Edit curve under Keyframe properties. Drag either handle or use the numeric controls. Presets include Linear, Ease in, Ease out, Ease in-out and Overshoot. X is bounded to 0–1. Y can go outside 0–1 for overshoot. Apply writes the native Bézier transition and four existing control-point values as a single undoable keyframe operation. Cancel and window-close leave the project unchanged. The existing interpolation evaluator is used at runtime; the preview graph is not merely decorative.

The timeline distinguishes instant (amber), eased (teal), custom Bézier (violet) and linear keys. Explicit track color tags and selection highlighting take priority. Markers use compact readable chips. Home recent projects use responsive compact cards; every open path honors unsaved-work confirmation. Save/discard/cancel prompts use the native styled dialog, with safe Cancel on close; when a new unsaved project requires Save As, navigation is aborted until the save succeeds.

## Verification boundary

Run `node tools/ui/test_editing_studio.js` and `node tools/ui/test_reui_deep.js`. The first exercises production mesh math, normal/winding/UV bounds, grid layout and persistence/action contracts. CppGen clean translation checks source integration. Native Windows compilation and interactive DX11/OpenGL rendering, transparency ordering, and modal behavior still require release and interactive QA. This is a development change; the approved Alpha.9 tag and release artifacts are unchanged.
