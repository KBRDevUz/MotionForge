# Native lighting, materials, atmosphere, fog and snow

## Lighting approach
Start with one key light and environment. Use soft fill and restrained rim only if needed. Set native light pose and test depth/range before brightness. Existing native point/spot light inspector supports color, strength, range, size/soft shadows, spot radius/sharpness and related settings. Use actual channel names such as LIGHT_STRENGTH, LIGHT_RANGE, LIGHT_COLOR only when selected track advertises them. Light values are engine units, not physical lumens unless documented.
- Interior cabin: warm fireplace/lantern practical light (warm amber suggestion), larger soft ambient; use emissive textures on actual lights/props and supporting point/spot for illumination. Position lights so furniture occludes and shadows reveal detail. Avoid pure white flat room, burnt orange skin or black inaccessible geometry.
- Exterior winter: colder environment, sky tint and soft indirect fill, subtle contrast. Keep readable silhouette and subtly illuminated snow. Distant door can use low-intensity white illumination and native emission; test glow does not overwhelm doorway.
- Time of day: Environment native sky-time and sun angle controls; adjust sunlight strength/specular color/ambient. Actual time/angle relationship via native editor wheels; do not invent degree-to-hour conversion, inspect saved fields. Keyframe gradual sun movement when story requires.
- Use shadows, SSAO, indirect light and reflection knobs selectively; inspect real render with transparency. Unrealistically oversized lights and harsh dark shadows can reveal mesh backside issues.
- For sun rays, enable native godrays and configure strength/density carefully; inspect volumetric light visibility with fog. Camera exposure override only if shot-specific, not to conceal missing texture/light.

## Material Studio
- Choose actual native material controls, assign original texture through file chooser. Keep base/diffuse, normal and packed PBR separate. Verify No packed PBR / SEUS / LabPBR format matches source; do not treat normal map as base color.
- Roughness controls reflection sharpness, metallic controls material response, emission contributes brightness; opacity and texture alpha are separate. Set appropriate scalar values and inspect material preview plus actual scene. No generic shader/plugin needed.
- Glass: separate transparent pane and appropriate roughness; don't make invisible walls for collision. Use reviewed transparent shadows/alpha mode where target renderer supports them. Material Studio applies a portable material package (.mfmatreial/.mfmaterial as accepted by app) with actual embedded images where within limits. Preserve user texture/credits and avoid changing unrelated selected objects.
- Frozen glass overlay preset applies original RGBA frost texture, scalar roughness, defaults packed and normal maps; use an overlay surface just in front of glass, align UV, avoid z-fighting. Check exact texture path and clear center. For camera frost use separate native camera effect; don't confuse it with material.
- Test color and alpha on both light/dark backgrounds, two views and render. PNG with transparent pixels must preserve alpha; don't save JPEG as a transparent input.

## Dynamic Weather
Use Environment → Dynamic Weather or Cinematic Workspace → Atmosphere. Native weather is opt-in and supports deterministic variation at absolute timeline time, not per-frame unseeded reshuffle. Select mode appropriate to story (clear, rain/snow/blizzard or other actual UI variants); don't manually duplicate flakes when native weather active.
Native UI ranges from `tab_weather.gml` (percent values in UI; internally several normalized):
| Setting | UI range | Guidance |
|---|---|---|
| Density | Low/Medium/High (0/1/2) | Start medium; increase only if necessary |
| Intensity | 0–100% | Snowfall strength, keyframe for transition |
| Speed | 10–400% | Fall-speed multiplier, avoid unrealistic speed |
| Brightness | 0–200% | Adjust particle visibility to scene lighting |
| Size | 10–400% | Avoid oversized foreground particles dominating shot |
| Area | 3–7 | Bounded world-cell domain; verify coverage |
| Gust | 0–300% | Use small variation, retain continuity |
| Seed | 0–65535 | Fixed seed for deterministic seeking/output |
| Settling time | 0–10 seconds | Adjust visible landing persistence |
| Temperature | -50 to 50 | Match weather/accumulation behavior |
| Snow cover / buildup rate | 0–100% each | Balance roof/ground coverage and buildup |
| Buildup start | 0–3600 seconds | Intentional scene-time onset |
| Lightning / interval | 0–200%; 2–120 sec | Only in appropriate storm |
| Wetness | 0–100% | Verify material appearance after applying |
Changes use native Environment track where available, preserving keyframes/undo. Some editor settings are static project state; verify actual keyframable channels in installed version. Never assign raw percent to normalized channel directly.

### Snow wind and collision
Modes Scene(0) follows scene wind, Custom(1) independent snow-only wind, Calm(2) no custom directional drift. Custom direction 0° +X, 90° -Y, 180° -X, 270° +Y, normalized 0≤angle<360; speed 0–64 scene units/second. Gust separate. Scene general wind may also affect foliage etc; custom snow mode should not unexpectedly change all scene materials.
Test by fixed camera, sample three headings and calm. Seek first/mid/last, reverse; flakes should appear random spatially, deterministic same time/seed, not perfectly synchronized streaks. Upstream emission padding/domain cap means extreme gusts or tall domains can reach a drift cap. Don't claim infinite domain.
Native exposed-surface coverage samples actual geometry. Test ground, flat roof, overhang, closed house, transparent pane, stair/partial-block and slanted wind path. Use roof cover mode if desired; Ground only is legacy blanket mode. Verify snow doesn't appear through intended obstacles and grounded snow does not flicker or teleport. If collisions fail, inspect actual collidable geometry and area before blaming shader. Avoid manually layered snow over native cover unless explicitly desired as static scenery.

### Fog
Use existing Environment fog mode and physical fog toggle when supported; inspect distance, size, height, custom color, sky fog and object color. For believable winter mist use density/distance that preserves nearby silhouettes and progressively obscures far landmarks. Hold camera stable to compare depth layers. A flat uniform gray overlay is not physical depth fog. Fog and camera DOF are independent; use godrays and atmospheric color carefully. Inspect against near dark, mid object and far bright sky; test both viewport and renderer.

## Source verification
`GmProject/scripts/action_env_weather`, `tab_weather`, `weather_state`, `project_save_environment`, `render_world`, `render_fx_overlay`, `CppProject/Cinematic/WeatherGeometry.hpp`, `CppProject/UI/MaterialStudio.hpp`, `RENDER.md` are repo source anchors. Native weather geometry/numerical tests do not replace Windows render or visual roof collision check.
