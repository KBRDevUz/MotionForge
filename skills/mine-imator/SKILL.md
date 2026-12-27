---
name: motionforge-mine-imator
description: Create, modify, animate, diagnose and package native MotionForge/Mine-imator projects (.miproject, .miobject, .mimodel, .miframes). Use for cinematic films, rigs, Minecraft worlds, animation clips, materials, effects, cameras, lights, weather and Windows MotionForge rendering. Use this skill as the final scene-authoring workflow after importing Prisma3D or Blockbench.
---

# MotionForge — native Mine-imator-compatible authoring

## Maqsad
Asl MotionForge editorida ochiladigan, tahrirlanadigan va xavfsiz qayta saqlanadigan sahna yarating. Boshqa rendererda tayyorlangan rasm yoki video haqiqiy MotionForge sahnasi emas. **Final render faqat Windows'dagi MotionForge ilovasida.**

## Ish jarayoni
1. Brief: video davomiyligi, FPS, project tempo, aspect ratio, sahnalar, personajning original skini, ruxsatli assetlar va deliverable'ni aniqlang. Foydalanuvchi bermagan do'stlar, shaxsiy xotiralar yoki assetlarni o'ylab topmang.
2. Native sahifa yoki mavjud loyiha nusxasidan boshlang. Target build'da ochilgan va Save As qilingan kichik namuna orqali haqiqiy schema va stock model nomlarini o'rganing. Format raqamini taxmin qilmang.
3. [Native file contract](references/native-format.md) bo'yicha .miproject/.miobject/.mimodel/.miframes'ni yarating yoki tahrirlang. Stable ID, resource/template/timeline reference, parent, part_of, UV va keyframe'larni saqlang.
4. [Rigging va animatsiya](references/rig-animation.md) bo'yicha skeleton/rest pose, pivot, IK/FK, bend, walk/run, yuz va secondary motion'ni sozlang. Faqat mavjud target rig va motionni ishlating; har bir mobga bir xil rig majburlamang.
5. [Production va timing](../shared/references/production.md) bo'yicha storyboard, beat, tempo, timing, shot cut va audio'ni rejalashtiring.
6. [Kamera va kadr](../shared/references/camera-effects.md), [yoritish/material/ob-havo](../shared/references/lighting-weather.md), [world va assetlar](../shared/references/world-assets.md) bo'yicha barchasini native editorda birlashtiring. Kamera, yorug'lik, weather va effects edit qilinadigan track sifatida qolishi kerak.
7. [Windows render va acceptance](../shared/references/windows-render.md) va [diagnostika](../shared/references/troubleshooting.md) bo'yicha tekshiring. Native struktura validator'ni ishlating:

   ```bash
   python3 skills/shared/scripts/validate_native_project.py path/to/scene.miproject --portable
   ```

   Validator rendering, rig deformation yoki sahna ko'rinishini baholamaydi.
8. Yangi papkaga Save As, qayta ochish, real viewport playback, birinchi/o'rta/oxirgi va har cut'dagi Windows render, qisqa audio/video test, so'ng butun film. Har bir testni dalil bilan belgilang; bajarilmagan testni PASS demang.

## Agent uchun qat'iy cheklovlar
- Native timeline tempo bo'yicha vaqtni aylantiring, output FPS bo'yicha emas. 0.1 kadrli kalitlar faqat haqiqiy serializer qo‘llasa; oddiy editor snap o‘zgarmaydi.
- Mutatsiyada stable ID va lock'larni hurmat qiling; undo yoki alohida Save As nusxasi bilan qaytarish mumkin bo'lsin. Noma'lum JSON maydonlari, transition, model nomlari va API/tool nomlarini uydirmang.
- User taqdim etgan face/ear rigs uchun [Character Rig catalog](../../docs/ai/CHARACTER_RIGS.md) ni o'qing. Original ZIP, material, texture, hidden controllers va credits saqlansin.
- Hech qanday SDK yoki plugin runtime talab qilmang. Native MotionForge boshqaruvlaridan foydalaning.
- Hujjatdagi source/component dalillari Windows GPU yoki yakuniy vizual acceptance emas.

- User-supplied original Pharaoh, New Year hat, school desk/chair and FC5 262-entry assets/animation library: read [Verified Asset Library](references/verified-asset-library.md) before recreating models or poses. Import only through verified native catalog, preserve references and credits, use actual compatible tracks and project tempo. Render only in Windows MotionForge.

## Mandatory extended production references

- [All supported formats and compatibility boundaries](../shared/references/format-matrix.md)
- [World, model/skin authoring, particles, rigging, timeline, camera, lights, weather, shapes and materials](../shared/references/production-workbench.md)
- [Reference matching and evidence-based delivery](../shared/references/reference-matching.md)
- [Original mine-imator application, if MotionForge is not requested](../no-mf/mine-imator/SKILL.md)

Use the 274 verified bundled Character Studio entries when a relevant asset exists (including original facial rigs, Cat Ears and 33 actual native animation clips). Mandatory final export branding is applied by Windows MotionForge after rendering: visible bottom-left By MotionForge, sometimes with KBRDev or KBRAnimations. It is not an editable scene object or selectable export option. Disclose branding before delivery. Actual Windows acceptance is required; do not claim a successful render without one.

## Mandatory Minecraft native-asset rule (BLOCKING)
Read the shared world-asset policy before authoring any Minecraft world. Terrain, ground, houses, roads, trees, furniture available in the catalog, fluids, fire, vegetation and other Minecraft environment elements **must** use the actual installed native block/state, item/model, or scenery/schematic assets. Never build a world with repeated primitive Shapes, cubes, planes, or a homemade mesh that stands in for a native block. Use native water/lava and native fire (including animated textures and states); do not replace them with blue/orange Shapes. Where the target does not expose the required asset, stop and report the missing ID or unsupported importer rather than faking it. The rule applies to generated scenes, not destructive changes to an existing user-supplied scene. See the policy and run the native authoring gate before delivery.

Required for a newly authored native project: `python3 skills/shared/scripts/validate_native_project.py <project> --portable --authoring-policy`. Any violation blocks authoring delivery.
