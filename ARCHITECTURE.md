# Architecture

> **Current SDK 6.0.0 source (16 Dec 2026):** [Plugin platform architecture and source map](docs/sdk-platform-v6.md) supersedes older extension and weather descriptions below. SDK 6 provides a bounded C ABI worker, dependency resolution and two provider services; the native scene, timeline and renderer are still host-owned. Dynamic Weather is historical and retired from the active 1.0 preparation runtime. The rest of this document preserves the earlier source audit.


## Scope and source basis

MotionForge is a native desktop animation editor built from **GML editor logic translated to C++17** and a handwritten **C++17 application, rendering and resource layer**. The final application is the CMake `MotionForge` target. GameMaker project files remain authoring and translation inputs; the inspected native application does not require the GameMaker runner to execute its generated editor code. [CMake][cmake] [Translator][translator] [Application lifecycle][app]

This document describes the repository as audited on **15 December 2026**:

| Snapshot | Role in this document |
| --- | --- |
| Architecture source checkpoint [`a7a51232f4ccf96685bc4919ec0d2d3f5c622585`][main-commit], tree `5ac4430e24bc2b4292f1a0f12f64be80b9c5c841` | Baseline for architecture descriptions, including the updater merged through [PR #5][pr5] |
| Historical main [`9e620114e1ac92487c4ffa5e7b53b402e881affc`][historical-commit], tree `f75d7dbde00fab8c0a33481cbc37804f20a28291` | Earlier bootstrap checkpoint before the updater integration |
| Build-only commit [`2bd5d5009a07b7166b4d45b7884db04ac8a93df9`][buildonly-commit] | Same source tree as the audited main commit; provides the corresponding Windows build evidence |
| Verified Windows checkpoint [`894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b`][guard-commit], tree `9f1111a06a9f64c18a2d0875085c1150682a425b` | Includes the subsequent compilation and string-runtime repairs; complete Windows build and package gates passed. Main `66d76270…` later merged the identical tree |
| Build and test observations | Evidence for the particular commit, configuration and checks named below; not a guarantee of desktop, driver or file-format compatibility |

The inspected main tree has no Rust source or Cargo manifest. Its current build graph is C++/GML with PowerShell, shell, Python and JavaScript support tooling. Historical implementation descriptions should be checked against the pinned snapshots above before reuse. Relative links in this document navigate the checkout; the source citations resolve to fixed GitHub commits.

## Alpha.2 architecture additions

The current development tree extends the audited foundation in the following areas. Their implementation and validation status are documented separately from the historical checkpoints above.

**UI coordinates and presentation.** [InterfaceScale.hpp](CppProject/InterfaceScale.hpp) defines the requested/automatic/applied scale policy. [AppHandler](CppProject/AppHandler.cpp) applies changes before a native frame, deferring them while a click or drag is active. [AppWindow](CppProject/AppWindow.cpp) supplies logical framebuffer dimensions and reversible pointer transforms; Direct3D presentation and [GLWidget](CppProject/Render/GLWidget.cpp) fill the physical window with that framebuffer. Generated GML layout, window dimensions and pointer hit tests share those dimensions. The existing settings schema persists manual scale and Auto independently. See [UI scale](docs/ui-scale.md) for the fitting limits and remaining desktop checks.

**Project writes and recovery.** [RecoveryStore](CppProject/Recovery/RecoveryStore.hpp) implements bounded JSON snapshots, a locked recovery index, atomic writes and preparation of a separate restore workspace. [RecoveryFunc.cpp](CppProject/Gml/RecoveryFunc.cpp) exposes nine native functions declared in [CppGen/gml.json](CppGen/gml.json); it also hosts the recovery chooser and cancellable resource copy. GML owns checkpoint timing, consent to replace the current scene, dirty state and Save As. External-format preparation is shared by Browse and asset import and finishes before the current project is reset. Snapshot metadata records the asset source directory while ordinary resource paths remain unchanged. Recovery copies the current asset folder rather than versioning every asset with each snapshot. See [recovery](docs/recovery.md).

**Fatal errors and restart.** [ErrorDialog](CppProject/ErrorDialog.cpp) uses Qt application metadata and a default native MotionForge theme without reading generated scene or UI globals. [AppHandler](CppProject/AppHandler.cpp) stops frame scheduling and window redraws after a caught fatal error; its frame handler returns before submitting another graphics batch, and native HTTP callbacks stop re-entering GML. The failure path retains completed snapshots without serializing the damaged scene or marking its recovery session clean. A requested restart is deferred until tracked worker threads and pending cache writes have finished, then launches the current executable without replaying startup arguments. This avoids automatically reopening the same failing `--open` file. The focused [Qt error-flow tests](tools/ui/test_error_flow.py) cover dialog actions and shutdown ordering with controlled process-launch boundaries. Actual Windows restart, complete editor rendering and the reported Prisma3D failure remain separate validation tasks.

**Shell opening and Windows Setup.** [OpenRequest.hpp](CppProject/Launch/OpenRequest.hpp) accepts one explicit `--open` request for an existing supported file from Qt's Unicode arguments. [LaunchFunc.cpp](CppProject/Gml/LaunchFunc.cpp) exposes it once to startup GML; dispatch waits for resources and the main window. Project formats open a scene, while model/object/clip formats use asset insertion. The [Inno Setup script](tools/release/motionforge-installer.iss) packages the verified native install tree into a per-user, separate-version installer. Its optional version-specific Open with registrations do not change file defaults. The update system continues to consume the portable ZIP rather than Setup. [Windows installation](docs/windows-installation.md) documents the generated uninstaller, preserved data trees and real install/uninstall CI gate.

The native modules use the existing CMake recursive source discovery. No handwritten changes belong in `CppProject/Generated/`. The focused [UI](tools/ui), [recovery](tools/recovery) and [integration](tools/systems/test_integration.py) suites cover contracts below the desktop application; a complete Windows build and interactive GPU test remain distinct checks.

## Component map

| Area | Responsibility | Primary files |
| --- | --- | --- |
| Editor and document behavior | Application events, timeline editing, project state, UI drawing, resource insertion, undo/redo and render scheduling | [GmProject/scripts](GmProject/scripts), [GmProject/objects](GmProject/objects), [GmProject/Mine-imator.yyp](GmProject/Mine-imator.yyp) |
| Translation tool | Reads supported GML and GameMaker asset metadata, resolves types/scopes, and emits native declarations, code and asset inventory | [CppGen/Sources](CppGen/Sources), [CppGen/gml.json](CppGen/gml.json) |
| Generated editor code | Build output containing translated scripts, object classes, globals, asset registration and the CMake asset manifest | `CppProject/Generated/` |
| Application host | Qt application lifetime, native windows, events, timer-driven updates, audio updates, HTTP callbacks and application errors | [AppHandler.cpp](CppProject/AppHandler.cpp), [AppWindow.cpp](CppProject/AppWindow.cpp) |
| GML/native boundary | Implementations of supported built-ins and native replacements for selected editor functions | [CppProject/Gml](CppProject/Gml), [CppProject/Function](CppProject/Function), [CppProject/Library](CppProject/Library) |
| Runtime values and assets | Dynamic values, strings, arrays, vectors/matrices, object IDs, member lookup, buffers, surfaces, sprites, fonts and sound objects | [CppProject/Type](CppProject/Type), [CppProject/Asset](CppProject/Asset) |
| Rendering | Graphics-device state, framebuffer and texture management, mesh/primitive submission, shaders, batching and profiling | [CppProject/Render](CppProject/Render), [CppProject/Asset/Shader.cpp](CppProject/Asset/Shader.cpp), [GmProject/shaders](GmProject/shaders) |
| World and scenery processing | Minecraft region/chunk/NBT handling, selection and previews, schematic processing and scenery construction | [CppProject/World](CppProject/World), [Function/World.cpp](CppProject/Function/World.cpp), [Function/Builder.cpp](CppProject/Function/Builder.cpp) |
| Native feature modules | Prisma3D conversion, Blockbench conversion and physics baking | [CppProject/Prisma](CppProject/Prisma), [CppProject/Blockbench](CppProject/Blockbench), [CppProject/Physics](CppProject/Physics) |
| Update integration | GitHub release discovery, verified archive staging, data migration and native update UI | [CppProject/Update](CppProject/Update), [Gml/UpdateFunc.cpp](CppProject/Gml/UpdateFunc.cpp) |
| Build and verification | Platform setup, dependency locations, CMake targets, focused tests and Windows packaging checks | [BUILD.md](BUILD.md), [Setup.ps1](Setup.ps1), [Setup.sh](Setup.sh), [.github/workflows](.github/workflows), [tools](tools) |

This map follows the native target's recursive source discovery, generated-code inputs and explicit link dependencies. A directory or binary stored elsewhere in the repository does not, by itself, establish that it is part of the native runtime. [CMake][cmake] [Translator][translator]

## Translation and build graph

```mermaid
flowchart TD
    G["GML scripts, objects and GameMaker metadata"] --> T["CppGen"]
    S["Supported GML specification"] --> T
    T --> C["Generated C++ and asset manifest"]
    C --> B["CMake native target"]
    N["Handwritten C++ and native libraries"] --> B
    R["Sprites, shaders and application resources"] --> B
    B --> E["MotionForge executable and runtime data"]
```

### CppGen's responsibility

CppGen is a separate C++17 command-line executable. It locates the `GmProject` directory, requires a GameMaker `.yyp` file, reads script/object definitions and sprite/shader metadata, and applies the supported-language specification in `gml.json`. Its pipeline parses GML and tokens, resolves scopes and types, and writes C++ rather than interpreting the source in the shipped application. [Translator][translator] [CppGen build][cppgen-build]

The generated outputs include `GmlFunc.hpp`, `Scripts.hpp`, `Globals.cpp`, split `ScriptsN.cpp` and `ObjectsN.cpp` files, `Assets.cpp`, `AddGMLStrings.cpp` and `Assets.cmake`. Asset registration assigns IDs and creates native script, shader and sprite registrations. The resolver cache supports incremental translation; `--clean` bypasses that cache and performs a complete resolve. `--assets-manifest` produces the asset inventory consumed by CMake. [Translator][translator]

The supported language boundary is explicit. Built-in constants, variables and function signatures are declared in `CppGen/gml.json`; corresponding native behavior lives in the C++ runtime. Some GML functions declare a `CppSeparate` implementation, allowing the native build to substitute a handwritten implementation while retaining the editor-facing function. For example, GML JSON loading has such a boundary and the native JSON implementation is in `CppProject/Function/Json.cpp`. This is a project-specific translation contract, not evidence of compatibility with every GameMaker feature. [GML specification][gml-spec] [JSON boundary][json-boundary] [Native JSON][native-json]

`CppProject/Generated/` is regenerable build output. Lasting behavioral changes belong in the originating GML or native implementation, not solely in generated files. [Development rules][agents]

### CMake's responsibility

The application build requires CMake 3.18 or later and C++17. Configuration first refreshes the asset manifest and translated code; a build dependency reruns CppGen when relevant GML, metadata, sprite, shader or specification inputs change. Release translation uses `--clean`. Native C++ sources, generated C++ and resource code are then linked into one application target. [CMake][cmake]

CMake generates a Qt resource collection from sprite frames, shader sources, existing Direct3D shader bytecode and the application icon. It also generates Qt meta-object code explicitly for `World.hpp`. The broad `Common.hpp` runtime header is force-included in the native target, which makes its type aliases, platform macros and shared dependencies part of the compilation environment. [CMake][cmake] [Common runtime definitions][common]

The project uses `DEV_DIR` for extracted dependency sources and the exact Qt installation. Platform setup scripts locate the toolchain, extract bundled source archives and invoke dependency or application builds. This is separate from the smaller component tests, which can compile selected modules against system development packages. [Windows setup][setup-win] [Unix setup][setup-unix] [Focused workflows][systems-workflow]

## Application runtime

### Host, events and editor state

The entry point creates `AppHandler`, which establishes the selected graphics API, `QApplication`, runtime string/vector state, audio and the main window or headless render target. `AppWindow` is a Qt `QMainWindow` containing a Direct3D-backed widget or an OpenGL widget. Much of the editor interface is drawn through the generated editor/render path; Qt also supplies operating-system windows, dialogs, input delivery and application services. [Application lifecycle][app] [Window host][window]

The central update loop is `AppHandler::timerEvent`. It updates audio and asynchronous sound loads, iterates the active windows, prepares an offscreen surface and calls the translated `app_event_create`, `app_event_step` and `app_event_draw` functions. It then submits pending graphics batches and presents each window. During resource loading, update work and redraw frequency are controlled separately. Native Qt events are translated into the key, pointer and asynchronous-response state expected by the generated editor. [Application lifecycle][app]

The runtime preserves GML-oriented data semantics through native types. `RealType` is a double, `IntType` is a signed 64-bit integer, and `VarType` represents values including numbers, booleans, strings, vectors, matrices and arrays. `Object` instances have asset IDs, typed member access and tables for dynamically accessed members and instance functions. Generated code and handwritten functions therefore share a concrete runtime object model rather than communicating through a separate service process. [Common runtime definitions][common] [Variant values][variant] [Object model][objects]

### Work distribution

The code uses several mechanisms for work outside the main update loop:

- **OpenMP:** parallel loops in scenery construction, including section population in `Function/Builder.cpp`. The application caps the configured OpenMP thread count at the runtime's declared maximum.
- **Qt worker execution:** audio decoding uses `QThreadPool`/`QRunnable`; world loading exposes Qt signals and slots; compression writes use a `QThread` and report completion back through queued callbacks.
- **Asynchronous networking:** the GML HTTP bridge issues Qt network requests and routes completion/progress into the editor's asynchronous event map.

These are observed code paths. Their presence does not establish a throughput improvement, an absence of blocking work or a measured scaling curve. [Builder parallelism][builder] [Audio implementation][sound] [World types][world-types] [Compression][compression] [HTTP bridge][http] [Application lifecycle][app]

## Rendering architecture

### Device backends

| Backend | Source-selected platforms and behavior | Evidence boundary |
| --- | --- | --- |
| Direct3D 11 | Default on Windows. Creates a hardware device and offers feature levels 11.0 and 10.0; manages D3D textures, buffers, render targets and window swapchains | The feature-level list is a creation request, not a tested hardware compatibility matrix |
| OpenGL | Default on non-Windows builds and selectable on Windows with `--gfx gl` or `--gfx opengl`. Uses Qt contexts and offscreen surfaces | The code requests a 4.3 Core context. Actual context creation and driver behavior require runtime verification |

The defaults are in `Common.hpp`; argument handling is in `AppHandler.cpp`; device and context creation are in `GraphicsApiHandler.cpp`. OpenGL shader initialization separately probes GLSL 4.0/4.3 features, starting from a lower shader-language path. That probing does not itself prove that the earlier context request succeeds on every platform. In particular, the presence of macOS setup branches is insufficient evidence of working macOS rendering. [Backend defaults][common] [Application arguments][app] [Graphics devices][graphics] [Shader initialization][shader]

### Render scheduling and submission

GML render scripts choose **Quick**, **Standard** and **Realistic** behavior and schedule the scene, lighting and image-processing passes. The higher-quality path builds multiple buffers for scene attributes, applies shadow and lighting passes, then conditionally applies indirect illumination, ambient occlusion, reflections, fog and camera/image effects. Realistic mode can accumulate samples; Standard explicitly disables the indirect/reflection settings and selects FXAA in `render_start`. [Render configuration][render-start] [High-quality pipeline][render-high]

The native layer supplies the execution mechanisms: `GraphicsApiHandler` controls backend state and render targets; surfaces/framebuffers own GPU outputs; primitive and vertex-buffer renderers collect and submit draws; shader implementations map the shared shader representation onto each backend. Vertex-buffer batching stores object transforms and can submit grouped geometry. Render-surface pooling reuses surfaces by owner and resolution. These are implementation mechanisms, not measured performance guarantees. [Graphics devices][graphics] [Vertex submission][vertex-renderer] [Surface pool][surface-pool]

Scene picking and ray queries use a separate CPU geometry path. Each native vertex buffer can build a TinyBVH acceleration structure; the raycast path first checks bounds, builds the structure on demand and calls `bvh.Intersect`. This establishes a concrete use of the bundled TinyBVH source in native scene queries. [Vertex-buffer geometry][vertex-buffer] [Ray queries][raycast]

### Shader and resource boundary

Shader inputs originate in `GmProject/shaders` and `CppProject/Asset/Shaders`. The native shader layer reads and transforms these sources for the active API. OpenGL compiles the resulting stages through `QOpenGLShaderProgram`. Non-Release Direct3D builds can invoke `D3DCompile` and refresh cached bytecode. [Shared shader layer][shader] [OpenGL stages][shader-gl] [Direct3D stages][shader-d3d]

**Release Direct3D uses embedded `.d3d` bytecode.** CMake collects existing bytecode into the executable's Qt resources; the Release shader loader does not compile a missing stage. Consequently, successful C++ compilation and an early `--version` smoke check do not demonstrate that every embedded shader matches its current source or that all render passes produce correct images. This boundary is material when reviewing changes to GML/native shader sources. [CMake resource assembly][cmake] [Direct3D cache behavior][shader-d3d]

## Documents, resources and feature integration

### Persistence and external files

Modern `.miproject` files follow the existing JSON-oriented project pipeline. Project serialization writes format/version information and document sections for objects, resources, timeline state and environment/render settings. The loader retains branches for older `.mproj`/`.mani` inputs and ZIP-contained projects. Recognized legacy branches are evidence of intended compatibility; representative files still need load/save testing. [Project loading][project-load] [Project serialization][project-save] [Serialization header][project-save-start]

`.miobject` remains the scene/object exchange boundary used by the newer importers, and `.mimodel` carries generated model resources. Resources can be separate files referenced by a project or imported bundle. The importers emit model files, images, object documents and conversion reports, so a prepared bundle is a group of related files rather than just its top-level document. [Prisma conversion][prisma-model] [Blockbench conversion][blockbench]

Runtime distribution data comes from `GmProject/datafiles`. CMake installs `Data`, `Particles` and `Schematics`, creates appropriate user folders, and handles platform runtime libraries separately. Developer configurations copy runtime data beside the build output. Release startup selects the application directory as its working directory. These paths are distinct from Qt-embedded sprites, icons and shaders. [CMake install layout][cmake] [Application working directory][app]

### Native feature modules

| Feature | Integration pattern in the audited main snapshot |
| --- | --- |
| Dynamic weather | GML timeline/state and drawing scripts, translated with the editor and integrated into the existing render path |
| Cinematic cameras | GML camera presets/math and timeline controls using the editor's existing camera and projection mechanisms |
| Physics baking | A native C++ solver and Qt JSON boundary; the GML bridge passes a scene to `motionforge_physics_bake` and receives sampled tracks for editable keyframes |
| Blockbench import | Native JSON conversion of supported `.bbmodel` data into native model/object resources, with an interactive clip/destination bridge and a separate conversion CLI |
| Prisma3D import | Native document/archive decoding and scene conversion, exposed through GML bridge functions and a separate conversion CLI |

The physics module implements its own bounded sphere/box and distance-joint simulation; the inspected build does not link Bullet or PhysX for it. Blockbench and Prisma3D are input formats handled by native converters, not evidence that either external editor or its runtime is embedded in MotionForge. Detailed feature limits belong in [FEATURES.md](FEATURES.md) and the guides under [docs](docs). [Physics solver][physics] [Physics bridge][physics-bridge] [Importer bridges][file-bridge] [Prisma conversion][prisma-model] [Blockbench conversion][blockbench]

### Minecraft data path

The world subsystem models saves, regions, chunks, sections and NBT data, and exposes world selection/preview operations to the editor through native functions. The builder converts selected world/schematic data into native scene/scenery structures. Resource-pack loading and caches are additional native paths; they are not independent editor runtimes. [World types][world-types] [World bridge][world-bridge] [Builder][builder] [Pack cache][pack-cache]

## Dependencies and observed use

Versions below are **source-archive/build-recipe pins** unless otherwise qualified. They do not independently identify the contents, compiler flags or provenance of every prebuilt archive. Redistribution and license conclusions are handled by [LICENSE_AUDIT.md](LICENSE_AUDIT.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

| Dependency | Build relationship | Observed native use |
| --- | --- | --- |
| Qt **5.15.19** | Exact CMake package; Widgets, Gui, GuiPrivate and Network targets. Setup builds a static QtBase installation | Application/windows/events, images and containers, file/JSON services, native dialogs, OpenGL contexts, HTTP/TLS |
| OpenMP | CMake `OpenMP::OpenMP_CXX`; platform runtime selected/installed separately | Parallel scenery-builder loops and thread-count/query functions |
| OpenAL Soft **1.24.3** | Selected static archive on each platform; native code declares `AL_LIBTYPE_STATIC` | Audio device/context management, buffers, sources and playback |
| FFmpeg **5.1.10** | Static avformat, avcodec, avutil, swresample and swscale archives | Sound decoding/resampling; movie encoding, format muxing and frame pixel conversion |
| x264 **0480cb05** source revision | Linked archive; FFmpeg recipes enable `--enable-libx264` and `--enable-gpl` | Encoder dependency reached through FFmpeg's selected video codec; the application does not directly call an x264 API in the inspected movie path |
| libzip **1.11.4** | Static archive; headers from extracted sources | ZIP extraction, resource/archive access and Prisma3D archive processing |
| Zstandard **1.5.7** | Static archive | Native compressed-data writes and reads through `ZSTD_compressStream2` and `ZSTD_decompress` |
| zlib | Headers selected through Qt's `QtZlib` include path and Qt build configuration | Native gzip/deflate/inflate compression paths |
| FreeType | Headers selected from the Qt source tree; native font code calls its API directly | Font loading, glyph rasterization and atlas preparation |
| TinyBVH, bundled source | `VertexBuffer.cpp` defines `TINYBVH_IMPLEMENTATION`; headers come from `External/Sources/tinybvh` | Native vertex-buffer acceleration structures and CPU ray intersections; exact upstream revision remains unverified here |
| SimplexNoise1234, bundled source | `MathLib.cpp` directly includes the bundled C implementation | The native 1D–4D math wrappers call `snoise1` through `snoise4`, exposed by the corresponding GML wrapper scripts |
| OpenSSL **3.0.21** in the Windows recipe | Windows Qt links supplied static SSL/crypto libraries; setup generates matching public headers from the pinned source archive | TLS through Qt Network, including startup SSL configuration and HTTP operations |
| Windows/macOS system libraries | Explicit CMake system libraries/frameworks and platform API calls | Graphics, window/system integration and native audio support as selected by the platform build |

The table is grounded in both the link graph and call sites: `Sound.cpp` calls FFmpeg and OpenAL, `MovieLib.cpp` calls FFmpeg encoding/muxing/scaling functions, `FileLib.cpp` and `PrismaArchive.cpp` call libzip, `Compress.cpp` calls zlib/Zstandard, and `Font.cpp` calls FreeType. TinyBVH is implemented through `VertexBuffer.cpp` and called by `Raycast.cpp`; SimplexNoise is called by `MathLib.cpp`. Qt HTTP requests are issued in `Gml/MiscFunc.cpp`. [CMake links][cmake] [Dependency recipes][setup-win] [Audio][sound] [Movie export][movie] [ZIP operations][file-lib] [Prisma archives][prisma-archive] [Compression][compression] [Fonts][font] [Ray queries][raycast] [Simplex bridge][math-lib] [HTTP][http]

Platform distinctions matter:

- **Windows:** the application selects the static MSVC runtime. Qt is configured with `-static -static-runtime`; other native libraries are selected from `External/Win64` or `External/Win32`. `vcomp140.dll` is installed separately.
- **Linux:** the CMake install copies `External/Linux/*.so*` to `Data/Libraries` and sets a relative runtime search path. That inventory includes SSL/crypto libraries with `.so.1.1` names and XCB/XKB helpers. Those names are not proof that the Windows OpenSSL pin describes Linux's supplied binaries or the selected host Qt/TLS build.
- **macOS:** the target links platform frameworks and uses a relative OpenMP load path. CMake selects the supplied OpenMP runtime for x86_64 and a Homebrew runtime for arm64.

Qt setup also requests bundled PNG/JPEG, zlib, HarfBuzz, PCRE and double-conversion components. These are transitive Qt build inputs; they should not be omitted from a complete distribution/license inventory merely because the application does not call their APIs directly. [CMake links/install][cmake] [Windows recipe][setup-win] [Unix recipe][setup-unix]

## Validation and platform status

| Platform/configuration | Implemented build path | Verification level established by this audit |
| --- | --- | --- |
| Windows x64 | PowerShell setup, Visual Studio generator, `External/Win64`, static Qt, Direct3D/OpenGL source paths | Full native Release compilation/linking/installation, clean version-process exit, embedded icon/metadata checks, portable ZIP verification and artifact upload passed at `894de2ff…`. Desktop/GPU rendering and live updater migration remain unverified |
| Windows x86 | Explicit `x86` setup option, Win32 CMake platform and `External/Win32` | Build configuration and binaries present; no completed x86 application build/run established |
| Linux | Shell setup, Clang CMake configuration, `External/Linux`, OpenGL source path | Focused Linux component tests and clean translation passed; no full editor or GPU validation established |
| macOS x86_64 | Shell/Xcode path, deployment target 10.15, platform archives/frameworks | Source configuration inspected; full application build and rendering unverified |
| macOS arm64 | Shell/Xcode architecture option, deployment target 11.0, architecture-specific dependency rebuilding described in BUILD.md | Source configuration inspected; full application build and rendering unverified |

Deployment targets and architecture branches express build intent. They are not a certified operating-system support statement. The macOS OpenGL context request, platform archive architecture and the actual runtime dependency set remain items for platform validation. [CMake platforms][cmake] [Windows setup][setup-win] [Unix setup][setup-unix] [Build guide][build-guide] [Graphics initialization][graphics]

`Debug`, `RelWithDebInfo` and `Release` are the principal configurations. Visual Studio additionally has `DebugGL` and `RelWithDebInfoGL` launch configurations that run an existing executable with the OpenGL argument. Release is a Windows GUI executable, uses embedded shader resources, and disables the `--test`/shader-dump development paths. `--version` exits before application/GPU initialization and is suitable for the package's bounded version check. [CMake configurations][cmake] [Command-line handling][app]

## Verification and packaging boundaries

### Successful Windows checkpoint

At **07:57 Asia/Tashkent on 15 December 2026** (02:57 UTC), Windows [run 49449597114][windows-guard] at `894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b` completed native Release compilation, linking, installation, executable/icon/package verification and artifact upload successfully. Its publication job was skipped because the commit requested a build only. This is a verified build artifact; a later authorized release build is a separate publication checkpoint. [Successful build job][windows-guard-job]

| Checkpoint artifact property | Recorded value |
| --- | --- |
| Portable ZIP | `MotionForge-0.1.0-alpha.1-windows-x64.zip` |
| Portable ZIP size | 30,931,377 bytes |
| Portable ZIP SHA-256 | `f2733318d7a98586f666ebbe0b67a019d1f0154f0c6c3a0839794bbb5e755e76` |
| GitHub Actions artifact | [`16838490141`][windows-guard-artifact], named `MotionForge-0.1.0-alpha.1-windows-x64-894de2f` |
| Actions wrapper size | 30,933,246 bytes |
| Actions wrapper SHA-256 | `73a7aecf3567bb8db6b16b84093b3feb81defaf4a8a821fa33099d501d9e0f39` |

The Actions download wraps four outputs: the portable ZIP, update manifest, package-verification report and checksum list. Its wrapper digest is therefore different from the installable ZIP's digest. These values identify the successful checkpoint artifact; any subsequent release build must be verified against its own manifest and checksums. [Successful build job][windows-guard-job] [Package output contract][package]

The completed package gate establishes the x64 PE format, version resources, all required embedded icon images, required runtime content, file/installation hashes and ZIP integrity. The bounded `--version` check printed `MotionForge 0.1.0-alpha.1` and exited normally. It did not initialize the main editor/GPU, render a scene, export a movie or perform a live update/migration. Those remain explicit runtime validation limits. [Package checks][package] [PE/ZIP verifier][package-verifier]

### Component checks and earlier integration failures

The historical main checkpoint passed focused systems CI ([run 49441031300][systems-run]) and Prisma/clean-translation CI ([run 49441031344][prisma-run]). The audited main source tree also passed systems/updater CI ([run 49442537309][updater-systems-run]) and Prisma/clean-translation CI ([run 49442537174][updater-prisma-run]) before it was merged. These exercise native data/geometry/animation/physics conversions, selected weather/camera contracts and a clean CppGen pass. They do not start the complete desktop editor or prove Direct3D/OpenGL image parity. [Systems workflow][systems-workflow] [Prisma workflow][prisma-workflow]

At the **07:28 Asia/Tashkent checkpoint on 15 December 2026** (02:28 UTC), both observed Windows builds had failed during native Release compilation. Historical bootstrap [run 49440932768][windows-bootstrap] built commit `3f5018d5980500488be843c71bb4a54f33d2d976` with tree `f75d7d…`; it successfully built and cached static Qt. Build-only [run 49444402178][windows-buildonly] built `2bd5d5…`, whose `5ac4430…` tree is identical to audited main `a7a5123…`; it successfully reused that cache and then reported the same root compiler failures. Package verification and publication were skipped. No completed Windows executable/package or GPU result is established by these observations.

The first compiler diagnostic in both runs was a native-to-generated signature mismatch: `Asset/Sound.cpp:570` calls `error("errorloadaudio")`, while the generated `CppProject::error` declaration requires a different argument list. A second group starts at `PrismaGeometry.hpp:252`, where the local name `slots` conflicts with Qt's keyword macro; the application force-includes `Common.hpp`, which includes `QApplication`. Qt 5.15.19's header defines that macro, and a read-only preprocessing check confirmed the corresponding expansion with the available Qt 5.15.15 headers. These failures demonstrate integration conditions that the smaller component test builds did not exercise. After those results, separately approved build repair [`c71cc081`][repair-commit] changed three files: route the audio and analogous world-import error calls through the native script dispatcher, and rename the colliding Prisma local identifier. Those follow-up edits are outside the pinned main snapshot. Focused syntax/type checks and the existing Prisma geometry tests passed locally. Windows [run 49447363722][windows-repair] subsequently compiled, linked and installed the Release executable successfully. The package step then failed: `--version` printed the expected `MotionForge 0.1.0-alpha.1` text but exited with Windows status `0xC0000005` (access violation). Artifact upload and publication were skipped. At that intermediate checkpoint, the native build was successful but clean process exit and a verified portable package were still unresolved. A read-only reproduction identified a string-runtime null dereference during destruction before application initialization; a one-line guard passed a focused sanitizer check in a scratch copy. The user subsequently authorized necessary minimal build/startup/exit repairs. The one-line string-runtime guard was published as [`894de2ff`][guard-commit], based on main `9211595c…` after the documentation and three compilation repairs were merged. Windows [run 49449597114][windows-guard] then passed the complete build and strict package checks, resolving the recorded version-exit failure. No package gate was weakened. [Historical job diagnostics][windows-bootstrap-job] [Audited-tree job diagnostics][windows-buildonly-job] [Audio call site][sound] [Geometry header][prisma-geometry] [Forced include][cmake] [Qt keyword definitions][qt-keywords]

The Windows workflow defines a verification sequence after a successful compile: executable version metadata, a 15-second `--version` exit check, x64 PE headers, actual embedded icon resources, required runtime files, per-file installation hashes, ZIP consistency and archive checksums. These checks establish specific package properties when they pass; they do not exercise the main window, a GPU frame, export correctness or an authenticated updater session. [Windows workflow][windows-workflow] [Package checks][package] [PE/ZIP verifier][package-verifier]

The repository's render-validation path uses a development build with `--test <project>` and optional renderer/pass/range selections. A headless invocation still initializes a graphics device/context. Image output, runtime errors, saved-project behavior and repeatability need evaluation on the actual target backend. [Validation instructions][agents] [Render settings][render-guide] [Application initialization][app]

## Updater architecture

The updater is present in audited main `a7a5123…` after [PR #5][pr5] was merged on 15 December 2026. Its presence in source is separate from successful Windows integration or a live update result.

The updater adds a small native subsystem under `CppProject/Update` and two registered GML entry points. Settings and startup integration call a Qt dialog/network layer; headless sessions return without creating a dialog. Responsibilities are separated into:

| Module | Responsibility |
| --- | --- |
| `UpdateCore` | Version/channel selection, release and manifest checks, package validation, extraction, recovery copies and installation into a separate version directory |
| `UpdateNetwork` | Qt asynchronous GitHub requests, explicit redirects, transfer limits/deadlines and downloads |
| `UpdateDialog` | User interaction, preferences, cancellation, background installation and optional Windows Credential Manager access |
| `Gml/UpdateFunc.cpp` | Bridge from translated editor functions to the native updater |

The installation contract uses a ZIP with one `MotionForge/` root, an external `update-manifest.json` describing the archive and an internal `installation-manifest.json` mapping shipped files to SHA-256 values. Installation prepares a separate directory, preserves the running installation, migrates the designated portable-data folders and records recovery information before committing the staged directory. The source implements bounded checks and file preservation rules; a live Windows update/migration remains a separate validation requirement. [Updater core][update-core] [Updater network][update-network] [Updater dialog][update-dialog] [Updater bridge][update-bridge] [Update contract][update-guide]

The feature reuses Qt Network and libzip and adds Windows Credential Manager calls through the Windows system API. It does not introduce an independent update service, overwrite the running executable or establish an offline publisher-signature mechanism. Component/translation CI passed at the identical source tree in [systems run 49442537309][updater-systems-run] and [Prisma/translation run 49442537174][updater-prisma-run]. Those component results do not establish Windows Credential Manager behavior or live private-repository authentication/migration. The separately completed Windows build/package checkpoint is recorded above and does not itself exercise those live updater paths.

## Change boundaries for maintainers

The architecture has several consequential boundaries:

1. **GML/native declarations must agree.** New editor-facing native calls require the supported signature and implementation to remain synchronized; clean translation covers one side of this contract, while native linking covers another.
2. **Generated code is disposable.** Source edits must survive a fresh CppGen run.
3. **Shader source, cached bytecode and rendering are separate evidence.** A Release compile can succeed without exercising embedded shader stages.
4. **Document conversion and application behavior are separate evidence.** A correct converted bundle still needs editor loading, saving, animation playback and rendering checks.
5. **Dependency recipes and supplied archives are separate evidence.** Pinned source filenames and build options do not substitute for binary provenance or redistribution review.
6. **Platform branches require platform validation.** A build recipe, deployment target or bundled library does not alone establish that the complete application works on that operating system.

These follow directly from the translation, resource, packaging and platform mechanisms described above. Use [BUILD.md](BUILD.md) for setup, [FEATURES.md](FEATURES.md) for capability scope, [LICENSE_AUDIT.md](LICENSE_AUDIT.md) for license/provenance findings and [RENDER.md](RENDER.md) for render-validation parameters.

[main-commit]: https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585
[historical-commit]: https://github.com/KBRDevUz/MotionForge/commit/9e620114e1ac92487c4ffa5e7b53b402e881affc
[buildonly-commit]: https://github.com/KBRDevUz/MotionForge/commit/2bd5d5009a07b7166b4d45b7884db04ac8a93df9
[pr5]: https://github.com/KBRDevUz/MotionForge/pull/5
[cmake]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/CMakeLists.txt
[translator]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppGen/Sources/Program.cpp
[cppgen-build]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppGen/CMakeLists.txt
[gml-spec]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppGen/gml.json
[json-boundary]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/json_load/json_load.gml
[native-json]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Function/Json.cpp
[agents]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/AGENTS.md
[setup-win]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/Setup.ps1
[setup-unix]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/Setup.sh
[build-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/BUILD.md
[render-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/RENDER.md
[app]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/AppHandler.cpp
[window]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/AppWindow.cpp
[common]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Common.hpp
[variant]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Type/VarType.hpp
[objects]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Object.hpp
[builder]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Function/Builder.cpp
[sound]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Sound.cpp
[world-types]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/World/World.hpp
[compression]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Compress.cpp
[http]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/MiscFunc.cpp
[graphics]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Render/GraphicsApiHandler.cpp
[shader]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Shader.cpp
[render-start]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_start/render_start.gml
[render-high]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_high/render_high.gml
[vertex-renderer]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Render/VertexBufferRenderer.cpp
[surface-pool]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/render_surface_pool_set/render_surface_pool_set.gml
[shader-gl]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/ShaderLoadOpenGL.cpp
[shader-d3d]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/ShaderLoadD3D11.cpp
[project-load]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_load/project_load.gml
[project-save]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_save_project/project_save_project.gml
[project-save-start]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/project_save_start/project_save_start.gml
[prisma-model]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaModel.cpp
[blockbench]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Blockbench/BlockbenchModel.cpp
[physics]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Physics/Physics.hpp
[physics-bridge]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Function/Physics.cpp
[file-bridge]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/FileFunc.cpp
[world-bridge]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Function/World.cpp
[pack-cache]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Function/PackCache.cpp
[movie]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Library/MovieLib.cpp
[file-lib]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Library/FileLib.cpp
[prisma-archive]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaArchive.cpp
[font]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Font.cpp
[vertex-buffer]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/VertexBuffer.cpp
[raycast]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Render/Raycast.cpp
[math-lib]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Library/MathLib.cpp
[systems-workflow]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/.github/workflows/motionforge-systems-tests.yml
[prisma-workflow]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/.github/workflows/motionforge-prisma-tests.yml
[systems-run]: https://github.com/KBRDevUz/MotionForge/actions/runs/49441031300
[prisma-run]: https://github.com/KBRDevUz/MotionForge/actions/runs/49441031344
[windows-bootstrap]: https://github.com/KBRDevUz/MotionForge/actions/runs/49440932768
[windows-bootstrap-job]: https://github.com/KBRDevUz/MotionForge/actions/runs/49440932768/job/152189881083
[prisma-geometry]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Prisma/PrismaGeometry.hpp
[qt-keywords]: https://github.com/qt/qtbase/blob/v5.15.19-lts-lgpl/src/corelib/kernel/qobjectdefs.h#L75-L93
[windows-buildonly]: https://github.com/KBRDevUz/MotionForge/actions/runs/49444402178
[windows-buildonly-job]: https://github.com/KBRDevUz/MotionForge/actions/runs/49444402178/job/152206331629
[windows-workflow]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/.github/workflows/motionforge-windows-release.yml
[package]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/release/package-windows.ps1
[package-verifier]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/tools/release/verify-windows-package.py
[update-core]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateCore.cpp
[update-network]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateNetwork.cpp
[update-dialog]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update/UpdateDialog.cpp
[update-bridge]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/UpdateFunc.cpp
[update-guide]: https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/docs/updating.md
[updater-systems-run]: https://github.com/KBRDevUz/MotionForge/actions/runs/49442537309
[updater-prisma-run]: https://github.com/KBRDevUz/MotionForge/actions/runs/49442537174

[repair-commit]: https://github.com/KBRDevUz/MotionForge/commit/c71cc081aacd196745dcc35bbf30514b626e4a8f
[windows-repair]: https://github.com/KBRDevUz/MotionForge/actions/runs/49447363722

[guard-commit]: https://github.com/KBRDevUz/MotionForge/commit/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b
[windows-guard]: https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114

[windows-guard-job]: https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114/job/152219466096
[windows-guard-artifact]: https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114/artifacts/16838490141
