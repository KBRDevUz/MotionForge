# Interface scale

Open **Settings → Interface → Appearance → UI scale** to resize MotionForge's editor controls. Buttons, labels, menus, panels and timeline controls use the same coordinate scale. The setting applies on the following frame after the active click or drag is released; restarting is unnecessary.

| Choice | Behavior |
| --- | --- |
| Auto | Follows the main window's screen DPI, rounded to a 25% step. Moving the window to another screen updates the applied size. |
| 75% | Smaller controls and more room for the scene and timeline. |
| 100% | Normal editor size. |
| 125%–300% | Larger controls, in 25% steps, subject to the available window size. |
| Reset UI scale (100%) | Returns to the normal manual preference. |

The requested size and **Applied scale** can differ. MotionForge reduces the applied size when necessary to retain a workspace of at least 960 × 540 logical pixels in a main window of at least 720 × 405 physical pixels. Enlarging the window restores the requested size when it fits. The preference is retained, including while Auto is selected. A display smaller than the minimum physical size cannot provide that full workspace.

Scale and reset controls appear at the top of Appearance, including on displays using 100% system scaling. The main window's minimum size keeps these controls accessible on supported desktop resolutions. The existing Compact interface setting remains a separate preference.

## Scope

Scaling applies to MotionForge's custom editor interface and its detached editor windows. Native operating system dialogs, window borders and title bars follow the operating system's settings. Scene transforms, model dimensions and the project's image/video export resolution are unchanged. The editor viewport changes size along with the surrounding interface; its interactive preview may therefore use a different resolution.

The custom interface renders into a logical framebuffer and is presented across the window's physical bounds. Pointer hit testing and cursor warping use the same conversion, including fractional scales and odd window dimensions. DirectX and OpenGL use the same logical sizing policy. Headless scene rendering remains independent of UI scale.

## Preferences and verification

The existing `interface.scale` and `interface.scale_auto` preference fields remain in use. There is no project-format migration. Scale application is deferred to the start of a native frame so that layout, rendering and input do not use different scales within one frame.

Focused tests can be run from the repository root:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tools/ui/test_interface_scale.cpp -o /tmp/motionforge-ui-scale-test
/tmp/motionforge-ui-scale-test
node tools/ui/test_interface_scale.js
```

These tests cover DPI choices, fitting after resize, framebuffer/pointer coordinate round trips, control hit tests and GML preference behavior. They do not replace a Windows GUI smoke test of both DirectX and OpenGL: check 75%, 100%, 125%, 150%, 200% and Auto; resize the window; click and drag controls near every edge; inspect detached windows; restart; and verify an export keeps its chosen resolution.
