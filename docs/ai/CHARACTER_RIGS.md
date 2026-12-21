# Character Studio — owner-provided preset catalog

Use the owner-authorized original face and ear assets included in a complete application installation. Open **Project Properties → Library → Character Studio** (or toolbar / Ctrl+Shift+P). The four original character rigs and 270 additional presets are in the SHA-256-verified built-in catalogue. The installer includes actual model/texture/clip bytes; no manual installation is needed. **Ready** means verification succeeded; **Unavailable — repair install** means the bundle is absent or corrupted. Repair from archives accepts exact verified originals; Scan folder searches the explicitly chosen directory. Select the intended rig, check actual target Head, read its credit, choose Add preset. Lumi receives bounded catalogue IDs and availability, never local paths/raw textures. A single reviewed characterPreset command with optional attachTo imports original tracks through native undo/recovery; then use Character Motion or actual editable keyframes. Keep author credits and all dependency paths.

| Preset | Original archive / entry | Native format | Root / structure |
|---|---|---|---|
| Girl facial rig | Face Model.zip / Face Model/FaceModel V1.miobject | 35 | Face Rig, Emotion and model root |
| Lapis feminine | LapisFR.v2.0.0.zip / LapisFR v2.0.0/FEMININE/!!! IMPORT !!!.miobject | 33 | Lapis Feminine (246 timeline records total) |
| Lapis masculine | LapisFR.v2.0.0.zip / LapisFR v2.0.0/MASCULINE/!!! IMPORT !!!.miobject | 33 | Lapis Masculine (224 timeline records total) |
| Cat ears | Cat ears.zip / Cat ears/Cat Ears.miobject | 35 | Cat Ears (Change Color here) (6 timeline records) |

LapisFR v2.0.0 credits: creator/management Jossamations; graphic design help realCUYT (from the supplied CREDITS.txt). Keep this file alongside imported assets.

## Facial animation
- Face Model: use existing `EyesCtrl`, `EyesPupil`, `HighLight`, `UpperEyelid`, `LowerEyelid`, `Mouths`, `Emotion` and blush controls. Body parts include `L_EyesPupil`, `R_EyesPupil`, `R_Eyes`, `L_Eyes`, `R_UpperEyelid`, `L_UpperEyelid`, `R_LowerEyelid`, `L_LowerEyelid`, `R_Eyebrow`, `L_Eyebrow`. Set skin/eye colors using explicitly labelled tracks. Do not animate locked Base1/Base2 or erase hidden rig parts. Mouth Text sheet.png is an item sheet; preserve its mapping and the supplied art.
- LapisFR: choose feminine or masculine from the ZIP picker. Inspect actual `model_part_name` as many tracks have empty display names. Named parts include `Right Eye`, `R T Lid`, `R B Lid`, `L B Lid` and `Alpha R` (verify variant). Preserve internal bend and lash meshes, their pivots, and blush assets. The pack includes a `DELETE THIS` root; only remove the helper after confirming it is an unneeded duplicate and not referenced by another track.
- Cat ears: original model has `LeftEars`, `RightEars`, `NoColor1`, `NoColor2` and hidden Body. Edit the root's intended color setting; animate ear pivots independently. Attach the rig through Character Studio to the host player's selected Head, adjust the attachment folder local position/scale to align, and verify both side views. Do not rebuild it as a flat sprite.
- For all variants, preview neutral, blink, look left/right/up/down, mouth change, head turn and skin color at full-size. Pose only the selected controls; preserve hidden/locked dependencies. No claim of lip-sync unless actual audio and viseme control mapping have been checked.
- Before distributing a generated film/template containing third-party assets, check their permissions and keep attribution.


## Two-step attach and animate (Alpha 17)

1. Select the actual **Head** part or a native character/model with exactly one unlocked Head. Open Character Studio, choose a verified preset, leave **Attach to selected head** checked, then Add preset. To keep the original standalone, uncheck the box. The imported roots are placed inside one named attachment group with their original individual poses, IDs/references and resources intact. Head helper geometry is hidden only when attaching; original geometry remains in the group. For nonstandard heads, fit the attachment folder using its regular local position, rotation and scale.
2. Select that attachment group (or one of its children) and open Inspector → **Character Motion** or search for Character Motion in the Command Palette. Choose a clip, duration in timeline frames, and strength. A mouth-sheet clip instead selects the original 0–15 slot. Click **Add motion**. These are native editable keyframes, not a flattened or replacement animation. A clip adds a single Undo/Redo record for its affected tracks. It returns to the pre-clip pose. If a control already has future keys, the operation is rejected; place the playhead after its last authored key to append. Existing start keys are preserved.

| Preset | Motion choices | Original control channels |
|---|---|---|
| Face Model | blink, look-left, look-right, mouth-slot | UpperEyelid / LowerEyelid position Z; EyesCtrl position X; Mouths item slot |
| Lapis (both variants) | blink, look-left, look-right, brow-lift | R T Lid / L T Lid / R B Lid / L B Lid position Z; Pupils position X; Eyebrows position Z |
| Cat ears | ear-twitch, ear-perk, ear-listen | LeftEars / RightEars authored bend X/Y; live limits enforced |

The blink preset is a small authored eyelid motion; it does not guarantee a visually complete blink on every fitted head. Neither mouth slot nor eyelid motion is automatic lip-sync. Verify the actual mesh and rig in the Windows viewport and renderer.

### Compact commands for Lumi

Select the target in the editor before sending each action. Replace example IDs with exact opaque track IDs from the currently shared scene snapshot; names and paths are not identifiers. After the first action is approved and imported, the new attachment group is selected. The second action is a separate reviewed turn. Human requests can simply be “Attach cat ears to @KANROJIXON” then “Give the selected ears a 12-frame twitch at 80% strength.”

```lumi-ui
{"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"cat-ears","attachTo":"SELECTED_HEAD_ID"}
```

```lumi-ui
{"protocol":"lumi.ui","version":"1.0","blocks":[],"characterMotion":{"target":"SELECTED_GROUP_ID","clip":"ear-twitch","frames":12,"strength":0.8}}
```

Use the current `characterMotionClips` capability catalog and `allowCharacterPreset` / `allowCharacterMotion` flags. Only exact installed IDs and selected, eligible targets are actionable. One command per explicit reviewed envelope; no arbitrary file paths, silent installation, mixed key edits or scene sharing without consent.

For internal MotionForge GML authoring (not a public scripting/plugin SDK):
```gml
character_preset_import("cat-ears",save_id_get(tl_edit));
character_motion_apply(character_rig_for(tl_edit),"ear-twitch",12,.8);
```
Each function returns an empty string on success or a specific diagnostic string. Check the first result before applying the second. The group, animation and original assets remain editable through ordinary project controls. Do not discard the session asset files or alter the original control names.

The shared Character Studio also exposes 270 verified original scene/character assets and animation clips. See [Verified Asset Library](../../skills/mine-imator/references/verified-asset-library.md) for the Pharaoh, school furniture, holiday hat and FC5 source-accurate catalogue, native import, compatible animation targets, and compact reviewed instructions.
