# Editable OBJ and GLB import

Use **Home → OBJ / GLB**, **File → Open**, asset import or drag a model into MotionForge. The optional Windows Setup Open with association also accepts the two extensions without replacing existing default apps.

- Wavefront `.obj`: polygon geometry, object/group and material boundaries, positive and relative negative face indices, UVs, vertex normals or generated face normals. Keep corresponding `.mtl` and image files next to the OBJ or inside its source folder. Common diffuse, opacity, normal, bump (converted to normals), roughness, metallic and emissive maps are supported; missing local images produce warnings and editable fallback colors.
- glTF 2.0 binary `.glb`: indexed or unindexed triangle primitives, strips and fans; the active scene's node transforms are baked into geometry. Base color, opacity, metallic/roughness, emissive and normal texture/factors are converted into native resources. Embedded PNG/JPEG and safe local image references are supported. Normalized UVs retain the true non-square texture proportions.
- Each material group becomes an independent native model part. Select the root for position, rotation and scale; expand the root in the timeline to select an individual material part. Use Materials to adjust color, opacity, texture, normal, roughness, metallic and emissive properties and keyframe supported values. Enable material maps in project render settings to render mapped surface properties. The converted source resources are stored under `Projects/imports` instead of modifying the downloaded source.
- Save your scene as a native MotionForge project. The original input file is never overwritten.

## Limits

Initial static mesh compatibility, not an arbitrary modeling-suite replacement. GLB skinning, animation, morph targets, vertex colors, optional material extensions and separate ambient occlusion maps are not imported. Required extensions, sparse accessors, texture transforms, multiple UV sets, non-triangle primitives or malformed unsupported geometry can be rejected. Materials are approximated to the existing renderer (not identical to glTF PBR), texture wrapping/sampler differences and distinct map UV transforms are not implemented. OBJ line/point elements are not imported. The current mesh geometry converter uses Y-up source axes and 16 native units per source unit; adjust object scale if required.

Imports are bounded to 128 MiB per input, 250,000 triangles, 2,048 groups and limited decoded/generated texture budgets. Absolute, remote or out-of-tree referenced files are never fetched. Warnings are recorded in the conversion report. Native Windows DX11/OpenGL visual fidelity, save/reopen and interactive control behavior require additional interactive QA.
