# MotionForge authoring skills

Read a matching SKILL.md before starting. Use these as production instructions for both human editors and AI agents; use the actual target application's files and controls, not extension names alone.

| Destination | Native / import workflow | Original application only |
| --- | --- | --- |
| Mine-imator / MotionForge | [Native authoring](mine-imator/SKILL.md) | [Mine-imator](no-mf/mine-imator/SKILL.md) |
| Prisma3D | [MotionForge conversion](prisma3d/SKILL.md) | [Prisma3D](no-mf/prisma3d/SKILL.md) |
| Blockbench | [MotionForge conversion](blockbench/SKILL.md) | [Blockbench](no-mf/blockbench/SKILL.md) |

## Required common references

- [Format and compatibility matrix](shared/references/format-matrix.md)
- [Modeling, animation, materials, world, camera and effects](shared/references/production-workbench.md)
- [Reference matching, edit safety and handoff](shared/references/reference-matching.md)
- [Existing production and timing guide](shared/references/production.md)
- [Verified asset library](mine-imator/references/verified-asset-library.md)
- [Native schema and serializer](mine-imator/references/native-format.md)
- [Rigging and performance](mine-imator/references/rig-animation.md)

Render a MotionForge project only in the actual Windows MotionForge application. No alternate renderer may be reported as the final MotionForge output. The app's final image/movie compositor applies mandatory bottom-left **By MotionForge** branding, sometimes followed by KBRDev or KBRAnimations; keep it visible and disclose it before handoff. Never hide a watermark in the project, trick a user into accepting it, or claim that external frame editing is impossible.

For original-format deliverables without MotionForge, follow [no-mf](no-mf/README.md). Do not force a MotionForge import or claim a proprietary writer exists when it does not.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Required for a newly authored native project: `python3 skills/shared/scripts/validate_native_project.py <project> --portable --authoring-policy`. Any violation blocks authoring delivery.
