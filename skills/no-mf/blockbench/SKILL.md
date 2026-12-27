---
name: blockbench-native-no-mf
description: Author genuine versioned Blockbench native .bbmodel files and supported game/exchange assets, with correct UUID, UV, texture, grouping and numeric animation.
---
# Original Blockbench
Read [native format](references/native-format.md) and [original shared workbench](../references/production.md). Confirm actual target model format before modeling: Java block/item, Bedrock entity, Generic model, Skin and other formats have different constraints. Use real cubes/meshes, UV editor, texture PNG, groups and bone pivot; animate in Animate workspace only when model format supports it. Save .bbmodel, export target format via correct codec; reopen, inspect UV and play clip. Do not present viewport orbit as a cinema camera, nor promise native movie export. Use [handoff](../references/handoff.md).

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Use the corresponding original app's actual Minecraft asset catalog or supported schematic import; do not fabricate unsupported formats. The MotionForge validator is only for native MotionForge/Mine-imator JSON.
