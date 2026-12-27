---
name: motionforge-prisma3d
description: Produce and import Prisma3D-compatible .prisma, .proj, .pobject and .pclip assets for MotionForge. Use for scene conversion, animation duration, quaternion/hierarchy, material and texture resolution, camera/light/audio mapping, missing asset recovery and finishing an imported cinematic in Windows MotionForge.
---

# MotionForge — Prisma3D authoring/import

## Maqsad
Prisma3D source hujjat yoki original archive'dan MotionForge ichida tahrirlanadigan native sahna oling. Source formatni taqlid qilib fayl kengaytmasini almashtirish taqiqlanadi. Final kamera, yorug'lik, world, effects, weather va video **faqat Windows MotionForge** ichida yakunlanadi.

## Ish jarayoni
1. Source extension, versiya va real parser orqali formatni aniqlang; original nusxaga tegmang. Source va output folderlar alohida bo'lsin. .pclip har doim mustaqil sahna emas — matching scene/rig kerak.
2. [Prisma3D import contract](references/prisma-conversion.md) ni o'qing. Actual document, hierarchy, bind pose, curves, quaternion, camera, material, textures, audio, video va duration inventory tuzing. Noma'lum component'ni soxta qiymat bilan to'ldirmang.
3. Native MotionForge import picker'dan foydalaning. Faqat extraction bo'lgan natijani editable scene deb hisoblamang. Source yaratish uchun haqiqiy format namunasini yoki qonuniy exporter'ni ishlating; format writer yo'q bo'lsa native MotionForge authoringga o'tib, foydalanuvchiga ochiq ayting.
4. Conversion report'ni o'qing. Har bir missing texture reference, original path, resolver bosqichi, sabab, relink natijasi va unsupported animation channel'ni yozing. Sog'lom materialni boshqa assetning yo'qligi uchun almashtirmang.
5. Imported native project'ni Save As qiling. Camera/light/transform/animation/UV parity'ni birinchi, o'rta, oxirgi kadr va cutlarda source reference bilan tekshiring. Quaternion sign continuity va child-parent transformni ayniqsa tekshiring.
6. Filmning qolgan qismini [MotionForge native skill](../mine-imator/SKILL.md) bilan tugating:
   - [Story, production, timing, audio](../shared/references/production.md)
   - [Camera, cuts, effects](../shared/references/camera-effects.md)
   - [Light, PBR, fog, snow va wind](../shared/references/lighting-weather.md)
   - [Asset, world, resource packs](../shared/references/world-assets.md)
   - [Windows-only native render va QC](../shared/references/windows-render.md)
   - [Muammolarni aniqlash](../shared/references/troubleshooting.md)
7. Native output uchun `python3 skills/shared/scripts/validate_native_project.py path/to/converted.miproject --portable` ni ishga tushiring. Bu faqat strukturaviy preflight, haqiqiy render emas.

## Muhim chegaralar
- Importer o'qiy oladigan animation curve, geometry, camera, light, audio va material kanalini actual report bilan tasdiqlang. Video assetlarni saqlash video-texture playback degani emas.
- Original media yo'q bo'lsa exact missing reference saqlansin. Soxta original texture, fake render yoki foydalanuvchi tasdiqlamagan reenactment yaratilmang.
- Render va release'ni chalkashtirmang. Windows app/asset mavjud bo'lmasa renderni NOT RUN deb belgilang.

- User-supplied original Pharaoh, New Year hat, school desk/chair and FC5 262-entry assets/animation library: read [Verified Asset Library](../mine-imator/references/verified-asset-library.md) before recreating models or poses. Import only through verified native catalog, preserve references and credits, use actual compatible tracks and project tempo. Render only in Windows MotionForge.

## Mandatory extended production references

- [All supported formats and compatibility boundaries](../shared/references/format-matrix.md)
- [World, model/skin authoring, particles, rigging, timeline, camera, lights, weather, shapes and materials](../shared/references/production-workbench.md)
- [Reference matching and evidence-based delivery](../shared/references/reference-matching.md)
- [Original prisma3d application, if MotionForge is not requested](../no-mf/prisma3d/SKILL.md)

Use the 274 verified bundled Character Studio entries when a relevant asset exists (including original facial rigs, Cat Ears and 33 actual native animation clips). Mandatory final export branding is applied by Windows MotionForge after rendering: visible bottom-left By MotionForge, sometimes with KBRDev or KBRAnimations. It is not an editable scene object or selectable export option. Disclose branding before delivery. Actual Windows acceptance is required; do not claim a successful render without one.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Required for a newly authored native project: `python3 skills/shared/scripts/validate_native_project.py <project> --portable --authoring-policy`. Any violation blocks authoring delivery.
