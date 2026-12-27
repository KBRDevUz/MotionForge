---
name: motionforge-blockbench
description: Author or import Blockbench .bbmodel models and numeric animation clips for MotionForge. Use for Minecraft cubes, polygon meshes, UVs, textures, bone hierarchy, humanoid/mob rigs, animation sampling, import reports and cinematic scene finishing in Windows MotionForge.
---

# MotionForge — Blockbench authoring/import

## Maqsad
Haqiqiy Blockbench model/animation source'dan editable MotionForge rig va asset oling. Blockbench — model va clip manbasi; butun filmning kamera, light, weather, scenery va render qismi native MotionForge'da.

## Ish jarayoni
1. Model format/versiya, units, texture resolution, UV layout, bone hierarchy va kerakli animation clipni aniqlang. Original .bbmodel nusxasini va barcha texture/credits'ni saqlang.
2. [Blockbench model contract](references/blockbench-conversion.md) ni o'qing. Cubes/mesh, outliner UUID, local pivot, rotation, face orientation, texture alpha va clip channel'dan boshlang. Bevosita mavjud namuna va importer schema'siga amal qiling.
3. Source'da neutral pose va clipni tekshiring. Numeric x/y/z keyframe, clip seconds, supported interpolation va per-bone mapping ishlating. Expressions, locators yoki effects'ni mavjud bo'lmagan imkoniyat sifatida yasamang.
4. MotionForge native import orqali kerakli clip yoki bind pose'ni tanlang. `blockbench-import-report.json` ni o'qing. Unmapped animator, unsupported channel, missing texture va clip modifiers haqida foydalanuvchiga aniq xabar bering.
5. Save As .miobject yoki .miproject qiling. Head, torso, limbs, pivots, mirrored parts va walk/run'ni viewport'da tekshiring; original hierarchy'ni flatten qilmang.
6. [MotionForge native rig/animation](../mine-imator/references/rig-animation.md) va [native authoring](../mine-imator/SKILL.md) bilan filmni davom ettiring.
   - [Production/timing](../shared/references/production.md)
   - [Camera/effects](../shared/references/camera-effects.md)
   - [Light/material/weather](../shared/references/lighting-weather.md)
   - [World va asset resolution](../shared/references/world-assets.md)
   - [Windows render acceptance](../shared/references/windows-render.md)
   - [Troubleshooting](../shared/references/troubleshooting.md)
7. Native output'ni `python3 skills/shared/scripts/validate_native_project.py path/to/model.miobject --portable` bilan tekshiring; keyin real Windows MotionForge'da import va vizual tekshiruv.

## Qat'iy
- Stock moblarni modelga mos rig bilan ishlating. Rigid attachment va skinned deformation bir narsa emas; unsupported weighted mesh'da "Weight Painting ishladi" demang.
- Blockbench preview final render emas, boshqa renderer ishlatmang. **Film faqat Windows MotionForge'da render qilinadi.**
- SDK/plugin API, uchinchi tomon scriptlari, arbitrary .bbmodel encoding yoki fake textures ishlatmang.

- User-supplied original Pharaoh, New Year hat, school desk/chair and FC5 262-entry assets/animation library: read [Verified Asset Library](../mine-imator/references/verified-asset-library.md) before recreating models or poses. Import only through verified native catalog, preserve references and credits, use actual compatible tracks and project tempo. Render only in Windows MotionForge.

## Mandatory extended production references

- [All supported formats and compatibility boundaries](../shared/references/format-matrix.md)
- [World, model/skin authoring, particles, rigging, timeline, camera, lights, weather, shapes and materials](../shared/references/production-workbench.md)
- [Reference matching and evidence-based delivery](../shared/references/reference-matching.md)
- [Original blockbench application, if MotionForge is not requested](../no-mf/blockbench/SKILL.md)

Use the 274 verified bundled Character Studio entries when a relevant asset exists (including original facial rigs, Cat Ears and 33 actual native animation clips). Mandatory final export branding is applied by Windows MotionForge after rendering: visible bottom-left By MotionForge, sometimes with KBRDev or KBRAnimations. It is not an editable scene object or selectable export option. Disclose branding before delivery. Actual Windows acceptance is required; do not claim a successful render without one.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Required for a newly authored native project: `python3 skills/shared/scripts/validate_native_project.py <project> --portable --authoring-policy`. Any violation blocks authoring delivery.
