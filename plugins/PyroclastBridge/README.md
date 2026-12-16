# Pyroclast Bridge — experimental SDK 6 native plugin

This independent adapter uses the wind gust formula from [BeHaVeZ/Pyroclast](https://github.com/BeHaVeZ/Pyroclast), pinned at commit cee1f18359a8a2a671077e0f70024e58bd806a55 (src/simulation/wind.cpp, Apache-2.0). See LICENSE. The upstream project is not affiliated with MotionForge; this is not its complete renderer. The original equation is adapted to sample a numerical project snapshot and map wind magnitude to native emitter speed and spread. The output is a single editable emitter, using MotionForge's existing particles. No GPU compute, smoke volumes, scene compositing, continuous airflow or upstream executable is bundled.

## Build and install (Windows x64)

From this source directory in a Visual Studio x64 developer prompt with Node 18+ and MotionForge SDK 6 CLI:

```powershell
mfplugin build
mfplugin validate
mfplugin keygen
mfplugin package --output PyroclastBridge.mfplugin
mfplugin inspect PyroclastBridge.mfplugin
mfplugin install PyroclastBridge.mfplugin --host "C:/Users/user/AppData/Local/Programs/MotionForge/MotionForge.exe"
```

Use your own persistent publisher key. Never publish .mfkeys. Review the verified package and explicit install prompt, then enable/pin the exact version in Project Plugins. Select an existing particle spawner in the editor, open its library properties and choose Extension Studio → Wind-shaped smoke. Confirm the generated emitter. The resulting native particle asset is editable and saveable. On Alpha.7 the existing UI shortcut route can also expose particle extensions; this branch adds the direct library button.

Windows PE compilation, worker execution and rendered visual QA are required before any trusted marketplace publication. No release asset or signed binary is claimed by this source alone.
