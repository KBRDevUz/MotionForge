---
name: mine-imator-native-no-mf
description: Author and edit real original Mine-imator native projects, models, objects, animation and particles without MotionForge assumptions.
---
# Original Mine-imator
Read [native format](references/native-format.md), [original shared workbench](../references/production.md) and [handoff](../references/handoff.md). Obtain target version and a minimal native Save As; use installed Minecraft libraries and original app particle/model/timeline controls. Build native .mimodel with Modelbench or validated serializer specimen. Use .miobject for rigs (keep textures) and .miframes for clips, with actual model-specific mapping. Use native cameras/lights, actual terrain, render scenes and sound in the original app when possible. Validate native open, play, edit, save and reopen. Windows MotionForge render is separate if requested. Do not inject MotionForge-only environment keys, AI features or format numbering.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Use the corresponding original app's actual Minecraft asset catalog or supported schematic import; do not fabricate unsupported formats. The MotionForge validator is only for native MotionForge/Mine-imator JSON.
