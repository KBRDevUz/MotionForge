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

The palette also opens the native scene-build mode, sound library, renderer, and camera
inspector. The camera inspector includes the existing editable shot presets and lens/target
controls. Audio and asset workspace layouts resize the normal panels; they do not create
a separate scene or alternate state. These are integrated entry points, not replacements
for the underlying native tools or evidence of a completed standalone studio.
