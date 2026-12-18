# Native UI and shape studio — development review

Developed against the published Alpha 14 source in PR #40 and included in the Alpha 15 source. The Alpha 14 version and tag remain immutable.

## UI
- Native Windows title captions retain OS snap, accessibility and maximize
  functionality. Windows 11 DWM rounded corners are requested when supported.
- Common Qt dialog/menu styles cover nested dialogs, QMessageBox alert glyphs
  and dialog action icons. File and color pickers use Qt dialogs rather than
  separate native palettes. Material and curve editors use the shared theme.
- The original offline vector glyphs follow the Lucide 24-unit rounded
  stroke design language: https://lucide.dev/contribute/icons/design-principles.
  They replace common native dialog, updater and material-toolbar glyphs.
  The custom GML sprite atlas and Windows shell/file-type icons are unchanged.
- Modern installer/uninstaller follows OS appearance on Inno Setup 6.6+;
  older toolchains use the existing modern fallback. File-preservation and
  verification rules are unchanged.
- Material Studio has live scalar sphere preview, sliders and exact values,
  existing texture staging and compatible portable material packages.
  The swatch is deliberately approximate; packed maps, normal maps,
  renderer lighting and physical refraction are not reproduced in it.

## Pivot
The Object information panel no longer hides pivot controls in advanced mode.
Center/base presets use local bounds; Reset restores the template/default
point. Each selected object's prior pivot and custom flag are captured together
for undo/redo. Presets change the rotation point; they do not compensate all
existing animated transform keys to keep the model visually stationary.

## Validation
Run the standalone kernel test:
```
g++ -std=c++17 -Wall -Wextra -Werror -O2 -I CppProject tools/physics/test_physics.cpp -o test-physics
./test-physics
```
Before release: build the GML translator, run native Qt widget tests on
Windows with light/dark and scaled displays, verify installer and
uninstaller, exercise each collider and camera bake in editor, and visually
compare material output (normal/packed maps) to the render engine.
