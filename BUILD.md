# MotionForge build guide
This guide uses the following folders on Windows:
* MotionForge repo: `C:\Dev\MotionForge`
* Third-party libraries: `C:\Dev\...`

For Mac OS/Linux:
* MotionForge repo: `~/Dev/MotionForge`
* Third-party libraries: `~/Dev/...`

To change the third-party source code location, set the `DEV_DIR` environment variable. To avoid command-length issues with Qt, it's recommended to be a short path.

## Building MotionForge (Windows 64-bit)
1. Set up environment and `DEV_DIR` variable
    1. Open command prompt (via Start menu, right click and run as Administrator)
    2. Run `powershell -Command "Set-ExecutionPolicy RemoteSigned -Scope CurrentUser -Force"` to enable PowerShell scripts.
    3. Run `setx DEV_DIR "C:\Dev" /M`
    4. Run `mkdir C:\Dev`
2. Get Visual Studio from https://visualstudio.microsoft.com/ (2022 or 2026)
    1. Under "Workloads", select "Desktop development with C++"
    2. Under "Individual Components", search for "Git for Windows" and select it
    3. Click "Install"
3. Get Strawberry Perl from https://strawberryperl.com/
4. Open Windows PowerShell (via Start menu)
5. Get MotionForge sources
    1. Run `cd $env:DEV_DIR`
    2. Run `git clone https://github.com/KBRDevUz/MotionForge.git`
    3. Run `cd MotionForge`
6. Set up external libraries and build Qt
    * Run `.\Setup.ps1`
7. Generate Visual Studio project for debugging **(recommended)**
    1. Run `.\Setup.ps1 VisualStudio`
    2. The generated MotionForge solution will open in Visual Studio
    3. To debug Qt types, install Qt Visual Studio Tools from Extensions > Manage Extensions **(recommended)**
        * Add `C:\Dev\Qt\5.15.19\install\bin\qmake.exe` to Tools > Options > Qt > Versions
    4. Run in Debug or RelWithDebInfo mode
8. GameMaker integration
    1. Scripts, shaders and sprites from the GameMaker project can be accessed in Visual Studio under MotionForge > GmProject
    2. Changes to shader files are automatically detected during runtime and reloads them 
    3. Changes to GML script files are automatically detected and converted to C++ during compilation
    4. **Note**: The converted `.cpp` files under `CppProject/Generated/` should not be manually edited!
    5. **Note**: Assets must still be added, removed, reorganized or renamed via the GameMaker IDE
9. Generate Release build in `install\`
    * Run `.\Setup.ps1 Release`

## Windows release packaging

`VERSION` is the release version used by the native build, GitHub updater and package filenames. The checked-in Windows resource `CppProject/Asset/Icons/appicon.rc` must carry matching text versions and a four-part numeric version. Changing the application version does not change the existing project or object file-format identifiers.

The `MotionForge Windows x64 release` workflow builds the current CppGen translator, extracts the bundled dependency sources, restores or builds the matching static Qt 5.15.19 installation, then compiles and installs the complete native application. Its Qt cache includes the source headers and license files needed by subsequent application builds and packaging. Intermediate commits on `build/windows-*` or `release/motionforge-v*` branches build artifacts without publishing a release.

After a local Windows Release build, prepare and verify the portable package with:

```powershell
.\tools\release\package-windows.ps1
```

The script verifies the executable's x64 PE header, embedded icon and version resources, runs `MotionForge.exe --version`, checks the ZIP contents and writes `dist/`. The package includes a complete file-hash inventory in `installation-manifest.json`; `update-manifest.json` identifies the release package for the updater. `SHA256SUMS.txt` and `package-verification.json` accompany the ZIP. These checks verify packaging and bounded startup; interactive GPU and project compatibility checks remain necessary.

To publish an approved version, use the matching `release/motionforge-v<VERSION>` branch with the exact commit subject `Release MotionForge v<VERSION>`. The workflow creates the tag and GitHub release only after the build and package checks pass, and only while the branch still points to the verified commit. Tags and already published assets are not replaced. Prerelease versions are published in the Beta update channel. A manually dispatched publish also checks the branch and package identity.

## Building MotionForge (Mac OS Intel)
1. Open terminal (⌘+Space and type terminal)
2. Set up environment and `DEV_DIR` variable
    1. Run `xcode-select --install`
    2. Run `/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"`
    3. Run `brew install cmake libomp`
    4. Run `export DEV_DIR=$HOME/Dev`, optionally add as a permanent environment variable: [See guide](https://phoenixnap.com/kb/set-environment-variable-mac) **(recommended)**
    5. Run `mkdir -p $DEV_DIR`
3. Get MotionForge sources
    1. Run `cd $DEV_DIR`
    2. Run `git clone https://github.com/KBRDevUz/MotionForge.git`
    3. Run `cd MotionForge`
4. Set up external libraries and build Qt
    * Run `./Setup.sh`
5. Generate Xcode project for debugging **(recommended)**
    1. Install Xcode from the App Store into `/Applications`
    2. Run `sudo xcode-select -s /Applications/Xcode.app/Contents/Developer`
    3. Run `sudo xcodebuild -license accept`
    4. Run `sudo xcodebuild -runFirstLaunch`
    5. Run `./Setup.sh Xcode`
    6. The generated MotionForge project file will open in Xcode
    7. Build project (⌘+B) or run (⌘+R)
6. GameMaker integration
    1. Scripts, shaders and sprites from the GameMaker project can be accessed in Xcode under MotionForge > GmProject
    2. Changes to shader files are automatically detected during runtime and reloads them
    3. Changes to GML script files are automatically detected and converted to C++ during compilation
    4. **Note**: The converted `.cpp` files under `CppProject/Generated/` should not be manually edited!
    5. **Note**: Assets must still be added, removed, reorganized or renamed via the GameMaker IDE
7. Generate release build in `install/`
    * Run `./Setup.sh Release`

## Building MotionForge (Mac OS ARM)
**Note**: MotionForge has not been officially built or tested on the ARM architecture.
1. Follow steps 1-4 for Mac OS Intel setup
2. Run `brew install nasm yasm pkg-config`
3. Build libraries for Mac OS ARM
    1. Run `./Setup.sh FFmpeg`
    2. Run `./Setup.sh Libzip`
    3. Run `./Setup.sh OpenAL`
    4. Run `./Setup.sh Zstd`
4. Follow steps 5-7 for Mac OS Intel setup

## Building MotionForge (Linux)
1. Open terminal
2. Install build dependencies
    * **Ubuntu**: Run `sudo apt update && sudo apt-get install -y software-properties-common && sudo add-apt-repository -y --enable-source --enable-source && sudo apt build-dep -y qtbase5-dev && sudo apt install -y git cmake perl clang libomp-dev`
    * **Debian/Linux Mint**: [Enable Source Code Repositories](https://wiki.debian.org/SourcesList), then run `sudo apt build-dep -y qtbase5-dev && sudo apt install -y git cmake perl clang libomp-dev`
    * **Fedora**: Run `sudo dnf install -y dnf-plugins-core && sudo dnf builddep -y qt5-qtbase && sudo dnf install -y git cmake perl clang libomp-devel`
    * **Arch Linux/CachyOS**: Run `sudo pacman -Syu --needed --noconfirm base-devel git cmake perl clang openmp`
3. Set up `DEV_DIR` variable
    1. Run `export DEV_DIR=$HOME/Dev`, optionally add as a permanent environment variable: [See guide](https://contabo.com/blog/how-to-set-and-list-linux-environment-variables/) **(recommended)**
    2. Run `mkdir -p $DEV_DIR`
4. Get MotionForge sources
    1. Run `cd $DEV_DIR`
    2. Run `git clone https://github.com/KBRDevUz/MotionForge.git`
    3. Run `cd MotionForge`
5. Set up external libraries and build Qt
    * Run `./Setup.sh`
6. Use Visual Studio Code project for debugging **(recommended)**
    1. Get Visual Studio Code from https://code.visualstudio.com/
    2. Run `code CppProject` to open the MotionForge C++ project
    3. Turn off Restricted Mode if needed (Click "Manage" at the top, then "Trust")
    4. Install the **C/C++** and **CMake Tools** extensions from Microsoft (Ctrl+Shift+X)
    5. Run command `CMake: Select a Kit` (Ctrl+Shift+P) and choose `Clang <version>`
    6. Run command `CMake: Set Launch/Debug Target` and choose `MotionForge`
    7. Debug with Shift+F5 or command `CMake: Debug`
7. GameMaker integration
    1. Changes to shader files under `GmProject/shaders/` are automatically detected during runtime and reloads them
    2. Changes to GML script files under `GmProject/scripts/` are automatically detected and converted to C++ during compilation
    3. **Note**: The converted `.cpp` files under `CppProject/Generated/` should not be manually edited!
8. Generate Release build in `install/`
    * Run `./Setup.sh Release`

## Building libraries (Windows 64-bit) (optional)
1. Get MSYS2 from https://www.msys2.org/
    1. Install into `C:\Dev\msys64`
    2. Open MSYS2 MSYS prompt (via Start menu)
    3. Run `pacman -S --noconfirm make nasm pkgconf`
2. Open Windows PowerShell
3. Run `cd $env:DEV_DIR\MotionForge`
4. Build libraries for Windows 64-bit
    1. Run `.\Setup.ps1 OpenSSL`
    2. Run `.\Setup.ps1 FFmpeg`
    3. Run `.\Setup.ps1 Libzip` (requires Qt)
    4. Run `.\Setup.ps1 OpenAL`
    5. Run `.\Setup.ps1 Zstd`
5. Build libraries for Windows 32-bit
    1. Run `.\Setup.ps1 Qt x86`
    2. Run `.\Setup.ps1 OpenSSL x86`
    3. Run `.\Setup.ps1 FFmpeg x86`
    4. Run `.\Setup.ps1 Libzip x86`
    5. Run `.\Setup.ps1 OpenAL x86`
    6. Run `.\Setup.ps1 Zstd x86`
6. Libraries are copied into `CppProject\External\Win32` and `CppProject\External\Win64`

## Building libraries (Mac OS Intel/ARM) (optional)
1. Open terminal
2. Run `brew install nasm yasm pkg-config`
3. Run `cd $DEV_DIR/MotionForge`
4. Run `./Setup.sh FFmpeg`
5. Run `./Setup.sh Libzip` (requires Qt)
6. Run `./Setup.sh OpenAL`
7. Run `./Setup.sh Zstd`
8. Libraries are copied into `CppProject/External/Mac`

## Building libraries (Linux) (optional)
1. Open terminal
2. Install build dependencies
    * **Ubuntu/Debian/Linux Mint**: Run `sudo apt install -y nasm yasm pkg-config`
    * **Fedora**: Run `sudo dnf install -y nasm yasm pkgconf-pkg-config`
    * **Arch Linux/CachyOS**: Run `sudo pacman -S --needed --noconfirm nasm yasm pkgconf`
3. Run `cd $DEV_DIR/MotionForge`
4. Run `./Setup.sh FFmpeg`
5. Run `./Setup.sh Libzip` (requires Qt)
6. Run `./Setup.sh OpenAL`
7. Run `./Setup.sh Zstd`
8. Libraries are copied into `CppProject/External/Linux`

## Building MotionForge (on Windows 64-bit for 32-bit)
1. Follow steps 1-5 for Windows 64-bit setup
2. Set up external libraries and build Qt for Windows 32-bit
    * Run `.\Setup.ps1 Qt x86`
3. Generate Release build in `install-Win32\`
    * Run `.\Setup.ps1 Release x86`

## Building MotionForge (on Mac OS ARM for Intel)
**Note**: MotionForge has not been officially built or tested on the ARM architecture.
1. Follow steps 1-3 for Mac OS Intel setup
2. Run `sudo softwareupdate --install-rosetta --agree-to-license`
3. Run `brew install nasm yasm pkg-config`
4. Build libraries for Mac OS Intel
    1. Run `./Setup.sh Qt x86_64`
    2. Run `./Setup.sh FFmpeg x86_64`
    3. Run `./Setup.sh Libzip x86_64`
    4. Run `./Setup.sh OpenAL x86_64`
    5. Run `./Setup.sh Zstd x86_64`
5. Generate Release build in `install/`
    * Run `./Setup.sh Release x86_64`

## Prisma import verification

The importer can be verified without building the complete renderer. From the repository root on a Linux system with a C++17 compiler, Qt 5 development packages, libzip development packages, and `pkg-config`:

```bash
mkdir -p build/prisma-tests
for suite in document geometry animation skin; do
    g++ -std=c++17 -Wall -Wextra -Werror "tools/prisma/test_${suite}.cpp" -o "build/prisma-tests/${suite}"
    "build/prisma-tests/${suite}"
done

g++ -std=c++17 -fPIC -Wall -Wextra -Werror \
    tools/prisma/test_scene.cpp CppProject/Prisma/PrismaModel.cpp \
    $(pkg-config --cflags --libs Qt5Core Qt5Gui) -o build/prisma-tests/scene
build/prisma-tests/scene

g++ -std=c++17 -fPIC -Wall -Wextra -Werror \
    tools/prisma/test_archive.cpp CppProject/Prisma/PrismaArchive.cpp CppProject/Prisma/PrismaModel.cpp \
    $(pkg-config --cflags --libs Qt5Core Qt5Gui libzip) -o build/prisma-tests/archive
build/prisma-tests/archive
```

The suites exercise decoder bounds, malformed input, polygon triangulation, curve interpolation, FPS conversion, basis/TRS conversion, material alpha/UVs, per-corner normals and skinning, scene serialization, archive safety, and rollback. Regression cases include typed transform maps through preflight and scene conversion, float32 loop endpoints and late/adjacent-frame steps, precise subframe endpoint preservation, separate node/material animation bindings, camera/light limits, honest unmapped-channel counts, and resource-reference integrity. They use synthetic fixtures; users' private scenes are not part of the repository.

The same converter has a command-line entry point:

```bash
g++ -std=c++17 -fPIC -Wall -Wextra -Werror \
    tools/prisma/prisma_convert.cpp CppProject/Prisma/PrismaArchive.cpp CppProject/Prisma/PrismaModel.cpp \
    $(pkg-config --cflags --libs Qt5Core Qt5Gui libzip) -o build/prisma-tests/prisma-convert

build/prisma-tests/prisma-convert input.prisma output-directory 30
```

The optional final argument is the destination timeline tempo; omitting it uses source FPS. The command writes a unique bundle and prints a JSON conversion report with `scenePath`. Opening that `.miobject` in MotionForge performs editor insertion. A successful conversion does not establish GPU rendering or playback parity. See [Prisma import](docs/prisma-import.md) for the support matrix and bundle lifecycle.

GML changes also need clean translation through CppGen:

```bash
cmake -S CppGen -B build/cppgen -DCMAKE_BUILD_TYPE=Release
cmake --build build/cppgen --parallel 2
build/cppgen/CppGen "$PWD" "$PWD/CppGen/gml.json" --clean
```

The Prisma GitHub Actions workflow runs all six native suites, builds the conversion CLI, and translates the complete GML project without a cache. Translation checks script syntax and resolution; it is not a complete native application build. Before release, build the native target and verify import, scrubbing, render output, audio, undo/redo, duplicate instances, and save/reopen on the supported desktop platforms.

## Weather, physics, camera and Blockbench verification

The focused native tests do not require launching the desktop renderer:

```sh
mkdir -p build/systems-tests
g++ -std=c++17 -Wall -Wextra -Werror -O2 -I CppProject \
    tools/physics/test_physics.cpp -o build/systems-tests/physics
build/systems-tests/physics

g++ -std=c++17 -fPIC -Wall -Wextra -Werror -I CppProject \
    tools/physics/test_physics_json.cpp CppProject/Physics/PhysicsJson.cpp \
    $(pkg-config --cflags --libs Qt5Core) -o build/systems-tests/physics-json
build/systems-tests/physics-json

g++ -std=c++17 -fPIC -Wall -Wextra -Werror \
    tools/blockbench/test_blockbench.cpp CppProject/Blockbench/BlockbenchModel.cpp \
    $(pkg-config --cflags --libs Qt5Core Qt5Gui) -o build/systems-tests/blockbench
build/systems-tests/blockbench

python3 tools/systems/test_weather.py
node tools/camera/test_cinematic.js
python3 tools/systems/test_integration.py
```

`motionforge-systems-tests.yml` runs these suites and builds the standalone Blockbench converter. The existing native/GML workflow also performs clean translation of the complete editor whenever GML changes. The two native entry points registered in `CppGen/gml.json` are `motionforge_physics_bake(string)` and `motionforge_blockbench_convert(string, real)`; both have native implementations.

Before release, use the normal native build instructions above and verify on Windows DirectX and OpenGL: load an older project, animate weather forward/backward, render the same frame twice, bake/undo/redo a falling body and linked chain, save/reopen them, apply camera moves and tracking, check squeezed camera framing and shadows, and import a real textured/animated `.bbmodel`. Script translation and standalone tests do not replace these application checks.

## GitHub updater verification

The updater's archive and migration tests use Qt 5 Core and libzip without starting the editor or contacting GitHub:

```sh
mkdir -p build/updater-tests
g++ -std=c++17 -fPIC -Wall -Wextra -Werror \
    tools/updater/test_updater.cpp CppProject/Update/UpdateCore.cpp \
    $(pkg-config --cflags --libs Qt5Core libzip) -o build/updater-tests/updater
build/updater-tests/updater
```

The suite verifies version/channel selection, release and file checksums, unsafe ZIP paths, cancellation, source changes during copying, recovery snapshots, unchanged original installations and the real `recent.midata` project-list schema. The native systems workflow runs this suite. The native entry points `motionforge_updates_open(bool)` and `motionforge_updates_startup()` are registered in `CppGen/gml.json` and implemented in `CppProject/Gml/UpdateFunc.cpp`.

A full Windows build also compiles the Qt network/dialog code and Windows Credential Manager integration. A live authenticated update, credential persistence and interactive desktop rendering require Windows runtime validation; the standalone archive tests do not establish those results. See [the updater guide](docs/updating.md) for the release asset contract and recovery behavior.

## Guide coverage
This guide has been tested on the following systems. If you run into troubles or errors, please [open a Github issue](https://github.com/KBRDevUz/MotionForge/issues) with details.
* Windows 11 25H2 64-bit
* Mac OS Sonoma 14
* Ubuntu 20.04.6
* Ubuntu 26.04
* Fedora Workstation 44
* Linux Mint LMDE 7
* CachyOS
