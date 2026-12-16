# Native editor UI refresh

This document describes the native UI refresh in the Alpha.8 candidate, not the earlier Alpha.7 binary. MotionForge is a native C++/GML and Qt application. The ReUI component patterns inspire the visual hierarchy; the desktop does not embed a React/ReUI website or require WebView.

## Shared native components

The editor uses a common rounded surface and bordered control helper in `GmProject/scripts/draw_button_label/draw_button_label.gml`. The helpers use the existing native drawing batch and theme roles. No new shader, image dependency, UI permission, SDK version, or ABI is required.

| Area | Improvements |
|---|---|
| Inspector and settings | Text inputs, numeric fields, draggers, grouped fields, switch, slider, range slider, segmented control, color swatches, collapsible sections, shortcut badges |
| Asset and resource lists | Rounded inset list selection, smaller visual scrollbars and consistent search fields |
| Menus and overlays | Context menus, dropdowns, settings popovers, popup headers, native Qt list/table/tree states |
| Timeline | Responsive toolbar rows, page arrows in shallow docks, play/stop priority, readable ruler, alternating track rows, selected track indicator, audio clips and marker chips |
| Projects | Recent rows, New Project/Save As location cards, export sections, progress bars |

The existing actions, disabled checks, keyboard shortcuts, timeline position and selection semantics are retained. Toolbar paging is ephemeral and uses a single deterministic geometry calculation for the header and body. For narrow, shallow docks, the arrows access additional controls without growing the timeline header over the tracks. The timer remains in the first toolbar page. Track area and tab arrangement are not persisted differently.

## Verification

Run `node tools/ui/test_reui_deep.js` from the source root. It executes the production layout and primitive helpers with mocked drawing functions, checks every action slot over a wide range of panel sizes, verifies bounded rounded geometry, and checks the shared component integration. The existing SDK planning tests stay applicable.

Actual Windows DX11/OpenGL visual validation, click/keyboard interaction and high-DPI contrast review are outstanding. The exact-commit Alpha.8 build and installer/package gates must pass before publication, separately from interactive QA.

## Inspector and asset browser

Render preset, Library and Resources actions share a wrapped 28px grid. Preview cards, notification surfaces, inspector hint rows, section labels and the export progress card use the shared rounded surfaces. Search and text field widths reserve space for filters, view controls and editable values. Native renderer and SDK behavior are unchanged.
