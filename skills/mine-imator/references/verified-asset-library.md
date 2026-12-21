# MotionForge verified Asset Library (Alpha 17)

Use the original assets that are already provided and installed. Do not build a replacement face, accessory, chair, tree, house prop or walking cycle from scratch when an appropriate original is available. This is the native MotionForge catalogue, not an SDK or a plugin marketplace.

## Use the built-in library (no manual installation on a complete build)

Open **Character Studio** from Project Properties → Library, the toolbar, or Command Palette (Ctrl+Shift+P). A complete installation includes seven verified redistribution ZIPs under Data/CharacterPresets; the owner confirmed redistribution permission. All 274 preset catalogue entries should show Ready after hash validation. If a bundle is genuinely damaged/missing, choose **Repair from archives** to install a verified original or **Scan folder** to locate exact source filenames. No arbitrary archive is trusted. Use an actual compatible track/model for clips.

The existing four face/ear presets and the new 270 entries share this library. Search by the original model name or category; filter **Installed only**. Select any item, read source credit, type and any missing references, and use Add preset or Insert clip.

| Pack | Original contents | Useful exact catalogue IDs |
|---|---|---|
| Pharaoh, supplied as `бог фараон tt oleg_wolf2017.zip` | 1 complete character object, 4 model components; original Cyrillic filenames and textures | `pharaoh-rig`, `pharaoh-eye-model`, `pharaoh-eye-alternate`, `pharaoh-feather`, `pharaoh-leg-accessory` |
| School furniture, supplied as `риг парты и стула.rar` | 2 original desk/chair models with their own material assets | `school-desk`, `school-chair` |
| New Year hat, supplied as `новогодняя шапка.mimodel.zip` | 1 head accessory with original 64×64 atlas and thumbnail | `new-year-hat` |
| FC5 MI pack v2, supplied as `FC5 MI pack 2.zip` | 201 .mimodel, 28 .miobject, 33 .miframes | `fc5-double-bed`, `fc5-pine-tree-snowy-3d`, `fc5-walking-confident` |

FC5 credit: BorderCollie_ / Thecolliestalks; preserve the pack's Helpful note!.txt and cite the creator when publishing a film. Pharaoh credit comes from the supplied archive name; school and hat authors were not specified in the provided archive. Do not invent authors.

### The original file formats

- `.mimodel`: native geometry with model parts, pivots and material references. Add preset creates a native model/template and timeline hierarchy through the actual resource importer. The prepared import name is unique, so two different models named `chair.mimodel` cannot replace each other. Do not discard original shape texture names or scale.
- `.miobject`: native authored hierarchy, keyframes, constraints and resources. Add the entire object through the native importer rather than extracting only its geometry. Pharaoh has 32 authored timeline records; many wing segment names repeat. Use selected stable timeline IDs and inspect actual parent paths before animating wings/tail/eyes.
- `.miframes`: original animation keyframes. Select exactly one unlocked compatible player/model root with the six original parts `body`, `head`, `left_arm`, `right_arm`, `left_leg`, `right_leg`. Use Insert clip at an empty timeline interval. All 33 verified .miframes also appear in Command Palette → Animation Library; both entry points use the same strict original clip insertion and recovery checks. The engine checks every referenced part, converts source tempo to project tempo, and rejects locked or occupied tracks. FC5 clips use native part names, not guessed retargeting to arbitrary quadrupeds. Review the animated positions and foot contacts; not terrain-adaptive locomotion.

### Hat, furniture, and scene construction

- Select the actual Head or model with exactly one unlocked Head. Choose New Year hat and leave Attach to selected head checked. Fit its original local transform to the specific head, then animate the host's head and verify attachment, clipping and silhouette from all sides. Do not animate a duplicate player head. The original texture filename was encoded incorrectly in the JSON; only the prepared copy relinks the exact supplied 64×64 texture and corrects the unused root placeholder size. Source remains unchanged.
- Desk and chair are separate original furniture models, not a single flattened mesh. Place independently, scale against the native player, and establish seat and hand contact poses. Use the authored parts for adjustment; test the chair/desk intersection, floor contact, material and shadows.
- For winter films, search Plants → pine tree snowy 3d; use the authored texture and geometry. Position distinct trees with deliberate distance, size variation and foreground/background composition. Use native Weather rather than duplicating snow geometry in every scene. For interiors and transport, choose the matching category and exact asset. A named asset in the archive does not imply automatic collision, sound, physics or locomotion.
- The built-in school ZIP contains only the two original models and their exact referenced textures. The verified local RAR and earlier ZIP conversion remain accepted as repair sources. Unrelated media is not distributed.

## Lumi compact reviewed commands

Lumi gets an automatically ranked, bounded catalogue for the request. It always receives the original four character rigs and the prominent school, hat and Pharaoh presets; FC5 results are selected by search terms, including common Uzbek equivalents. The complete catalogue remains searchable in Character Studio. Only IDs advertised as installed in the current request can be approved. Provide specific source names/category if a wanted item is not returned. Never use arbitrary paths or guessed IDs.

Add a verified scene asset:

```lumi-ui
{"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"school-chair"}
```

Attach a hat to a selected model/head with `characterAttach=true` (substitute the actual stable ID):

```lumi-ui
{"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"new-year-hat","attachTo":"SELECTED_HEAD_ID"}
```

Insert a native clip on a selected matching model with `assetClipTarget=true`:

```lumi-ui
{"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"fc5-walking-confident","attachTo":"SELECTED_MODEL_ID"}
```

One action per review. Do not mix with keyframe edits or another import. The same internal editor GML entrypoint supports one-line asset insertion (not a public scripting SDK):

```gml
character_preset_import("school-desk");
character_preset_import("new-year-hat",save_id_get(tl_edit));
character_preset_import("fc5-walking-confident",save_id_get(tl_edit));
```

Check the returned diagnostic (empty on successful operation) before continuing. For original face/ears, read [Character Rigs](../../../docs/ai/CHARACTER_RIGS.md) and use Character Motion. No automatic authored motion clip has been invented for the Pharaoh, school furniture or hat.

## Texture repair and limitations

Pharaoh filenames in the built-in ZIP are normalized Unicode, preserving original payload bytes; raw original archive names are decoded as CP866 only on exact source SHA-256 match. The hat's source-derived reference repair uses its original supplied atlas. For FC5, four missing `default.png` references have unambiguous byte-identical copies elsewhere in the pack; these original bytes are recovered into their prepared workspace. Ten items still have missing or ambiguous references; the UI and AI catalogue show those exact names. Do not substitute fake textures; select another complete asset or use Missing Assets Manager to relink the genuine file.

## Real acceptance

After import, inspect actual geometry, reference paths and alpha, test selected model parts, Save As and reopen, Undo/Redo, and timeline playback. Verify a native clip at beginning/middle/end, including source 24 tempo scaled into project tempo. Test hat head turns, Pharaoh wings, chair/desk contact, and plants against the Windows renderer. Final movie render and comparison are only through MotionForge on Windows. Linux component fixtures or archive schema tests are not Windows GPU rendering, nor proof of visual parity.

### Exact unresolved source references (FC5 archive audit)

| Catalogue ID | Missing or ambiguous source filename |
|---|---|
| `fc5-city-bg-1` | `City pixel 2 lights (placed infront, and turn on glow and brightness).png` |
| `fc5-city-bg-2` | `City pixel 2 lights (placed infront, and turn on glow and brightness).png` |
| `fc5-garage-tools-and-items-seperate` | `Default texture.png` |
| `fc5-hose-rig` | `Default texture.png` |
| `fc5-buried-wire-warning-flag` | `Default texture.png` |
| `fc5-metal-fence` | `Default texture.png` |
| `fc5-metal-fence-thin` | `Default texture.png` |
| `fc5-black-arrow-direction-sign` | `Default texture.png` |
| `fc5-direction-sign-round-blue` | `Default texture.png` |
| `fc5-large-eletric-tower` | `eletric post 3d.mimodel` |
