# Dynamic weather

> **Historical Alpha.6 guide — removed from current runtime.** This page documents the former Dynamic Weather system, not an active SDK 6 feature. The 1.0 preparation source retains legacy serialization fields for compatibility but no longer draws or exposes Dynamic Weather. Use independent Particle Studio emitters and the [SDK 6 provider guide](sdk-platform-v6.md).


MotionForge's Environment controls now drive eleven weather appearances, including fog, mist, rain, snow, hail and storms through the native timeline, undo history, project files and rendering pipeline. A scene without an Environment timeline uses project-wide settings. Once an Environment timeline exists, weather controls edit its values and keyframes in the same way as the existing sky and wind controls.

## Modes and controls

| Mode | Geometry and behavior |
| --- | --- |
| Clear | No precipitation or lightning. Authored snow cover and ground wetness remain available for thawing and drying shots. |
| Rain | Wind-slanted streaks with short expanding splash rings at the built-in ground plane. |
| Snow | Slower drifting flakes, with directional wind and optional gusts. |
| Hail | Small octahedral ice particles, with a deterministic bounce against the built-in ground plane. |
| Storm | Rain, thick dark cloud layers, seeded branched lightning, and derived ambient/sky/cloud flashes. |
| Drizzle | A lower particle budget with smaller, slower rain streaks. |
| Downpour | Faster, denser rain and a heavily overcast sky. |
| Blizzard | Faster, denser snow with additional gust variation and thick grey clouds. |
| Overcast | Cloud and sky darkening without precipitation. |
| Mist | Light low-level haze with a longer visibility range, controlled by Weather intensity, wind and Fog settings. No rain or snow particles. |
| Fog | Denser height-aware atmospheric haze, shorter visibility and more diffused light. No rain or snow particles. |

Precipitation Density selects the geometry budget: up to 300, 600 or 900 particles in 75 camera-neighborhood cells. Fog and Mist produce no precipitation geometry; use Weather Intensity to adjust atmospheric haze instead. Intensity scales that budget from zero to full; Drizzle multiplies it by 0.45, while Downpour and Blizzard multiply it by 1.3, always capped at 900. The last particle's width tapered at fractional counts. Hail has eight triangles per particle, streaks/flakes have four, and a splash ring has twelve. A visible lightning strike has ten crossed-ribbon segments. The system creates no per-particle scene instances.

The existing **Wind** controls provide direction, base directional strength and timing. **Wind gusts** adds a nonnegative oscillating multiplier to precipitation motion, from zero to 300% additional strength. Displacement uses the analytic integral of gust velocity; it is not multiplied by the current gust value each frame.

**Weather seed** is an integer from 0 to 65,535. It determines particle placement and lightning timing/shape without changing the application's global random stream. **Lightning strength** ranges from 0 to 200%, and **Strike interval** from 2 to 120 seconds. A strike occurs at a seeded point within each interval and has two short pulses. Bolt anchors are world-space positions near the scene origin, so changing cameras does not move a strike to a different location.

## Enhanced wind, cloud drift and atmospheric fog (post-Alpha.3)

The wind vector is shared by weather and cloud motion. With **Wind** enabled, its direction and directional strength steer precipitation and gradually carry the cloud tile layers in the same horizontal direction. The current directional-speed and **Wind gusts** settings control a deterministic, absolute-time gust integral; rewinding or exporting individual frames does not build up a separate cloud position. **Disable Wind** in the scene or the application's wind preference to turn off this weather drift. The existing user-authored cloud-scroll speed remains available, so clouds can still move independently of wind. Wind-enabled model/foliage shader vertices use the same capped gust envelope; their direction vector now matches precipitation and clouds.

Snowflakes now have varied falling speeds and flutter phase, while rain streaks have different lengths and individual terminal speeds. Horizontal drift is height-dependent: air above the built-in ground carries precipitation somewhat faster than low-level air. The wind component of a rain streak uses its own falling speed instead of a scene-wide value. This is a bounded procedural approximation, not CFD or simulation of turbulent vortices behind obstacles. Solid surfaces other than the built-in ground still do not block precipitation.

**Fog / tuman:** Select the new **Mist** or **Fog** Weather preset and keep **Environment → Fog** enabled; this activates mist/fog scenes even without rain or snow. You can also enable Fog in the other weather modes to get dynamic haze. Clear, dry weather retains the original fog settings. Overcast, precipitation, snow and authored **Ground wetness** can add humidity-inspired haze. Strong directional wind disperses the low layer. Haze slowly ebbs and flows using the weather seed and the absolute timeline clock. Its intensity changes the existing renderer fog uniforms (density, visibility distance, blend size and height); the user's saved Fog settings, keyframes and custom colors are never rewritten. Turning Fog off disables the effect. The same profile is used for the standard fog shader path and Realistic renderer's high-fog fallback.

The Fog and Mist presets use a pale grey atmospheric tint in daylight and a cool blue-grey tint at night. Explicit custom Fog color and Object fog color remain authoritative. The cloud grid is bounded to a 16-by-16 tile neighborhood per layer to prevent tiny authored tiles combined with very long fog distances from producing unbounded draw calls.

This is a **height-aware, weather-modulated atmospheric fog approximation**, not true voxel, ray-marched or light-scattering volumetric fog. Real-world visibility depends on humidity, aerosol concentration, temperature, terrain and local airflow, none of which are simulated as independent environmental fields here. Fog still needs Windows DirectX/OpenGL side-by-side image testing in Quick/Standard/Realistic modes. Old projects retain their saved weather and Fog settings, but scenes with Fog enabled and non-clear weather may render denser than before; adjust the existing Fog distance/size if needed.

## Animate a weather change

1. Create an **Environment** timeline with the existing workbench controls and enable its animation.
2. Move the timeline marker to the first keyframe and edit weather in the Environment properties.
3. Move to a later frame and change intensity, gusts, wind, lightning, snow cover or wetness. The regular keyframe interpolation and easing apply to continuous values.
4. Weather mode, density and seed are discrete values. They switch when the next keyframe becomes current, even when an easing curve overshoots.
5. Use intensity to fade precipitation out before changing mode, then fade it in again. Rain and snow are not mixed into two simultaneous particle populations.

All controls use normal undo and redo. The original nine weather channels and the two Alpha.2 snow-buildup channels are appended to the value enumeration, preserving earlier numeric value IDs. Timeline values use their stable `ENV_WEATHER_*` names when saved.

## Clouds and lighting

The weather profile derives cloud darkness, opacity and layering from mode and intensity. At full intensity Storm uses four shifted cloud layers, up to 2.5 times the authored thickness, and a dark grey-blue tint. Downpour, Blizzard and Overcast use three layers. Clear restores the authored cloud appearance. Sky and ambient illumination darken, direct sunlight is attenuated, and lightning briefly illuminates the clouds.

The existing **Clouds** visibility, texture, height and shape settings remain authoritative. The layers use the inherited cloud geometry and the same transforms in color and depth passes; no new shader bytecode is required. This is a bounded Minecraft-style cloud treatment, not volumetric cloud rendering. The extra layers add rendering work; no measured frame-rate claim is made.

## Snow cover and wet ground

**Snow cover** whitens the built-in ground material, attenuates its normal map and raises the plane by up to one eighth of a block. Color and camera-depth passes use the same plane height. Animating cover from 0 to 100% produces an authored buildup; reducing it produces a thaw. This value is sampled from timeline time and does not depend on how many frames were played beforehand.

Snow and Blizzard particles have a deterministic ground-contact phase. Flakes stop drifting on the built-in ground and shrink over three seconds. They do not continue falling below that plane. **Snow buildup per minute** adds 0–100 percentage points of ground cover per timeline minute after **Buildup starts at** (0–3,600 seconds). The rate defaults to zero so older projects retain their appearance.

Buildup is an authored ramp sampled from absolute timeline time: base cover plus rate × elapsed minutes, clamped to 100%. It is available in every weather mode so a change to Clear need not remove accumulated cover. It does not integrate previous mode, intensity or rate keyframes. For arbitrary accumulation, pauses and thawing, animate **Snow cover** with the rate set to zero. Color, material and depth passes use the same derived cover/height.

**Ground wetness** darkens the built-in ground by up to 25% and lowers its non-water roughness from 1 to 0.12. Wetness fades as snow cover reaches 100%. When either surface effect is active, the ground's material map is temporarily overridden by these weather material values. The saved ground texture and material resource remain unchanged. At zero cover and wetness, the original material maps are used again. Water ground retains its existing water-reflection roughness setting.

Surface weather affects only the built-in infinite ground plane. It does not deposit snow on model meshes, modify imported terrain, simulate runoff, or create physics colliders. Rain impacts and hail bounces also use that plane; roofs and arbitrary objects do not block precipitation. Disable the built-in ground for shots that should not contain these plane impacts.

## Sampling, rendering and persistence

Particles, impacts and lightning are functions of timeline time, settings and seed. Scrubbing, reverse playback and exporting frames out of order do not advance a hidden simulation state. Wind edits sample the current settings; they do not integrate a history of earlier wind keyframes. A cache key includes time, camera cell, wind, mode, density, intensity, seed, ground height and lightning state. The resulting vertex buffers are reused across progressive samples and relevant render passes.

Weather geometry appears in the main and secondary scene views and image/movie exports. It contributes to combined output, individual diagnostic outputs and the `ALL` grid. It is excluded from picking, shadow-map generation, asset previews and exports with the background disabled. The ambient lightning flash remains scene illumination. Rain/snow/hail explicitly clear glow state; lightning alone sets its own glow and emissive material. Buffer cleanup releases both precipitation and lightning geometry.

Project files retain the legacy `motionforge_weather` and `motionforge_weather_density` fields and add version-3 weather parameters under `environment`. Missing new fields load their documented defaults: full intensity, no gusts, lightning strength 1, eight-second interval, seed 0, no snow cover, no wetness and no automatic buildup. Unknown modes load as clear weather. Numeric inputs are bounded before use.

There is no generated thunder audio, volumetric cloud/fluid simulation or physically local illumination from a lightning point light in this implementation. Use the existing audio timeline for thunder recordings. Lightning's visual response consists of emissive geometry, optional glow, and derived ambient/sky flashes; it does not modify the saved source light colors.

## Validation

Run the production-source scalar/geometry checks with:

```sh
python3 tools/systems/test_weather.py
node tools/systems/test_weather_modes.js
```

This test reads the actual GML helper bodies, adapts their scalar syntax to C++, and checks numeric bounds, the 900-particle cap, the gust integral against numerical integration, seeded flash bounds and reverse-seek determinism, outward hail normals, splash winding and nondegenerate ribbon geometry. It also detects an accidentally inverted hail mesh. It is a focused CPU test, not a full application build or a substitute for CppGen and GPU validation.

Before release, validate the following in the native application in Quick, Standard and Realistic modes, and in DirectX and OpenGL on Windows:

| Check | Expected result |
| --- | --- |
| Keyframe clear/rain/snow/hail/storm with elastic easing | Only continuous controls overshoot before clamping; discrete modes switch at the real keyframe boundary. |
| Scrub forward/backward to a strike and export the same frame | The same bolt, splash and particle positions appear. |
| Use two cameras during the same strike | Both see the same world-space bolt location. |
| Animate snow cover and inspect depth/normal/material passes | Ground height matches color/depth; the intended surface material is present. |
| Render with a glowing object last in the scene list | Precipitation does not inherit that object's glow. |
| Disable project glow | Lightning remains emissive but the glow effect follows the project setting. |
| Change weather values, undo/redo, save and reopen | Global settings and Environment keyframes are restored. |
| Open an older MotionForge project | Legacy rain/snow settings load; missing new controls use defaults. |

GPU visual parity, full editor playback and exported-audio validation remain application checks.

## Combined weather modes

The Environment weather buttons now toggle independent layers. **Clear** resets all layers. Rain variants (Rain, Drizzle, Downpour, Storm), snow variants (Snow, Blizzard), and low-atmosphere variants (Fog, Mist) remain mutually exclusive within their respective families. **Rain + Snow** and **Hail + Snow** can render together; fog/mist and cloud cover can accompany precipitation. Up to five distinct labels can be serialized in `ENV_WEATHER_MODE` as a plus-separated string. The combined particle budget is divided among active precipitation families so a mixture does not multiply the old worst-case particle count. Weather selection remains keyframeable with Environment timelines.

These are artistic layer combinations, not a thermodynamic weather simulation. Fog and Mist do not add rainfall geometry. Rendering and migration should be verified in native DX11/OpenGL scenes.

## Temperature, freezing, snow and pooled rain (Alpha.6 development)

The Environment tab exposes keyframable **Base temperature (°C)** from -50 to +50. Snow/blizzard and rain cool the effective temperature according to intensity. At subzero effective temperature snow deposition accumulates automatically or follows the authored snow rate; landed flakes remain visible longer. Snow persists while cold, melts when warm and contributes to pooled water. Pooled precipitation grows, drains in warm clear weather and changes to ice in freezing conditions. The simulation samples timeline keyframe intervals rather than accumulating mutable playback history, so reverse scrubbing does not retain the previous frame's winter state. The simulator uses a bounded normalized cover and approximate temperature/rain rates, not physical thermodynamics. Ground puddles are deterministic voxel-shaped render previews with water levels 7 through 0, not serialized native Block objects. Freezing of the built-in water ground is visual; arbitrary imported water blocks and terrain are not yet simulated. Windows DX11/OpenGL visual QA is required.
