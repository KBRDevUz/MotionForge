# MotionForge cinematic production — brief to editable film

## 1. Pre-production
Get the brief before editing. Record title, audience, story/emotion, duration (seconds), intended output FPS/resolution/aspect, actual project tempo, target MotionForge version, available original skin/rig/locations and media, and final deliverables. Don't change user-specified skin/costume/persona. For personal memories use supplied photos/videos; when missing, create 8 (or requested count) named replaceable media slots only, not invented relationships/events. Keep original assets and permissions.

Storyboard: one row per meaningful shot with unique shot ID, duration, actor/action, camera/lens, light/weather, audio and required asset. Add continuity notes (entry/exit direction, screen direction, costume, character position, hand contact). Decide which shots share a set and which need separate scene/project. Native scene tracks and actual user media must remain editable.

### Example shot plan (20-second practice, not user memory or full film)
At tempo 30, output 30 FPS, 1920×1080:
| Shot | Interval in seconds | Native position [start,end) | Intent |
|---|---:|---:|---|
| A | 0–5 | 0–150 | Establish warm cabin, slow dolly |
| B | 5–10 | 150–300 | Sit → stand, hand toward door |
| C | 10–15 | 300–450 | Winter tracking, cold environment |
| D | 15–20 | 450–600 | Door opens, reveal, fade |
Use real camera IDs for markers. End position 600 is an exclusive storyboard boundary; confirm export UI's inclusive endpoint/sampling to obtain exact 600 output frames, not 601. If tempo is 24, shot boundaries become 0,120,240,360,480; output 30 FPS still gives 600 samples over 20 seconds. Use silence, holds and natural movement rather than random shake.

## 2. Layout and scene organization
Name editable tracks logically: SET/house, SET/terrain, ACTOR/name, RIG/part, PROP/door, LIGHT/key, CAMERA/shot, AUDIO/dialogue. These are suggested display names, not invented engine IDs. Keep background and foreground sets separate groups. Use collapsible model part groups for clarity. Keep native resource paths relative. Choose Workspace Layout / Smart Inspector from Cinematic Workspace if installed; don't claim a panel exists until target build shows it.
- Import world/props/rigs first, validate geometry and texture. Place actor neutral pose on ground, compare native scale and standard blocks to avoid giant or tiny imported actors.
- Block animation poses and shots, then refine splines/poses and secondary movement. Keep existing source clips and edit a copy.
- Use clear project folder structure, e.g. scene.miproject plus Assets/Textures, Assets/Models, Assets/Scenery, Assets/Audio, Assets/Fonts, References and a manifest. Preserve actual app-generated naming/paths if different; never move files after editing without relink.
- For memory frame objects use an editable native surface or named replaceable texture resource, retain aspect ratio, and simple fade/cross-fade timing. Do not cover source footage with unnecessary transitions or replace actual personal media.

## 3. Animate timing and native controls
`position = seconds × project.tempo`. Output FPS is sampling rate. At project tempo 24, t=2.25s is 54 positions; at tempo 30 it is 67.5. Never use fps interchangeably as an integer frame label. Verify first (0 where appropriate), last key and end duration, especially imported Prisma/Blockbench source curves.
- Use anticipation, action, reaction, settle. Keep animation state continuity across cuts. Establish neutral and end poses in all necessary channels including visibility and material. Use easing intended for action: linear constant progression, ease-in-out for gentle approach, instant only for deliberate cut/toggle, no overshoot through floors.
- Use fractional key positions only where actual target supports it. For Lumi, read live snapshot/context and supported channels; select actual unlocked tracks/attach needed tracks/model using live context. Explicit approved absolute edits, at most 64 per request, 0..1,000,000 position, 0.1 increments. Do not send raw guessed object IDs, arbitrary API calls or unused parameters; attachments can be read-only, not permission to edit. Review edits, test Undo/Redo, preserve ID and selection.
- For animation library: Ctrl+Shift+P → animation library, register valid native .miframes via file picker if needed, select compatible model/track and empty interval. No overwriting existing animation. Use walk/run clips only with matching rig, preserve root motion; verify feet don't slide.

## 4. Audio and markers
Use actual dialogue, original/licensed music, footsteps and ambience. Never fabricate a supplied voice recording. If dialogue unavailable, add labelled empty placeholder track and script line for later replacement.
- Establish audio tracks in Audio Studio/native editor, actual timing; check clip start offsets/end adjustments and volume/pitch units from UI. Native export mixes scene audio where supported.
- Align dialogue onset with mouth/gesture frames; add natural silence at important beats, avoid overpowered piano/wind. Footsteps match actual planted foot; door creak at hinge movement, ambient transitions match scene cuts. Do not claim lip-sync without actual audio playback.
- Inspect clipping and relative levels by ear in a short exported sample; verify start/end drift, music fade and no audio gaps. Record source file and permission in manifest.

## 5. Deliverables
Portable project folder + source-format project/assets + editable native project + manifest (IDs/paths, credits, settings/tempo/FPS, shot intervals, conversion reports, missing items). Include replaceable slots identified by track/asset names. Keep source and output separate. If Windows render environment exists and user requests movie, deliver actual movie plus short sample/stills and verification evidence; otherwise return editable project and explicit NOT RUN render.
