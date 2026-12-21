# AI cinematic template production

## Brief and deliverable
Determine duration, scene list, aspect ratio, output FPS, project tempo, character skin, available original media, target MotionForge version and required output formats. Ask only for unavailable inputs that matter. Keep identity, proportions and clothing consistent across shots. If personal media is absent, create clearly labelled replaceable slots, not fictional memories.

Deliver a portable project directory with original assets, scene JSON/native source, a manifest with authorship and relative paths, duration and shot list; never silently replace missing textures. ZIP the directory, not just the project. Never run scripts embedded in user archives.

## Design
Plan story beats and cut frames before modeling. Define a scene coordinate system and world units. Keep characters' feet planted when standing; use root motion, contact poses, weight shifts, gaze and eased transitions. Use a stable head parent for hair, ears and facial rigs. Keep all duplicate IDs unique and references valid.
Use Minecraft resource-pack canonical model/block IDs resolved from the installed asset catalog. For the native block selector, confirm names/states from actual mappings, not guessed vanilla suffixes. Test doors, leaves, logs, slabs and snow layers for orientation/alpha. Do not inject copyrighted game textures into an unrelated package.
Use a real camera timeline, explicit active camera at each cut, native camera effect objects, sensible near/far and FOV. Keep cuts hard unless intentional transition. A frame at 0 is a useful first pose. Set animated track states and include all necessary keyframe channels. Avoid very dense linear keyframes if authored interpolation is sufficient.
Use weather only when wanted: native weather is opt-in, independent seeded particles are sampled at absolute time, and weather settings are saved. Set density/intensity, fall speed, particle size, brightness, wind/gust, seed, temperature and accumulation. Test indoor roof collision and render parity; avoid layering redundant hand-authored flakes over an active weather field.

## Timing and editable keyframes
Timeline positions are project-tempo units; seconds × project tempo. FPS is the output sampling rate, not a substitute for project tempo. The normal editor uses its existing snap settings. Lumi may request 0.1-frame increments (including 0.1..0.9 between whole frames); use them for micro-timing and high-rate outputs, not to imply 30 FPS video shows 300 discrete frames per second.
For native edits, enumerate available track IDs and properties from the editor snapshot. Only selected, unlocked tracks are editable, and only a reviewed batch may be applied. Bounds: 0–1,000,000 frames, at most 64 channel edits per batch. Avoid duplicate target/frame/property and existing intervals. Preserve stable IDs, parent links and source assets.

## Verification checklist
1. Inventory all resources and verify relative paths and image dimensions, including transparent PNGs, audio/codec and original license or credits.
2. Validate root schema, uniqueness, references, parent acyclicity, ordered keyframes, transforms, duration and active cameras. Record exact missing files rather than fabricating them.
3. Open the project in MotionForge from an extracted folder. Inspect asset list, geometry, skin, texture orientation and alpha, click/select rig parts, test pose and undo/redo.
4. Scrub the first, midpoint, end and every cut. Test reverse seek. Check fractional numerics after Save/Load and clip export/reimport.
5. Render a representative first, middle and final frame using the actual Windows app and appropriate renderer; verify frame images rather than claiming a code fixture is a render.
6. Export a short video with audio and verify playback and lip/beat synchronization. Only then render full duration. Report discrepancies separately.

## Format briefs
- MotionForge/Mine-imator: [native authoring](MINE_IMATOR.md).
- Prisma3D: [native import/conversion](PRISMA3D.md).
- Blockbench: [rig and animation import](BLOCKBENCH.md).
- Reuse supplied [character presets](CHARACTER_RIGS.md).


### Desktop workflow shortcuts (Cinematic workspace)
Open the native Command Palette using Ctrl+Shift+P. Its animation library lists installed and
registered .miframes clips, showing the key count and length. Register personal clips with the
native file picker. The library stores references in the user's AppData; it does not delete
or move original files. Select an appropriate model or track and place the integer playhead
in an empty interval before inserting. The model-track and occupied-interval check prevents
accidental overwriting; verify rig part names and the result in the editor. Walk and run use
matching native model clips where available, not guessed foot trajectories.

The palette opens Cinematic Director, Audio Studio, Asset Manager, World Studio,
Atmosphere, Render Studio, Workspace Layout, Smart Inspector and Auto Walk / Run.
These dialogs consume live scene snapshots and commit through native editor actions;
they do not maintain a separate project database.

- Director: use non-overlapping half-open shot intervals (start inclusive, end exclusive)
  bound to actual camera IDs. Native marker JSON stores optional
  `motionforge_shot_camera` and `motionforge_shot_length`. A missing/invalid camera
  falls back to the native camera choice. Preserve camera IDs when copying projects.
  Camera move presets reject occupied key intervals. A shot can set the native export range.
- Audio Studio edits the actual clip keyframe volume, pitch, start offset and end
  adjustment, in seconds where labelled. Keep the original sound reference intact and
  use Asset Manager to relink unresolved assets. Native movie export mixes scene audio.
- World Studio creates an editable Sponge v2 schematic using a seed, dimensions and
  vanilla registry palette; it imports that through the normal scenery loader, rather
  than generating a cosmetic image. Confirm the installed resource pack supports its
  block states. Inspect normals, transparency and actual texture resolution.
- Auto Walk / Run samples compatible native .miframes limb clips and authors root
  displacement in the chosen heading. It refuses locked tracks and occupied intervals.
  Inspect foot contact and terrain manually; this is not terrain-adaptive IK.
- Weather: area is a bounded world-cell range, settling time is in seconds, and
  exposed-surface cover samples real geometry, not object names. Select Ground only
  for the legacy blanket cover mode. Render a house cutaway and roof overhang, test
  forward and reverse seeking, and document any discrepancies.
- Render Studio edits native resolution, output range, format and camera options;
  it opens the real exporter, not an unattended batch queue.

Verify the native Windows editor and final rendered frames before claiming a completed
template. Component tests verify generation/geometry and source integration, not
Windows visual acceptance.


### Snow direction and frozen windows
In Environment → Dynamic Weather → Snow/Blizzard, choose Scene, Custom or Calm
snow wind. Custom is independent of the general scene-wind enable switch: use
the compass-axis quick choices or enter an angle (0° +X, 90° -Y, 180° -X,
270° +Y), plus horizontal scene units per second and the existing gust control.
Mode, angle and speed are native Environment keyframe channels. The drift
distance is bounded by the weather range, with upstream emission padding;
extreme gusts/tall domains may reach that limit. Actual swept mesh collision
still uses the slanted fall path. Seek and render a roof/overhang test.

In Create → Camera Effects → Frozen Glass, edit opacity, clear opening and
tint. For shot-specific ice, parent the effect to the active camera. Use
the native keyframe editor to animate opacity from 0 to 1 or back to 0.
The original owner-supplied texture is bundled as lossless decoded RGBA PNG
with a transparent center; no black fill or synthetic substitute. This is a
2D overlay, not actual volumetric freezing. Material Studio → Frozen glass
overlay applies the same image to a textured surface. Place that surface
just in front of a separate glass pane and align its UVs. The preset resets
packed/normal maps to defaults and uses scalar roughness.

Lumi may edit eligible selected Environment channels
`environment/snow.wind.mode`, `environment/snow.wind.direction`,
`environment/snow.wind.speed`, and selected Frozen Glass camera-effect
channels `camera-effect/frost.opacity` and `camera-effect/frost.opening`.
Mode is 0/1/2; direction is 0 to less than 360, speed 0–64, opacity 0–1,
opening 1–2. The normal permission/review gate remains in effect. Never
promise a visually accepted render until the actual native editor and movie
output have been inspected.

Quick access: Ctrl+Shift+P → Create Frozen Glass camera effect opens the native effect creation panel with the effect selected (and a selected camera bound). Cinematic Workspace → Atmosphere also displays snow wind mode, angle and speed, and opens Frozen Glass. Applying wind respects Environment track locks and uses the normal editor mutation/history actions.

## Mandatory extended production gates

Load [skills](../../skills/README.md), [formats](../../skills/shared/references/format-matrix.md), [workbench](../../skills/shared/references/production-workbench.md) and [reference acceptance](../../skills/shared/references/reference-matching.md). Use built-in verified models/rigs/clips, check actual project and target branch. Native Windows MotionForge final output has mandatory visible bottom-left By MotionForge branding (variant KBRDev/KBRAnimations). Disclose it; it is a completed-surface export effect, not editable project text. If original app-only files are requested, follow [no-mf](../../skills/no-mf/README.md). Never claim an original app has MotionForge's compositor.
