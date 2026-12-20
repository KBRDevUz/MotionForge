# Render va final acceptance — faqat Windows MotionForge

**Qat'iy qoida:** only actual MotionForge application on Windows x64 renders the user's deliverable. Do not render the film using Blender, game simulators, Python drawings, web/HTML, fake frames or another renderer. Other tools may inspect assets, calculate timing, or play/check the resulting file; they cannot be presented as final MotionForge rendering. A Linux CI component test, mocked Qt screenshot, or hosted test-render fixture is not acceptance of this film. If Windows MotionForge is unavailable, leave rendering as NOT RUN and deliver the editable project with precise instructions.

## 1. Before rendering
- Confirm target app version and render backend (DirectX default, OpenGL where applicable). Use stable available driver; distinguish real GPU vs hosted/software runner. Do not change installation, billing, release or machine settings without authorization.
- Make Save As backup. Open native project from an extracted folder, resolve assets, fonts, textures, pack, animation and sounds. Ensure selected active camera and actual timeline export region. Validate project tempo, movie output FPS, aspect, resolution and exact duration independently.
- Choose final 1920×1080 (or user specified even dimensions), 16:9, FPS (e.g. 30). Video encoders may round odd dimensions to even; set exact intended even size up front. Camera-specific resolution must match project unless deliberate.
- Verify quick representative frames (first, middle, final, each camera cut neighbor, high-risk frames: fog, alpha, physics contact, interior snow). Use native preview and renderer. Check image files are valid/non-black when scene should be lit, not empty; deliberate fade to black is exempt, compare expected content.
- Confirm output directory writable and enough free space. Use unique new file, ensure target file not open or locked by player. Leave unrelated user files and previous renders intact. Native Windows file picker only.

## 2. Render settings, not fake presets
Use Render Studio or the native render/export controls (current version supports Quick, Standard, Realistic). Start from proven lightweight preview and raise quality as needed. Final renderer is chosen by visual target/hardware and tested with scene. Quick is useful blocking, Standard for quality/compatibility, Realistic for higher lighting complexity where supported; not every effect is equally supported by every backend. Inspect actual images rather than promising "Realistic better."
Reference `RENDER.md` for supported setting ranges. Examples: samples integer 1–256, DOF quality 8–64, renderer distance 1,000–100,000; shadow settings, SSAO, reflections, glow, AA, material maps, tone mapping. Start low for test; increase in measured steps, e.g. 16→64 samples if quality warrants. Avoid maxing every option (time/memory).
- Preserve intended color, exposure, camera DOF/blur, shadow/alpha, weather, texture filtering and PBR. Compare skin colors and light across all shots. Check transparency, including frost edge and leaves on both light/dark backgrounds; monitor noise/flicker in rendered transitions.
- Disable or enable export preview per user preference; preview does not determine output correctness. Never accidentally include hidden objects unless user intends it. Verify output renderer, file extension, audio option, region start/end in actual exporter before Start.
- Native exporter supports MP4, MOV, WMV and PNG image sequence from source switch. Select MP4 for usual movie delivery if supported and audio enabled; PNG sequence for frame diagnostics/repair if appropriate (does not itself contain soundtrack). Do not call a PNG sequence an audio movie. No external movie renderer substitution.
- Test 2–5 second native video before full movie; play it, verify duration, FPS, audio level/sync, absence of dropped/corrupt frames and intended camera. Use a fresh file for full range after success. Long render progress must not be advertised as finished until completed and playable.

## 3. Error diagnosis
Native image/movie errors: check logged failure and stage. Source `GmProject/scripts/macros/macros.gml` sets log_file to user_directory_get() + "log.txt"; Windows `CppProject/Function/Util.cpp` resolves user_directory_get() to actual working directory + "Data/". Thus check **Data/log.txt in the actual MotionForge working directory** (installation/layout can differ; inspect actual launcher/log, not guessed absolute path). Copy log rather than overwriting. Capture version, renderer, GPU/backend, exact region, target path, audio source, timestamp and failing code; redact private paths or credentials in shared reports.
- Movie export checks unavailable audio. Restore exact sound file in Asset Manager or intentionally mute/disable audio with user awareness. Do not report a silent render as complete when audio was requested.
- Encoder error: ensure writable output, even dimensions, supported codec/container and unlocked file. Reproduce with 1 frame still then short sample. PNG image export helps isolate encoder versus renderer; do not fake final movie or convert behind the user's back.
- Black image: verify actual active camera, visible objects, light/exposure, resource path, render mode and camera clipping. Look at log and native smoke/still. If renderer context fails, retain error and test another supported backend only with valid environment.
- Crash: keep original and recovery; reproduce in a duplicate/minimal scene. Check memory and heavy settings, assets, backend. Don't repeatedly run expensive full render without fixing failing condition.

## 4. Developer-only render diagnostics (Windows)
Use only when user asks for validation and a **non-Release** MotionForge QA build is present. Follow repository AGENTS.md and RENDER.md. Public Release executable may not expose --test/--pass. Use actual native binary from its own build folder with absolute project path:
```powershell
# Example for the internal RelWithDebInfo Windows build, not public Release.
Set-Location 'C:\actual\MotionForge\build-release'
.\RelWithDebInfo\MotionForge.exe --test 'C:\actual\scene.miproject' --start 0 --end 0 --agent Codex --renderer standard --set 'samples=16'
# Repeat with --gfx OpenGL when available and requested/appropriate.
```
Check output PNG files and run log under the actual timestamped runs folder. The --start/--end test runner range is inclusive; do not confuse with native shot [start,end) intervals. Use --all for full test range if appropriate, --pass all to debug render pipeline and --saveShaders for converted shaders if required. --no_export timing is performance data only, not render acceptance. Run with actual backend and readable project. No compiling/releasing from an authoring task unless user asks.

## 5. Evidence and acceptance checklist
| Gate | What to record |
|---|---|
| Structural | Validator output, unique IDs, references/assets, no path escape |
| Native opening | Actual app version, Save As and reopen in new folder, no missing asset popup unless documented |
| Animation | Whole playback; first/mid/last/cut, pose/IK, reverse seek/cache, contacts |
| Visual | Native screenshots + actual rendered frame paths (inspect alignment, clipping, light, UV/alpha, fog/snow, text) |
| Video | Actual file opens, resolution/FPS/duration, sample and full range, no corruption |
| Audio | Actual audible and synced; no unintended lost track; disclose deliberate silence |
| Hardware/performance | OS, backend/GPU, quality, render duration/frame times if measured |
| Limitations | Exact unresolved asset/channel or unavailable test; don't mark as PASS |

Use PASS only for a test executed against the exact generated project/build with observed result. FAIL with reason and repair plan. NOT RUN for no physical Windows environment, absent source video, missing provider, 72-hour test not executed, etc. Do not infer real GPU or 72h stability from hosted smoke test. Never claim release/stable based only on authored project preflight. Final package includes source and native edited project, assets/credits/manifest, conversion reports, verification notes and actual render artifacts only if rendered.
