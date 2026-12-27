# No MotionForge: original native application workflows

Use this directory when the user asks for genuine files for the original app, not a MotionForge conversion. These are independent instructions, not aliases to the MotionForge importer. Verify actual app version and round-trip source with the original app. A matching filename extension or importer acceptance alone does not prove native compatibility.

- [Mine-imator](mine-imator/SKILL.md): original native .miproject, .miobject, .mimodel, .miframes and particle workflows.
- [Prisma3D](prisma3d/SKILL.md): genuine application-created .prisma/.proj projects, objects and clips; observed format limits.
- [Blockbench](blockbench/SKILL.md): versioned .bbmodel, cube/mesh and game format export.
- [Common authoring workbench](references/production.md)
- [Delivery, reference matching and rendering](references/handoff.md)

Do not invent an API, exporter, native property name, binary layout or a working file. If the original app cannot run in the current environment, deliver only a verified compatible editable format or clearly described instructions, and mark open/playback/render NOT RUN. For MotionForge-specific authoring, use the parent skills instead.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Use the corresponding original app's actual Minecraft asset catalog or supported schematic import; do not fabricate unsupported formats. The MotionForge validator is only for native MotionForge/Mine-imator JSON.
