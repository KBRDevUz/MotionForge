# Blockbench authoring instructions

Use a valid .bbmodel project from Blockbench or a supported export. Read existing .bbmodel fixtures and CppProject/Blockbench importer before generating JSON. Never merely rename another format to .bbmodel.

- Choose the correct model format; preserve texture resolution, texture UUID references, embedded image or relative PNGs, UVs, cube extents, pivot/origin, rotation and face orientation. Use consistent scale and Minecraft proportions.
- Model groups/bones have stable unique UUIDs; outliner must reference actual groups/elements, contain no cycles and preserve local hierarchy. Skinning and arbitrary meshes depend on importer support; for rigid Minecraft parts use bone attachment and actual pivots.
- Store named animation clips with correct duration and time units, valid animator/group UUIDs and position/rotation/scale keyframes, interpolation and pre/post values where supported. Preserve bind pose. Avoid unsupported expressions; bake only what must be baked and document it.
- Open in Blockbench first. Import through MotionForge's native Blockbench picker; choose the intended animation/bind pose and save extracted resources locally. Verify missing textures, bone parts, pivots, range, easing, camera, viewport and final render in MotionForge. Export scenes as native .miobject/.miproject when compatibility requires it.
